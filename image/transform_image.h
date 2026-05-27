#ifndef TRANSFORM_IMAGE_H
#define TRANSFORM_IMAGE_H

#ifndef TRANSFORMIMAGE64_H
#define TRANSFORMIMAGE64_H

#include "tilebase.h"
#include "transform_tile.h"

/**
 * @class TransformImage64
 * @brief 专用于仿射变换与双线性采样的 64位彩色瓦片图像容器
 * @note 内部使用 33x33 尺寸的 Tile64_33 瓦片，底层像素存储格式固定为 Comp15
 * (RGB 0~32768, Alpha 0~4096 预乘状态)，完美匹配高速 SIMD 采样算子。
 */
class TransformImage64 {
private:
    TileMap<Tile64_33> m_tile_map;

public:
    TransformImage64() = default;

    TransformImage64(const TransformImage64&) = delete;
    TransformImage64& operator=(const TransformImage64&) = delete;

    TransformImage64(TransformImage64&& o) noexcept
        : m_tile_map(std::move(o.m_tile_map)) {}

    TransformImage64& operator=(TransformImage64&& o) noexcept {
        if (this != &o) {
            m_tile_map = std::move(o.m_tile_map);
        }
        return *this;
    }

    /**
     * @brief 获取内部的 TileMap 矩阵
     */
    TileMap<Tile64_33>& getTileMap() {
        return m_tile_map;
    }


};

#endif // TRANSFORMIMAGE64_H
#endif // TRANSFORM_IMAGE_H
