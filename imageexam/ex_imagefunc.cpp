#include "ex_imagefunc.h"
#include <pixel.h>

#include <QImage>
#include <cstring>
#include <smmintrin.h>
#include <emmintrin.h>

TileImage Ex_Imagefunc::Raw8fromQImage(const QImage& src, bool parallel) {
    if (src.isNull()) return TileImage(PixelType::Raw8);

    // 1. 统一转换为非预乘 32位 ARGB 格式
    auto const_src = (src.format() == QImage::Format_ARGB32) ? src : src.convertToFormat(QImage::Format_ARGB32);
    int iw = const_src.width(), ih = const_src.height();

    // 2. 计算中心对齐像素边界并建立瓦片空间
    int px_st = -(iw / 2), py_st = -(ih / 2);
    auto dst_image = TileImage(PixelType::Raw8);
    auto& tile_map = dst_image.getTileMap();
    tile_map.alignTo(MapInfo::fromPixelRect(px_st, py_st, px_st + iw - 1, py_st + ih - 1));

    auto info = tile_map.getMapInfo();
    int tile_count = info.count();
    auto* src_bits = const_src.bits();
    int bpl = const_src.bytesPerLine();

    // 核心 Lambda：处理单个瓦片的闭包函数，无缝内联

    auto process_tile = [&](int idx) {
        int tx = info.x_st + (idx % info.width());
        int ty = info.y_st + (idx / info.width());
        auto& tile = tile_map.at(tx, ty);

        int t_px = tx * MapInfo::TILESIZE;
        int t_py = ty * MapInfo::TILESIZE;

        uint64_t local_buf[1024] = {0};

        // --- 第一阶段：完整填充缓冲区 ---
        for (int py = 0; py < MapInfo::TILESIZE; ++py) {
            int qy = t_py + py - py_st;

            for (int px = 0; px < MapInfo::TILESIZE; ++px) {
                int qx = t_px + px - px_st;
                int b_idx = (py << 5) + px; // py * 32

                if (qy >= 0 && qy < ih && qx >= 0 && qx < iw) {
                    // 读取有效图像像素
                    uint32_t c = reinterpret_cast<const uint32_t*>(src_bits + qy * bpl)[qx];
                    uint64_t b = (c & 0x000000FF);
                    uint64_t g = (c & 0x0000FF00) >> 8;
                    uint64_t r = (c & 0x00FF0000) >> 16;
                    uint64_t a = (c & 0xFF000000) >> 24;
                    local_buf[b_idx] = b | (g << 16) | (r << 32) | (a << 48);
                } else {
                    // 边界外强制填充为 0 (完全透明)
                    local_buf[b_idx] = 0;
                }
            }
        }

        // --- 第二阶段：基于完整数据进行判定 ---
        bool has_content = false;
        bool is_mono = true;
        uint64_t first_val = local_buf[0];

        for (int i = 0; i < 1024; ++i) {
            if (local_buf[i] != 0) has_content = true;
            if (local_buf[i] != first_val) is_mono = false;
        }

        // --- 状态机级联写入 ---
        if (!has_content) {
            tile.is_mono = true;
            tile.mono_value = 0;
        } else if (is_mono) {
            tile.is_mono = true;
            tile.mono_value = first_val;
        } else {
            tile.is_mono = false;
            tile.allocBlock();
            std::memcpy(tile.block, local_buf, sizeof(local_buf));
        }
    };
    if (parallel && tile_count > 4) {
#pragma omp parallel for schedule(dynamic) default(none) \
    shared(tile_count, process_tile)
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    } else {
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    }

    return dst_image;
}

