#ifndef BLOCKPOOL_H
#define BLOCKPOOL_H

#include <mutex>
#include <cstdlib>
#include <algorithm>
#include <atomic>

class BlockPool {
private:
    struct Node { Node* next; };

    struct GlobalPool {
        std::mutex mtx;
        Node* head = nullptr;
        std::atomic<size_t> allocated_count{0};

        size_t count_nodes() {
            std::lock_guard<std::mutex> lock(mtx);
            size_t count = 0;
            Node* curr = head;
            while (curr) {
                count++;
                curr = curr->next;
            }
            return count;
        }

        void push_batch(Node* b_head, Node* b_tail) {
            std::lock_guard<std::mutex> lock(mtx);
            b_tail->next = head;
            head = b_head;
        }

        Node* pop_batch(size_t chunk_num, size_t& actual_num) {
            std::lock_guard<std::mutex> lock(mtx);
            if (!head) { actual_num = 0; return nullptr; }

            Node* res_head = head;
            Node* prev = head;
            size_t count = 1;

            while (count < chunk_num && head->next) {
                head = head->next;
                count++;
            }

            prev = head;
            head = head->next;
            prev->next = nullptr;

            actual_num = count;
            return res_head;
        }
    };

    struct LocalPool {
        Node* head = nullptr;
        size_t count = 0;
        int pool_type = 4;

        LocalPool(int type) : pool_type(type) {}

        ~LocalPool() {
            if (!head) return;

            Node* b_tail = head;
            while (b_tail->next) {
                b_tail = b_tail->next;
            }

            if (pool_type == 2) {
                BlockPool::global2k().push_batch(head, b_tail);
            } else if (pool_type == 4) {
                BlockPool::global4k().push_batch(head, b_tail);
            } else if (pool_type == 8) {
                BlockPool::global8k().push_batch(head, b_tail);
            } else {
                BlockPool::global8k_33().push_batch(head, b_tail);
            }

            head = nullptr;
            count = 0;
        }
    };

    static GlobalPool& global2k() { static GlobalPool g2; return g2; }
    static GlobalPool& global4k() { static GlobalPool g4; return g4; }
    static GlobalPool& global8k() { static GlobalPool g8; return g8; }
    // 新增：33x33 采样专用的全局池
    static GlobalPool& global8k_33() { static GlobalPool g9; return g9; }

    static LocalPool& local2k() { thread_local LocalPool l2(2); return l2; }
    static LocalPool& local4k() { thread_local LocalPool l4(4); return l4; }
    static LocalPool& local8k() { thread_local LocalPool l8(8); return l8; }
    // 新增：33x33 采样专用的线程局部池 (分配 pool_type = 9)
    static LocalPool& local8k_33() { thread_local LocalPool l9(9); return l9; }

    static void* malloc_64(size_t size) {
        void* ptr = nullptr;
#if defined(_MSC_VER) || defined(__MINGW32__)
        ptr = _aligned_malloc(size, 64);
#else
        if (posix_memalign(&ptr, 64, size) != 0) return nullptr;
#endif
        return ptr;
    }

public:
    static void* take16() {
        auto& lp = local2k();

        if (!lp.head) {
            size_t actual = 0;
            lp.head = global2k().pop_batch(16, actual);
            lp.count = actual;

            if (!lp.head) {
                void* ptr = malloc_64(2048);
                if (ptr) {
                    global2k().allocated_count.fetch_add(1, std::memory_order_relaxed);
                }
                return ptr;
            }
        }

        Node* node = lp.head;
        lp.head = lp.head->next;
        lp.count--;
        return node;
    }

    static void save16(void* ptr) {
        if (!ptr) return;
        auto& lp = local2k();
        auto* node = reinterpret_cast<Node*>(ptr);

        node->next = lp.head;
        lp.head = node;
        lp.count++;

        if (lp.count >= 64) {
            Node* b_head = lp.head;
            Node* b_tail = lp.head;
            for (size_t i = 0; i < 15 && b_tail->next; ++i) b_tail = b_tail->next;

            lp.head = b_tail->next;
            b_tail->next = nullptr;
            lp.count -= 16;
            global2k().push_batch(b_head, b_tail);
        }
    }

    static void* take32() {
        auto& lp = local4k();

        if (!lp.head) {
            size_t actual = 0;
            lp.head = global4k().pop_batch(16, actual);
            lp.count = actual;

            if (!lp.head) {
                void* ptr = malloc_64(4096);
                if (ptr) {
                    global4k().allocated_count.fetch_add(1, std::memory_order_relaxed);
                }
                return ptr;
            }
        }

        Node* node = lp.head;
        lp.head = lp.head->next;
        lp.count--;
        return node;
    }

