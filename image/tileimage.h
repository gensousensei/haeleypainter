#ifndef TILEIMAGE_H
#define TILEIMAGE_H

#include "tile.h"
#include "tilebase.h"

/**
 * @brief 瓦片色彩空间与预乘状态枚举
 */
enum class PixelType {
    Filter12, ///< 12位未预乘格式 (0~4096)，用于滤镜与精细颜色处理
    Comp15,   ///< 15位预乘格式 (RGB 0~32768, A 0~4096)，用于高效 SIMD 混合
    Raw8      ///< 8位标准未预乘格式 (0~255)，用于外部 IO
};

/**
 * @class TileImage
 * @brief 64位多通道（BGRA）彩色瓦片图像容器
 * @note 对应每像素 64 位 (Tile64)，支持 Raw8Pixel / Filter12Pixel / Comp15Pixel
 */
class TileImage {
private:
    TileMap<Tile64> m_tile_map;
    PixelType m_pixel_type;

public:
    TileImage(PixelType type = PixelType::Raw8) : m_pixel_type(type) {}

    TileImage(const TileImage&) = delete;
    TileImage& operator=(const TileImage&) = delete;

    TileImage(TileImage&& o) noexcept
        : m_tile_map(std::move(o.m_tile_map)), m_pixel_type(o.m_pixel_type) {}

    TileImage& operator=(TileImage&& o) noexcept {
        if (this != &o) {
            m_tile_map = std::move(o.m_tile_map);
            m_pixel_type = o.m_pixel_type;
        }
        return *this;
    }

    PixelType getPixelType() const { return m_pixel_type; }
    void setPixelType(PixelType type) { m_pixel_type = type; }

    TileMap<Tile64>& getTileMap() { return m_tile_map; }
};

/**
 * @class TileImageMono
 * @brief 16位单通道灰度/掩码（Mask）瓦片图像容器
 * @note 对应每像素 16 位 (Tile16)，内部像素映射为 Pixel::Mono12Pixel
 */
class TileImageMono {
private:
    TileMap<Tile16> m_tile_map;

public:
    TileImageMono(){}

    TileImageMono(const TileImageMono&) = delete;
    TileImageMono& operator=(const TileImageMono&) = delete;

    TileImageMono(TileImageMono&& o) noexcept
        : m_tile_map(std::move(o.m_tile_map)) {}

    TileImageMono& operator=(TileImageMono&& o) noexcept {
        if (this != &o) {
            m_tile_map = std::move(o.m_tile_map);
        }
        return *this;
    }

    TileMap<Tile16>& getTileMap() { return m_tile_map; }
};

/**
 * @class TileImage32
 * @brief 32位紧凑型彩色瓦片图像容器
 * @note 对应每像素 32 位 (Tile32)，内部像素映射为标准 8位4通道 Pixel::Pixel32
 */
class TileImage32 {
private:
    TileMap<Tile32> m_tile_map;

public:
    TileImage32(){}

    TileImage32(const TileImage32&) = delete;
    TileImage32& operator=(const TileImage32&) = delete;

    TileImage32(TileImage32&& o) noexcept
        : m_tile_map(std::move(o.m_tile_map)) {}

    TileImage32& operator=(TileImage32&& o) noexcept {
        if (this != &o) {
            m_tile_map = std::move(o.m_tile_map);
        }
        return *this;
    }

    TileMap<Tile32>& getTileMap() { return m_tile_map; }
};

#endif // TILEIMAGE_H