QImage Ex_Imagefunc::Raw8toQImageTileBound(const TileImage &src, QRect tile_bound) {
    auto& map = const_cast<TileImage&>(src).getTileMap();
    auto info = map.getMapInfo();

    // 1. 如果没有指定边界，使用地图自身的逻辑范围
    if (tile_bound.isEmpty()) {
        tile_bound = QRect(info.x_st, info.y_st, info.width(), info.height());
    }

    // 2. 关键点：创建一个以 (0,0) 为起点的画布，
    // 我们必须确保 tile_bound 定义的范围被完整包含在 image 内部
    int img_w = tile_bound.width() * MapInfo::TILESIZE;
    int img_h = tile_bound.height() * MapInfo::TILESIZE;

    QImage dst(img_w, img_h, QImage::Format_ARGB32);
    dst.fill(0);

    // 3. 遍历瓦片
    for (int ty = tile_bound.top(); ty <= tile_bound.bottom(); ++ty) {
        for (int tx = tile_bound.left(); tx <= tile_bound.right(); ++tx) {

            // 如果该瓦片坐标不在地图实际数据范围内，跳过（防止野指针）
            if (!info.contains(tx, ty)) continue;

            auto& tile = map.at(tx, ty);

            // 归一化计算：
            // tx - tile_bound.left() 确保了无论 tile_bound 是负数还是正数，
            // 结果永远是从 0 开始的图像像素坐标。
            int d_start_x = (tx - tile_bound.left()) * MapInfo::TILESIZE;
            int d_start_y = (ty - tile_bound.top()) * MapInfo::TILESIZE;

            // 统一颜色转换 (B, G, R, A 顺序一致)
            auto write_pixel = [&](uint32_t* line, int x, uint64_t raw) {
                uint32_t b = (raw) & 0xFF;
                uint32_t g = (raw >> 16) & 0xFF;
                uint32_t r = (raw >> 32) & 0xFF;
                uint32_t a = (raw >> 48) & 0xFF;
                line[x] = (a << 24) | (r << 16) | (g << 8) | b;
            };

            if (tile.is_mono) {
                uint64_t val = tile.mono_value;
                for (int py = 0; py < MapInfo::TILESIZE; ++py) {
                    uint32_t* line = reinterpret_cast<uint32_t*>(dst.bits() + (d_start_y + py) * dst.bytesPerLine());
                    for (int px = 0; px < MapInfo::TILESIZE; ++px) {
                        write_pixel(line, d_start_x + px, val);
                    }
                }
            } else {
                for (int py = 0; py < MapInfo::TILESIZE; ++py) {
                    uint32_t* line = reinterpret_cast<uint32_t*>(dst.bits() + (d_start_y + py) * dst.bytesPerLine());
                    const uint64_t* src_block = &tile.block[(py << 5)];
                    for (int px = 0; px < MapInfo::TILESIZE; ++px) {
                        write_pixel(line, d_start_x + px, src_block[px]);
                    }
                }
            }
        }
    }
    return dst;
}



