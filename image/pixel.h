#ifndef PIXEL_H
#define PIXEL_H

#include <cstdint>
#include <emmintrin.h>
#include <smmintrin.h>

/**
 * @brief 像素格式转换类
 * 支持 Raw8(0~255)、Filter12(0~4096) 与 Comp15(0~32768, 预乘) 之间的相互转换
 */
class Pixel {
public:
    typedef uint16_t Mono12Pixel;    // 12位单通道掩码/灰度类型，值域 [0 ~ 4096]（与 Filter12Pixel 像素的各通道底层类型及值域完全对齐）

    union Pixel32 {
        uint32_t data;
        struct {
            uint8_t b; // [0 ~ 255]
            uint8_t g; // [0 ~ 255]
            uint8_t r; // [0 ~ 255]
            uint8_t a; // [0 ~ 255]
        } ch;
    };

    union Raw8Pixel {
        uint64_t data;
        struct {
            uint16_t b; // [0 ~ 255]
            uint16_t g; // [0 ~ 255]
            uint16_t r; // [0 ~ 255]
            uint16_t a; // [0 ~ 255]
        } ch;
    };

    union Filter12Pixel {
        uint64_t data;
        struct {
            uint16_t b; // [0 ~ 4096] (逻辑 1.0 = 4096)
            uint16_t g; // [0 ~ 4096]
            uint16_t r; // [0 ~ 4096]
            uint16_t a; // [0 ~ 4096]
        } ch;
    };

    union Comp15Pixel {
        uint64_t data;
        struct {
            uint16_t b; // [0 ~ 32768] (逻辑 1.0 = 32768)
            uint16_t g; // [0 ~ 32768]
            uint16_t r; // [0 ~ 32768]
            uint16_t a; // [0 ~ 4096]  注：Alpha保持12位以利于混合运算
        } ch;
    };

public:

    static Filter12Pixel Raw8ToFilter12(Raw8Pixel v8);

    static Raw8Pixel Filter12ToRaw8(Filter12Pixel v12);

    static Comp15Pixel Filter12ToComp15(Filter12Pixel v12);

    static Filter12Pixel Comp15ToFilter12(Comp15Pixel v15);

    static Comp15Pixel Raw8ToComp15(Raw8Pixel v8);

    static Raw8Pixel Comp15ToRaw8(Comp15Pixel v15);



    static uint32_t DivMinvLUT[4097]; // 反预乘除法魔数查找表: (X / Alpha) -> (X * LUT[Alpha]) >> 32
    static bool IsInitialized;

    static void InitPixelOptimizations() {
        if (IsInitialized) return;
        DivMinvLUT[0] = 0; // 规避除 0，Alpha = 0 情况由算法内掩码无分支处理
        for (uint32_t a = 1; a <= 4096; ++a) {
            DivMinvLUT[a] = (uint32_t)((1ULL << 32) / a); // 2^32 定点放大率
        }
        IsInitialized = true;
    }

    Pixel() {
        InitPixelOptimizations();
    }

    void BatchRaw8ToFilter12SIMD(const Raw8Pixel *src, Filter12Pixel *dst, size_t count = TILELEN);
    void BatchFilter12ToRaw8SIMD(const Filter12Pixel *src, Raw8Pixel *dst, size_t count = TILELEN);
    void BatchFilter12ToComp15SIMD(const Filter12Pixel *src, Comp15Pixel *dst, size_t count = TILELEN);
    void BatchComp15ToFilter12SIMD(const Comp15Pixel *src, Filter12Pixel *dst, size_t count = TILELEN);
    void BatchRaw8ToComp15SIMD(const Raw8Pixel *src, Comp15Pixel *dst, size_t count = TILELEN);
    void BatchComp15ToRaw8SIMD(const Comp15Pixel *src, Raw8Pixel *dst, size_t count = TILELEN);

//pixel <--> pixel32
    void BatchPixel32ToRaw8SIMD(const Pixel32 *src, Raw8Pixel *dst, size_t count);
    void BatchRaw8ToPixel32SIMD(const Raw8Pixel *src, Pixel32 *dst, size_t count);
private:
    static const int TILELEN = 1024;

    static inline struct AutoGlobalInitializer {
        AutoGlobalInitializer() {
            Pixel::InitPixelOptimizations();
        }
    } auto_run_;
};

// 静态成员变量初始化
inline uint32_t Pixel::DivMinvLUT[4097] = {0};
inline bool Pixel::IsInitialized = false;

#endif // PIXEL_H
