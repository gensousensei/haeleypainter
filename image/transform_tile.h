#ifndef TRANSFORM_TILE_H
#define TRANSFORM_TILE_H
#pragma once

#include <cstdint>
#include <cstring>
#include <utility>
#include <blockpool.h>

struct Tile64_33 {
    uint64_t* block = nullptr;
    uint64_t mono_value = 0;
    bool is_mono = true;

    static constexpr int ELEMENT_COUNT = 33 * 33; // 1089

    Tile64_33() : block(nullptr), mono_value(0), is_mono(true) {}
    ~Tile64_33() { releaseBlock(); }

    // 禁用拷贝
    Tile64_33(const Tile64_33&) = delete;
    Tile64_33& operator=(const Tile64_33&) = delete;

    // 移动构造
    Tile64_33(Tile64_33&& o) noexcept
        : block(o.block), mono_value(o.mono_value), is_mono(o.is_mono) {
        o.block = nullptr; o.is_mono = true; o.mono_value = 0;
    }

    // 移动赋值
    Tile64_33& operator=(Tile64_33&& o) noexcept {
        if (this != &o) {
            releaseBlock();
            block = o.block;
            mono_value = o.mono_value;
            is_mono = o.is_mono;
            o.block = nullptr; o.is_mono = true; o.mono_value = 0;
        }
        return *this;
    }

    // 从新扩展的 BlockPool 申请 33x33 的专属块
    void allocBlock() {
        if (!block) {
            block = reinterpret_cast<uint64_t*>(BlockPool::take64_33());
            for (int i = 0; i < ELEMENT_COUNT; ++i) {
                block[i] = mono_value;
            }
            is_mono = false;
        }
    }

    void releaseBlock() {
        if (block) {
            BlockPool::save64_33(block);
            block = nullptr;
        }
    }

    bool isZero() const {
        if (is_mono) return mono_value == 0;
        if (!block) return true;

        const uint64_t* ptr = block;
        for (int i = 0; i < ELEMENT_COUNT; ++i) {
            if (ptr[i] != 0) return false;
        }
        return true;
    }
};

#endif // TILETRANSFORM_H