TileImage32 Ex_Imagefunc::Pixel32fromQImage(const QImage& src, bool parallel) {
    if (src.isNull()) return TileImage32();

    auto const_src = (src.format() == QImage::Format_ARGB32) ? src : src.convertToFormat(QImage::Format_ARGB32);
    int iw = const_src.width(), ih = const_src.height();

    int px_st = -(iw / 2), py_st = -(ih / 2);
    int px_ed = px_st + iw - 1;
    int py_ed = py_st + ih - 1;

    auto dst_image = TileImage32();
    auto& tile_map = dst_image.getTileMap();
    tile_map.alignTo(MapInfo::fromPixelRect(px_st, py_st, px_ed, py_ed));

    auto info = tile_map.getMapInfo();
    int tile_count = info.count();
    auto* src_bits = const_src.bits();
    int bpl = const_src.bytesPerLine();

    // 提前计算完全包含在图像内部的瓦片坐标边界（不包含边缘被切碎的瓦片）
    // 只有当瓦片的四周像素都在 [px_st, px_ed] 和 [py_st, py_ed] 内部时，才属于绝对内部瓦片
    int inner_tx_st = (px_st >= 0) ? (px_st + 31) / 32 : px_st / 32;
    int inner_tx_ed = (px_ed >= 0) ? px_ed / 32 - 1 : (px_ed - 31) / 32;
    int inner_ty_st = (py_st >= 0) ? (py_st + 31) / 32 : py_st / 32;
    int inner_ty_ed = (py_ed >= 0) ? py_ed / 32 - 1 : (py_ed - 31) / 32;

    auto process_tile = [&](int idx) {
        int tx = info.x_st + (idx % info.width());
        int ty = info.y_st + (idx / info.width());
        auto& tile = tile_map.at(tx, ty);

        int t_px = tx * MapInfo::TILESIZE;
        int t_py = ty * MapInfo::TILESIZE;

        uint32_t local_buf[1024];

        // 区域划分：判断当前瓦片是否属于完全无需边界检查的内部完整瓦片
        if (tx >= inner_tx_st && tx <= inner_tx_ed && ty >= inner_ty_st && ty <= inner_ty_ed) {
            // 完整拷贝分支：按行批量进行内存赋值
            for (int py = 0; py < MapInfo::TILESIZE; ++py) {
                int qy = t_py + py - py_st;
                int qx_st = t_px - px_st;
                const uint32_t* src_line = reinterpret_cast<const uint32_t*>(src_bits + qy * bpl) + qx_st;
                std::memcpy(&local_buf[py << 5], src_line, MapInfo::TILESIZE * sizeof(uint32_t));
            }
        } else {
            // 不完整拷贝（边缘）分支：提前计算图像与该不完整瓦片的交集像素边界
            int local_qy_st = std::max(0, py_st - t_py);
            int local_qy_ed = std::min(MapInfo::TILESIZE, py_st + ih - t_py);
            int local_qx_st = std::max(0, px_st - t_px);
            int local_qx_ed = std::min(MapInfo::TILESIZE, px_st + iw - t_px);

            // 初始化缓冲区为完全透明
            std::memset(local_buf, 0, sizeof(local_buf));

            // 仅在交集有效区域内进行批量行拷贝
            if (local_qy_st < local_qy_ed && local_qx_st < local_qx_ed) {
                size_t copy_bytes = (local_qx_ed - local_qx_st) * sizeof(uint32_t);
                for (int py = local_qy_st; py < local_qy_ed; ++py) {
                    int qy = t_py + py - py_st;
                    int qx_src_st = t_px + local_qx_st - px_st;
                    const uint32_t* src_line = reinterpret_cast<const uint32_t*>(src_bits + qy * bpl) + qx_src_st;
                    std::memcpy(&local_buf[(py << 5) + local_qx_st], src_line, copy_bytes);
                }
            }
        }

        // 状态判定与级联写入
        bool has_content = false;
        bool is_mono = true;
        uint32_t first_val = local_buf[0];

        for (int i = 0; i < 1024; ++i) {
            if (local_buf[i] != 0) has_content = true;
            if (local_buf[i] != first_val) is_mono = false;
        }

        if (!has_content) {
            tile.is_mono = true;
            tile.mono_value = 0;
        } else if (is_mono) {
            tile.is_mono = true;
            tile.mono_value = first_val;
        } else {
            tile.is_mono = false;
            tile.allocBlock();
            std::memcpy(tile.block, local_buf, sizeof(local_buf));
        }
    };

    if (parallel && tile_count > 4) {
#pragma omp parallel for schedule(dynamic) default(none) shared(tile_count, process_tile)
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    } else {
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    }

    return dst_image;
}

QImage Ex_Imagefunc::Pixel32toQImageTileBound(const TileImage32 &src, QRect tile_bound) {
    auto& map = const_cast<TileImage32&>(src).getTileMap();
    auto info = map.getMapInfo();

    if (tile_bound.isEmpty()) {
        tile_bound = QRect(info.x_st, info.y_st, info.width(), info.height());
    }

    int img_w = tile_bound.width() * MapInfo::TILESIZE;
    int img_h = tile_bound.height() * MapInfo::TILESIZE;

    QImage dst(img_w, img_h, QImage::Format_ARGB32);
    dst.fill(0);

    for (int ty = tile_bound.top(); ty <= tile_bound.bottom(); ++ty) {
        for (int tx = tile_bound.left(); tx <= tile_bound.right(); ++tx) {
            if (!info.contains(tx, ty)) continue;

            auto& tile = map.at(tx, ty);
            int d_start_x = (tx - tile_bound.left()) * MapInfo::TILESIZE;
            int d_start_y = (ty - tile_bound.top()) * MapInfo::TILESIZE;

            if (tile.is_mono) {
                uint32_t val = static_cast<uint32_t>(tile.mono_value);
                for (int py = 0; py < MapInfo::TILESIZE; ++py) {
                    uint32_t* dst_line = reinterpret_cast<uint32_t*>(dst.bits() + (d_start_y + py) * dst.bytesPerLine()) + d_start_x;
                    std::fill_n(dst_line, MapInfo::TILESIZE, val);
                }
            } else {
                for (int py = 0; py < MapInfo::TILESIZE; ++py) {
                    uint32_t* dst_line = reinterpret_cast<uint32_t*>(dst.bits() + (d_start_y + py) * dst.bytesPerLine()) + d_start_x;
                    const uint32_t* src_block_line = reinterpret_cast<const uint32_t*>(&tile.block[(py << 5)]);
                    std::memcpy(dst_line, src_block_line, MapInfo::TILESIZE * sizeof(uint32_t));
                }
            }
        }
    }
    return dst;
}



