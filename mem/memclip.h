#ifndef MEMCLIP_H
#define MEMCLIP_H

#include <mutex>
#include <vector>
#include <cstdint>
#include <atomic>

struct MemClip {
    uint32_t info;
    bool can_release() const { return info >> 31; }
    int size() const { return info & 0x7FFFFFFF; }
    void set_info(int s, bool r) { info = (static_cast<uint32_t>(r) << 31) | (s & 0x7FFFFFFF); }
    void* data() { return reinterpret_cast<void*>(this + 1); }
    MemClip*& next() { return *reinterpret_cast<MemClip**>(data()); }
};

class MemPoolImpl {
public:
    MemPoolImpl();
    ~MemPoolImpl();
    MemPoolImpl(const MemPoolImpl&) = delete;
    MemPoolImpl& operator=(const MemPoolImpl&) = delete;

    MemClip* take(int bytes);
    void save(MemClip*& mc);
    void smartRelease(float ratio);
    void warmUp();

    int query_current_cached() const {
        return current_cached_count.load(std::memory_order_relaxed);
    }

    int query_total_allocated() const {
        return total_allocated_count.load(std::memory_order_relaxed);
    }

private:
    static constexpr int BUCKET_COUNT = 42;
    static constexpr int SMALL_THRESHOLD = 1024;
    static const int BUCKET_SIZES[BUCKET_COUNT];

    struct Bucket {
        MemClip* head = nullptr;
        int count = 0;
        std::mutex mtx;
    };
    Bucket buckets[BUCKET_COUNT];
    std::vector<void*> allocated_blocks;
    std::mutex blocks_mtx;

    std::atomic<int> current_cached_count{0};
    std::atomic<int> total_allocated_count{0};

    int align8(int size) { return (size + 7) & ~7; }
    int findBucketIndex(int bytes);
    void _locked_refillSmallBucket(int index);

    friend class MemPool;
};

class MemPool {
public:
    static MemClip* take(int bytes);
    static void save(MemClip*& mc);
    static void release(float ratio);

    static int query_current_cached() {
        return pool().query_current_cached();
    }

    static int query_total_allocated() {
        return pool().query_total_allocated();
    }

private:
    static MemPoolImpl& pool();
};

#endif