    static void save32(void* ptr) {
        if (!ptr) return;
        auto& lp = local4k();
        auto* node = reinterpret_cast<Node*>(ptr);

        node->next = lp.head;
        lp.head = node;
        lp.count++;

        if (lp.count >= 64) {
            Node* b_head = lp.head;
            Node* b_tail = lp.head;
            for (size_t i = 0; i < 15 && b_tail->next; ++i) b_tail = b_tail->next;

            lp.head = b_tail->next;
            b_tail->next = nullptr;
            lp.count -= 16;
            global4k().push_batch(b_head, b_tail);
        }
    }

    static void* take64() {
        auto& lp = local8k();

        if (!lp.head) {
            size_t actual = 0;
            lp.head = global8k().pop_batch(16, actual);
            lp.count = actual;

            if (!lp.head) {
                void* ptr = malloc_64(8192);
                if (ptr) {
                    global8k().allocated_count.fetch_add(1, std::memory_order_relaxed);
                }
                return ptr;
            }
        }

        Node* node = lp.head;
        lp.head = lp.head->next;
        lp.count--;
        return node;
    }

    static void save64(void* ptr) {
        if (!ptr) return;
        auto& lp = local8k();
        auto* node = reinterpret_cast<Node*>(ptr);

        node->next = lp.head;
        lp.head = node;
        lp.count++;

        if (lp.count >= 64) {
            Node* b_head = lp.head;
            Node* b_tail = lp.head;
            for (size_t i = 0; i < 15 && b_tail->next; ++i) b_tail = b_tail->next;

            lp.head = b_tail->next;
            b_tail->next = nullptr;
            lp.count -= 16;
            global8k().push_batch(b_head, b_tail);
        }
    }

    // ============================================================================
    // 新增：支持 33*33*64位 的双线性采样瓦片物理块分配与回收
    // 实际需求 33*33*8 = 8712 字节，在此向上对齐到 64 字节的倍数：8768 字节
    // ============================================================================
    static void* take64_33() {
        auto& lp = local8k_33();

        if (!lp.head) {
            size_t actual = 0;
            lp.head = global8k_33().pop_batch(16, actual);
            lp.count = actual;

            if (!lp.head) {
                void* ptr = malloc_64(8768); // 8712 向上对齐到 64 字节
                if (ptr) {
                    global8k_33().allocated_count.fetch_add(1, std::memory_order_relaxed);
                }
                return ptr;
            }
        }

        Node* node = lp.head;
        lp.head = lp.head->next;
        lp.count--;
        return node;
    }

    static void save64_33(void* ptr) {
        if (!ptr) return;
        auto& lp = local8k_33();
        auto* node = reinterpret_cast<Node*>(ptr);

        node->next = lp.head;
        lp.head = node;
        lp.count++;

        if (lp.count >= 64) {
            Node* b_head = lp.head;
            Node* b_tail = lp.head;
            for (size_t i = 0; i < 15 && b_tail->next; ++i) b_tail = b_tail->next;

            lp.head = b_tail->next;
            b_tail->next = nullptr;
            lp.count -= 16;
            global8k_33().push_batch(b_head, b_tail);
        }
    }

    // 统计查询监控接口的增量维护
    static size_t query_total_free_nodes() {
        return query_free16() + query_free32() + query_free64() + query_free64_33();
    }

    static size_t query_free16() { return global2k().count_nodes(); }
    static size_t query_free32() { return global4k().count_nodes(); }
    static size_t query_free64() { return global8k().count_nodes(); }
    static size_t query_free64_33() { return global8k_33().count_nodes(); } // 新增

    static size_t query_total_allocated_nodes() {
        return query_allocated16() + query_allocated32() + query_allocated64() + query_allocated64_33();
    }

    static size_t query_allocated16() {
        return global2k().allocated_count.load(std::memory_order_relaxed);
    }

    static size_t query_allocated32() {
        return global4k().allocated_count.load(std::memory_order_relaxed);
    }

    static size_t query_allocated64() {
        return global8k().allocated_count.load(std::memory_order_relaxed);
    }

    static size_t query_allocated64_33() { // 新增
        return global8k_33().allocated_count.load(std::memory_order_relaxed);
    }
};

#endif // BLOCKPOOL_H
