#ifndef TILEBASE_H
#define TILEBASE_H

#include <memclip.h>
#include <rect.h>
#include <algorithm>
#include <new>



struct MapInfo {
    int x_st = 0, y_st = 0;
    int x_to = -1, y_to = -1;

    static constexpr int TILESIZE = 32;

    int width() const { return (x_to < x_st) ? 0 : (x_to - x_st + 1); }
    int height() const { return (y_to < y_st) ? 0 : (y_to - y_st + 1); }
    int count() const { return width() * height(); }

    bool contains(int x, int y) const {
        return x >= x_st && x <= x_to && y >= y_st && y <= y_to;
    }
    bool operator==(const MapInfo& o) const {
        return x_st == o.x_st && y_st == o.y_st && x_to == o.x_to && y_to == o.y_to;
    }

    static int calcTile(int x) {
        return ((x) >= 0 ? (x) / TILESIZE : ((x + 1) / TILESIZE) - 1);
    }

    Rect toPixelRect() const {
        if (count() <= 0) {
            return Rect{0, 0, 0, 0};
        }
        return Rect{
            x_st * TILESIZE,
                    y_st * TILESIZE,
                    (x_to + 1) * TILESIZE - 1,
                    (y_to + 1) * TILESIZE - 1
        };
    }

    static MapInfo fromPixelRect(int px_st, int py_st, int px_to, int py_to) {
        if (px_to < px_st || py_to < py_st) {
            return MapInfo();
        }
        return MapInfo{
            calcTile(px_st),
                    calcTile(py_st),
                    calcTile(px_to),
                    calcTile(py_to)
        };
    }

    static MapInfo fromPixelRect(const Rect& rect) {
        return fromPixelRect(rect.left(), rect.top(), rect.right(), rect.bottom());
    }
};

// 1. 行为特征表：手动模拟虚表，消除每个 Tile 的 vptr
struct TileTrait {
    void (*construct)(void*);            // 默认构造并初始化为“0对象”
    void (*copymove)(void* dest, const void* src); // 拷贝移动/移动语义
    bool (*isZero)(const void*);         // 0对象检测
    void (*destruct)(void*);             // 析构
};


// 2. TileMapBase：空间管理与通用算法基类
class TileMapBase {
public:
    virtual ~TileMapBase() { clearAndFree(); }

    // 空间管理：单向对齐
    void alignTo(const MapInfo& target) {
        if (!(mapinfo == target)) realloc_internal(target);
    }

    // 空间管理：双向相互对齐
    static void syncAlign(TileMapBase& a, TileMapBase& b) {
        MapInfo union_info;
        union_info.x_st = std::min(a.mapinfo.x_st, b.mapinfo.x_st);
        union_info.y_st = std::min(a.mapinfo.y_st, b.mapinfo.y_st);
        union_info.x_to = std::max(a.mapinfo.x_to, b.mapinfo.x_to);
        union_info.y_to = std::max(a.mapinfo.y_to, b.mapinfo.y_to);
        a.alignTo(union_info);
        b.alignTo(union_info);
    }


    // 矩阵瘦身：收缩边界至实际非零区域
    void shrinkToFit() {
        if (!mc || mapinfo.count() == 0) return;

        int rx_st = mapinfo.x_to, ry_st = mapinfo.y_to;
        int rx_to = mapinfo.x_st, ry_to = mapinfo.y_st;
        bool has_content = false;

        const char* data_ptr = (const char*)mc->data();
        for (int y = mapinfo.y_st; y <= mapinfo.y_to; ++y) {
            for (int x = mapinfo.x_st; x <= mapinfo.x_to; ++x) {
                int idx = (y - mapinfo.y_st) * mapinfo.width() + (x - mapinfo.x_st);
                if (!trait->isZero(data_ptr + idx * tile_size)) {
                    rx_st = std::min(rx_st, x); ry_st = std::min(ry_st, y);
                    rx_to = std::max(rx_to, x); ry_to = std::max(ry_to, y);
                    has_content = true;
                }
            }
        }

        if (has_content) realloc_internal({rx_st, ry_st, rx_to, ry_to});
        else clearAndFree();
    }
public:
    // 暴露接口：默认执行，允许在创建后选择不执行
    void setDestructOnClear(bool enable) { m_destruct_on_clear = enable; }