void Ex_Imagefunc::convertTileImage32ToRaw8(const TileImage32 &src, TileImage &dst, bool parallel) {
    auto& src_map = const_cast<TileImage32&>(src).getTileMap();
    auto info = src_map.getMapInfo();
    int tile_count = info.count();

    dst.setPixelType(PixelType::Raw8);
    auto& dst_map = dst.getTileMap();
    dst_map.alignTo(info);

    Pixel pixel_tool;

    auto process_tile = [&](int idx) {
        int tx = info.x_st + (idx % info.width());
        int ty = info.y_st + (idx / info.width());

        auto& src_tile = src_map.at(tx, ty);
        auto& dst_tile = dst_map.at(tx, ty);

        dst_tile.is_mono = src_tile.is_mono;

        if (src_tile.is_mono) {
            Pixel::Pixel32 s_mono;
            s_mono.data = static_cast<uint32_t>(src_tile.mono_value);

            Pixel::Raw8Pixel d_mono;
            d_mono.ch.b = s_mono.ch.b;
            d_mono.ch.g = s_mono.ch.g;
            d_mono.ch.r = s_mono.ch.r;
            d_mono.ch.a = s_mono.ch.a;

            dst_tile.mono_value = d_mono.data;
        } else {
            dst_tile.allocBlock();
            const Pixel::Pixel32* src_ptr = reinterpret_cast<const Pixel::Pixel32*>(src_tile.block);
            Pixel::Raw8Pixel* dst_ptr = reinterpret_cast<Pixel::Raw8Pixel*>(dst_tile.block);

            pixel_tool.BatchPixel32ToRaw8SIMD(src_ptr, dst_ptr, 1024);
        }
    };

    if (parallel && tile_count > 4) {
#pragma omp parallel for schedule(dynamic) default(none) shared(tile_count, process_tile)
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    } else {
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    }
}


void Ex_Imagefunc::convertRaw8ToTileImage32(const TileImage &src, TileImage32 &dst, bool parallel) {
    auto& src_map = const_cast<TileImage&>(src).getTileMap();
    auto info = src_map.getMapInfo();
    int tile_count = info.count();

    auto& dst_map = dst.getTileMap();
    dst_map.alignTo(info);

    Pixel pixel_tool;

    auto process_tile = [&](int idx) {
        int tx = info.x_st + (idx % info.width());
        int ty = info.y_st + (idx / info.width());

        auto& src_tile = src_map.at(tx, ty);
        auto& dst_tile = dst_map.at(tx, ty);

        dst_tile.is_mono = src_tile.is_mono;

        if (src_tile.is_mono) {
            Pixel::Raw8Pixel s_mono;
            s_mono.data = src_tile.mono_value;

            Pixel::Pixel32 d_mono;
            d_mono.ch.b = static_cast<uint8_t>(s_mono.ch.b);
            d_mono.ch.g = static_cast<uint8_t>(s_mono.ch.g);
            d_mono.ch.r = static_cast<uint8_t>(s_mono.ch.r);
            d_mono.ch.a = static_cast<uint8_t>(s_mono.ch.a);

            dst_tile.mono_value = d_mono.data;
        } else {
            dst_tile.allocBlock();
            const Pixel::Raw8Pixel* src_ptr = reinterpret_cast<const Pixel::Raw8Pixel*>(src_tile.block);
            Pixel::Pixel32* dst_ptr = reinterpret_cast<Pixel::Pixel32*>(dst_tile.block);

            pixel_tool.BatchRaw8ToPixel32SIMD(src_ptr, dst_ptr, 1024);
        }
    };

    if (parallel && tile_count > 4) {
#pragma omp parallel for schedule(dynamic) default(none) shared(tile_count, process_tile)
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    } else {
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    }
}

