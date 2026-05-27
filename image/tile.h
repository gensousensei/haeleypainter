#ifndef TILE_H
#define TILE_H

#pragma once
#include <cstdint>
#include <cstring>
#include <utility>
#include <blockpool.h>

/**
 * @brief 瓦片(Tile)数据结构：支持单色模式(Mono)与多色实体块模式(Block)。
 *        - 默认启用单色优化(is_mono=true)，无需真实分配内存，降低开销。
 *        - 当需要独立修改元素时，自动按需从 BlockPool 申请对应的对齐物理块。
 *        - 包含：Tile16 (2KB)、Tile32 (4KB)、Tile64 (8KB)。
 *        - 均禁用拷贝语义，仅支持移动(Move)语义，析构时自动释放关联的内存块。
 */

// ============================================================================
// 1. Tile16：16位精度瓦片（块大小：2KB，对应 32*32*16位）
// ============================================================================
struct Tile16 {
    uint16_t* block = nullptr;
    uint16_t mono_value = 0;
    bool is_mono = true;

    Tile16() : block(nullptr), mono_value(0), is_mono(true) {}
    ~Tile16() { releaseBlock(); }

    Tile16(const Tile16&) = delete;
    Tile16& operator=(const Tile16&) = delete;

    Tile16(Tile16&& o) noexcept
        : block(o.block), mono_value(o.mono_value), is_mono(o.is_mono) {
        o.block = nullptr; o.is_mono = true; o.mono_value = 0;
    }

    Tile16& operator=(Tile16&& o) noexcept {
        if (this != &o) {
            releaseBlock();
            block = o.block;
            mono_value = o.mono_value;
            is_mono = o.is_mono;
            o.block = nullptr; o.is_mono = true; o.mono_value = 0;
        }
        return *this;
    }

    void allocBlock() {
        if (!block) {
            block = reinterpret_cast<uint16_t*>(BlockPool::take16());
            for (int i = 0; i < 1024; ++i) {
                block[i] = mono_value;
            }
        }
    }

    void releaseBlock() {
        if (block) {
            BlockPool::save16(block);
            block = nullptr;
        }
    }

    bool isZero() const {
        if (is_mono) return mono_value == 0;
        if (!block) return true;

        const uint16_t* ptr = block;
        for (int i = 0; i < 1024; ++i) { // 32 * 32
            if (ptr[i] != 0) return false;
        }
        return true;
    }
};

// ============================================================================
// 2. Tile32：32位精度瓦片（块大小：4KB，对应 32*32*32位）
// ============================================================================
struct Tile32 {
    uint32_t* block = nullptr;
    uint32_t mono_value = 0;
    bool is_mono = true;

    Tile32() : block(nullptr), mono_value(0), is_mono(true) {}
    ~Tile32() { releaseBlock(); }

    Tile32(const Tile32&) = delete;
    Tile32& operator=(const Tile32&) = delete;

    Tile32(Tile32&& o) noexcept
        : block(o.block), mono_value(o.mono_value), is_mono(o.is_mono) {
        o.block = nullptr; o.is_mono = true; o.mono_value = 0;
    }

    Tile32& operator=(Tile32&& o) noexcept {
        if (this != &o) {
            releaseBlock();
            block = o.block;
            mono_value = o.mono_value;
            is_mono = o.is_mono;
            o.block = nullptr; o.is_mono = true; o.mono_value = 0;
        }
        return *this;
    }

    void allocBlock() {
        if (!block) {
            block = reinterpret_cast<uint32_t*>(BlockPool::take32());
            for (int i = 0; i < 1024; ++i) {
                block[i] = mono_value;
            }
        }
    }

    void releaseBlock() {
        if (block) {
            BlockPool::save32(block);
            block = nullptr;
        }
    }

    bool isZero() const {
        if (is_mono) return mono_value == 0;
        if (!block) return true;

        const uint32_t* ptr = block;
        for (int i = 0; i < 1024; ++i) { // 32 * 32
            if (ptr[i] != 0) return false;
        }
        return true;
    }
};

// ============================================================================
// 3. Tile64：64位精度瓦片（块大小：8KB，对应 32*32*64位）
// ============================================================================
struct Tile64 {
    uint64_t* block = nullptr;
    uint64_t mono_value = 0;
    bool is_mono = true;

    Tile64() : block(nullptr), mono_value(0), is_mono(true) {}
    ~Tile64() { releaseBlock(); }

    Tile64(const Tile64&) = delete;
    Tile64& operator=(const Tile64&) = delete;

    Tile64(Tile64&& o) noexcept
        : block(o.block), mono_value(o.mono_value), is_mono(o.is_mono) {
        o.block = nullptr; o.is_mono = true; o.mono_value = 0;
    }

    Tile64& operator=(Tile64&& o) noexcept {
        if (this != &o) {
            releaseBlock();
            block = o.block;
            mono_value = o.mono_value;
            is_mono = o.is_mono;
            o.block = nullptr; o.is_mono = true; o.mono_value = 0;
        }
        return *this;
    }

    void allocBlock() {
        if (!block) {
            block = reinterpret_cast<uint64_t*>(BlockPool::take64());
            for (int i = 0; i < 1024; ++i) {
                block[i] = mono_value;
            }
        }
    }

    void releaseBlock() {
        if (block) {
            BlockPool::save64(block);
            block = nullptr;
        }
    }

    bool isZero() const {
        if (is_mono) return mono_value == 0;
        if (!block) return true;

        const uint64_t* ptr = block;
        for (int i = 0; i < 1024; ++i) { // 32 * 32
            if (ptr[i] != 0) return false;
        }
        return true;
    }
};

#endif // TILE_H
