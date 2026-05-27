#include "memclip.h"
#include <cstdlib>
#include <algorithm>

const int MemPoolImpl::BUCKET_SIZES[BUCKET_COUNT] = {
    16, 32, 48, 64, 80, 96, 128, 160, 192, 240, 288, 352, 432, 528, 640, 768, 928,
    1120, 1344, 1616, 1952, 2352, 2832, 3408, 4096, 4928, 5920, 7104, 8528, 10240, 12288, 14752,
    17712, 21264, 25520, 30624, 36752, 44112, 52944, 63536, 76256, 91520
};

MemPoolImpl::MemPoolImpl() { warmUp(); }

MemPoolImpl::~MemPoolImpl() {
    int total_freed_from_buckets = 0;
    for (int i = 0; i < BUCKET_COUNT; ++i) {
        MemClip* curr = buckets[i].head;
        while (curr) {
            MemClip* next = curr->next();
            if (curr->can_release()) {
                free(curr);
                total_freed_from_buckets++;
            }
            curr = next;
        }
    }
    current_cached_count.fetch_sub(total_freed_from_buckets, std::memory_order_relaxed);

    std::lock_guard<std::mutex> lock(blocks_mtx);
    for (void* block : allocated_blocks) free(block);
}

int MemPoolImpl::findBucketIndex(int bytes) {
    const int* it = std::lower_bound(BUCKET_SIZES, BUCKET_SIZES + BUCKET_COUNT, bytes);
    return (it == BUCKET_SIZES + BUCKET_COUNT) ? -1 : static_cast<int>(it - BUCKET_SIZES);
}

void MemPoolImpl::_locked_refillSmallBucket(int index) {
    int b_size = BUCKET_SIZES[index];
    int node_size = align8(sizeof(MemClip) + b_size);
    int num_clips = 4096 / node_size;
    if (num_clips < 2) num_clips = 2;
    void* block = malloc(node_size * num_clips);
    if (!block) return;
    { std::lock_guard<std::mutex> lock(blocks_mtx); allocated_blocks.push_back(block); }
    char* ptr = static_cast<char*>(block);
    for (int i = 0; i < num_clips; ++i) {
        MemClip* mc = reinterpret_cast<MemClip*>(ptr + (i * node_size));
        mc->set_info(b_size, false);
        mc->next() = buckets[index].head;
        buckets[index].head = mc;
        buckets[index].count++;
    }
    total_allocated_count.fetch_add(num_clips, std::memory_order_relaxed);
    current_cached_count.fetch_add(num_clips, std::memory_order_relaxed);
}

MemClip* MemPoolImpl::take(int bytes) {
    int idx = findBucketIndex(bytes);
    if (idx == -1) {
        int needed = align8(bytes);
        MemClip* mc = static_cast<MemClip*>(malloc(sizeof(MemClip) + needed));
        if (mc) {
            mc->set_info(needed, true);
            total_allocated_count.fetch_add(1, std::memory_order_relaxed);
        }
        return mc;
    }
    Bucket& b = buckets[idx];
    std::lock_guard<std::mutex> lock(b.mtx);
    if (b.head == nullptr) {
        if (BUCKET_SIZES[idx] <= SMALL_THRESHOLD) _locked_refillSmallBucket(idx);
        else {
            MemClip* mc = static_cast<MemClip*>(malloc(sizeof(MemClip) + BUCKET_SIZES[idx]));
            if (mc) {
                mc->set_info(BUCKET_SIZES[idx], true);
                total_allocated_count.fetch_add(1, std::memory_order_relaxed);
                return mc;
            }
        }
    }
    if (b.head) {
        MemClip* mc = b.head;
        b.head = mc->next();
        b.count--;
        current_cached_count.fetch_sub(1, std::memory_order_relaxed);
        return mc;
    }
    return nullptr;
}

void MemPoolImpl::save(MemClip*& mc) {
    if (!mc) return;
    int idx = findBucketIndex(mc->size());
    if (idx == -1) {
        free(mc);
        mc = nullptr;
        return;
    }
    Bucket& b = buckets[idx];
    std::lock_guard<std::mutex> lock(b.mtx);
    mc->next() = b.head;
    b.head = mc;
    b.count++;
    current_cached_count.fetch_add(1, std::memory_order_relaxed);
    mc = nullptr;
}

void MemPoolImpl::smartRelease(float ratio) {
    int total_removed = 0;
    for (int i = 0; i < BUCKET_COUNT; ++i) {
        if (BUCKET_SIZES[i] <= SMALL_THRESHOLD) continue;
        Bucket& b = buckets[i];
        std::lock_guard<std::mutex> lock(b.mtx);
        if (b.count <= 2) continue;
        int remove_target = static_cast<int>(b.count * ratio);
        MemClip *prev = nullptr, *curr = b.head;
        int removed = 0;
        while (curr && removed < remove_target) {
            if (curr->can_release()) {
                MemClip* t = curr; curr = curr->next();
                if (prev) prev->next() = curr; else b.head = curr;
                free(t); b.count--; removed++; total_removed++;
            } else { prev = curr; curr = curr->next(); }
        }
    }
    current_cached_count.fetch_sub(total_removed, std::memory_order_relaxed);
}

void MemPoolImpl::warmUp() {
    for (int i = 0; i < BUCKET_COUNT; ++i) {
        Bucket& b = buckets[i];
        std::lock_guard<std::mutex> lock(b.mtx);
        if (b.count >= 2) continue;
        if (BUCKET_SIZES[i] <= SMALL_THRESHOLD) _locked_refillSmallBucket(i);
        else {
            int warmup_count = 0;
            while (b.count < 2) {
                MemClip* mc = static_cast<MemClip*>(malloc(sizeof(MemClip) + BUCKET_SIZES[i]));
                if (!mc) break;
                mc->set_info(BUCKET_SIZES[i], true);
                mc->next() = b.head; b.head = mc; b.count++;
                warmup_count++;
            }
            total_allocated_count.fetch_add(warmup_count, std::memory_order_relaxed);
            current_cached_count.fetch_add(warmup_count, std::memory_order_relaxed);
        }
    }
}

MemPoolImpl& MemPool::pool() { static MemPoolImpl instance; return instance; }
MemClip* MemPool::take(int bytes) { return pool().take(bytes); }
void MemPool::save(MemClip*& mc) { pool().save(mc); }
void MemPool::release(float ratio) { pool().smartRelease(ratio); }