    void clearAndFree() {
        if (mc) {
            char* p = (char*)mc->data();
            if (m_destruct_on_clear && trait) {
                for (int i = 0; i < mapinfo.count(); ++i) {
                    trait->destruct(p + i * tile_size);
                }
            }
            MemPool::save(mc);
            mc = nullptr;
        }
        mapinfo = MapInfo();
    }

    const MapInfo& getMapInfo() const { return mapinfo; }

protected:
    bool m_destruct_on_clear = true; // 默认执行底层 Tile 的析构
protected:
    TileMapBase() = default;
    MemClip* mc = nullptr;
    MapInfo mapinfo;
    const TileTrait* trait = nullptr;
    size_t tile_size = 0;



    void realloc_internal(const MapInfo& next) {
        int n_count = next.count();
        if (n_count <= 0) { clearAndFree(); return; }

        MemClip* next_mc = MemPool::take(n_count * tile_size);
        char* next_ptr = (char*)next_mc->data();

        for (int i = 0; i < n_count; ++i) {
            trait->construct(next_ptr + i * tile_size);
        }

        if (mc) {
            char* curr_ptr = (char*)mc->data();
            for (int y = next.y_st; y <= next.y_to; ++y) {
                for (int x = next.x_st; x <= next.x_to; ++x) {
                    if (mapinfo.contains(x, y)) {
                        int n_idx = (y - next.y_st) * next.width() + (x - next.x_st);
                        int c_idx = (y - mapinfo.y_st) * mapinfo.width() + (x - mapinfo.x_st);
                        trait->copymove(next_ptr + n_idx * tile_size, curr_ptr + c_idx * tile_size);
                    }
                }
            }
            for (int i = 0; i < mapinfo.count(); ++i) {
                trait->destruct(curr_ptr + i * tile_size);
            }
            MemPool::save(mc);
        }

        mc = next_mc;
        mapinfo = next;
    }


};

// 3. TileMap 模板：提供类型安全的接口
template <typename T>
class TileMap : public TileMapBase {
public:
    TileMap() {
        this->tile_size = sizeof(T);
        static const TileTrait t = {
            [](void* p) { new (p) T(); },
            [](void* d, const void* s) {
                *(T*)d = std::move(*(T*)s);
            },
            [](const void* p) { return ((const T*)p)->isZero(); },
            [](void* p) { ((T*)p)->~T(); },
        };
        this->trait = &t;
    }

    TileMap(const TileMap&) = delete;
    TileMap& operator=(const TileMap&) = delete;

    // 在 TileMap 模板类中添加移动构造与移动赋值支持
    TileMap(TileMap&& o) noexcept {
        this->mc = o.mc;
        this->mapinfo = o.mapinfo;
        this->trait = o.trait;
        this->tile_size = o.tile_size;
        this->m_destruct_on_clear = o.m_destruct_on_clear;
        o.mc = nullptr;
        o.mapinfo = MapInfo();
    }

    TileMap& operator=(TileMap&& o) noexcept {
        if (this != &o) {
            clearAndFree();
            this->mc = o.mc;
            this->mapinfo = o.mapinfo;
            this->trait = o.trait;
            this->tile_size = o.tile_size;
            this->m_destruct_on_clear = o.m_destruct_on_clear;
            o.mc = nullptr;
            o.mapinfo = MapInfo();
        }
        return *this;
    }
    T& at(int x, int y) {
        int idx = (y - mapinfo.y_st) * mapinfo.width() + (x - mapinfo.x_st);
        return ((T*)mc->data())[idx];
    }

};

#endif