namespace {
// 核心流管线：统一处理 原地/异地、Mono压缩状态、以及 SIMD 批量转换
template <typename PixelSrc, typename PixelDst,
          PixelDst (*MonoFunc)(PixelSrc),
          void (Pixel::*SIMDFunc)(const PixelSrc*, PixelDst*, size_t)>
void transformPipeline(const TileImage& src, TileImage& dst, PixelType dst_type, bool parallel) {
    bool is_inplace = (&src == &dst);

    // 1. 如果是异地转换，先让 dst 完美单向对齐 src 的网格空间
    if (!is_inplace) {
        dst.getTileMap().clearAndFree();
        dst.getTileMap().alignTo(const_cast<TileImage&>(src).getTileMap().getMapInfo());
    }

    auto& src_map = const_cast<TileImage&>(src).getTileMap();
    auto& dst_map = dst.getTileMap();
    auto info = src_map.getMapInfo();
    int tile_count = info.count();

    // 实例化一个临时 Pixel 对象用以调用内部的 Batch SIMD 虚接口/类成员函数
    Pixel pixel_api;

    // 核心单瓦片转换闭包
    auto process_tile = [&](int idx) {
        int tx = info.x_st + (idx % info.width());
        int ty = info.y_st + (idx / info.width());

        auto& s_tile = src_map.at(tx, ty);
        auto& d_tile = dst_map.at(tx, ty);

        if (s_tile.is_mono) {
            // 状态 A：单色压缩瓦片转换
            PixelSrc s_pix;
            s_pix.data = s_tile.mono_value;

            // 异地或原地，都直接计算出转换后的 Mono 别名
            uint64_t d_mono_val = MonoFunc(s_pix).data;

            // 释放已有内存（主要预防异地转换时 dst 原本含有残留 block）
            if (!is_inplace) d_tile.releaseBlock();
            d_tile.is_mono = true;
            d_tile.mono_value = d_mono_val;
        }
        else {
            // 状态 B：实体像素块转换
            const PixelSrc* s_buf = reinterpret_cast<const PixelSrc*>(s_tile.block);

            if (is_inplace) {
                // 原地转换：直接利用原本的内存块作为 SIMD 的 src 与 dst
                PixelDst* d_buf = reinterpret_cast<PixelDst*>(s_tile.block);
                (pixel_api.*SIMDFunc)(s_buf, d_buf, 1024);
            }
            else {
                // 异地转换：为 dst 申请全新块，随后执行高吞吐量 SIMD 封包
                d_tile.releaseBlock();
                d_tile.is_mono = false;
                d_tile.allocBlock();

                PixelDst* d_buf = reinterpret_cast<PixelDst*>(d_tile.block);
                (pixel_api.*SIMDFunc)(s_buf, d_buf, 1024);
            }
        }
    };

    // 2. 运行时真正分支选择：彻底隔离多线程调度开销
    if (parallel && tile_count > 4) {
#pragma omp parallel for schedule(dynamic) default(none) \
    shared(tile_count, process_tile)
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    } else {
        for (int idx = 0; idx < tile_count; ++idx) {
            process_tile(idx);
        }
    }

    // 3. 图像逻辑格式状态同步
    dst.setPixelType(dst_type);
}
}


void Ex_Imagefunc::convertRaw8ToFilter12(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Raw8Pixel, Pixel::Filter12Pixel,
            &Pixel::Raw8ToFilter12, &Pixel::BatchRaw8ToFilter12SIMD>(
                src, dst, PixelType::Filter12, parallel);
}

void Ex_Imagefunc::convertFilter12ToRaw8(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Filter12Pixel, Pixel::Raw8Pixel,
            &Pixel::Filter12ToRaw8, &Pixel::BatchFilter12ToRaw8SIMD>(
                src, dst, PixelType::Raw8, parallel);
}


void Ex_Imagefunc::convertFilter12ToComp15(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Filter12Pixel, Pixel::Comp15Pixel,
            &Pixel::Filter12ToComp15, &Pixel::BatchFilter12ToComp15SIMD>(
                src, dst, PixelType::Comp15, parallel);
}

void Ex_Imagefunc::convertComp15ToFilter12(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Comp15Pixel, Pixel::Filter12Pixel,
            &Pixel::Comp15ToFilter12, &Pixel::BatchComp15ToFilter12SIMD>(
                src, dst, PixelType::Filter12, parallel);
}


void Ex_Imagefunc::convertRaw8ToComp15(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Raw8Pixel, Pixel::Comp15Pixel,
            &Pixel::Raw8ToComp15, &Pixel::BatchRaw8ToComp15SIMD>(
                src, dst, PixelType::Comp15, parallel);
}

void Ex_Imagefunc::convertComp15ToRaw8(const TileImage& src, TileImage& dst, bool parallel) {
    transformPipeline<Pixel::Comp15Pixel, Pixel::Raw8Pixel,
            &Pixel::Comp15ToRaw8, &Pixel::BatchComp15ToRaw8SIMD>(
                src, dst, PixelType::Raw8, parallel);
}




