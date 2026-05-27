#pragma GCC target("sse4.1")

#include "pixel.h"

// Formula: (v * 4096 + 127) / 255
Pixel::Filter12Pixel Pixel::Raw8ToFilter12(Raw8Pixel v8) {
    Filter12Pixel v12;
    v12.ch.r = (uint16_t)(((uint32_t)v8.ch.r * 4096 + 127) / 255);
    v12.ch.g = (uint16_t)(((uint32_t)v8.ch.g * 4096 + 127) / 255);
    v12.ch.b = (uint16_t)(((uint32_t)v8.ch.b * 4096 + 127) / 255);
    v12.ch.a = (uint16_t)(((uint32_t)v8.ch.a * 4096 + 127) / 255);
    return v12;
}

// Formula: (v * 255 + 2048) / 4096
Pixel::Raw8Pixel Pixel::Filter12ToRaw8(Filter12Pixel v12) {
    Raw8Pixel v8;
    v8.ch.r = (uint16_t)(((uint32_t)v12.ch.r * 255 + 2048) >> 12);
    v8.ch.g = (uint16_t)(((uint32_t)v12.ch.g * 255 + 2048) >> 12);
    v8.ch.b = (uint16_t)(((uint32_t)v12.ch.b * 255 + 2048) >> 12);
    v8.ch.a = (uint16_t)(((uint32_t)v12.ch.a * 255 + 2048) >> 12);
    return v8;
}

// Premultiply and Scale: (C * A / 4096) * (32768 / 4096) = (C * A) / 512
Pixel::Comp15Pixel Pixel::Filter12ToComp15(Filter12Pixel v12) {
    Comp15Pixel v15;
    uint32_t a = v12.ch.a;
    v15.ch.r = (uint16_t)(((uint32_t)v12.ch.r * a + 256) >> 9);
    v15.ch.g = (uint16_t)(((uint32_t)v12.ch.g * a + 256) >> 9);
    v15.ch.b = (uint16_t)(((uint32_t)v12.ch.b * a + 256) >> 9);
    v15.ch.a = v12.ch.a;
    return v15;
}

// Un-premultiply and Scale: (C * 512 / A), branchless clamp to 4096
Pixel::Filter12Pixel Pixel::Comp15ToFilter12(Comp15Pixel v15) {
    Filter12Pixel v12;
    uint32_t a      = v15.ch.a;
    uint32_t a_zero = (a != 0);
    uint32_t div    = a + (a == 0);

    uint32_t r = (((uint32_t)v15.ch.r << 9) + (div >> 1)) / div * a_zero;
    uint32_t g = (((uint32_t)v15.ch.g << 9) + (div >> 1)) / div * a_zero;
    uint32_t b = (((uint32_t)v15.ch.b << 9) + (div >> 1)) / div * a_zero;

    v12.ch.r = (uint16_t)(r - ((r - 4096) & -(r > 4096)));
    v12.ch.g = (uint16_t)(g - ((g - 4096) & -(g > 4096)));
    v12.ch.b = (uint16_t)(b - ((b - 4096) & -(b > 4096)));
    v12.ch.a = v15.ch.a;
    return v12;
}

// Convert components to 12-bit then premultiply and scale: (C12 * A12 + 256) >> 9
Pixel::Comp15Pixel Pixel::Raw8ToComp15(Raw8Pixel v8) {
    Comp15Pixel v15;

    uint32_t a12 = (uint32_t)(((uint32_t)v8.ch.a * 4096 + 127) / 255);
    uint32_t r12 = (uint32_t)(((uint32_t)v8.ch.r * 4096 + 127) / 255);
    uint32_t g12 = (uint32_t)(((uint32_t)v8.ch.g * 4096 + 127) / 255);
    uint32_t b12 = (uint32_t)(((uint32_t)v8.ch.b * 4096 + 127) / 255);

    v15.ch.r = (uint16_t)((r12 * a12 + 256) >> 9);
    v15.ch.g = (uint16_t)((g12 * a12 + 256) >> 9);
    v15.ch.b = (uint16_t)((b12 * a12 + 256) >> 9);
    v15.ch.a = (uint16_t)a12;

    return v15;
}

// Un-premultiply and downscale to 8-bit: (C * 255) / (A12 * 8), branchless clamp to 255
Pixel::Raw8Pixel Pixel::Comp15ToRaw8(Comp15Pixel v15) {
    Raw8Pixel v8;
    uint32_t a12    = v15.ch.a;
    uint32_t a_zero = (a12 != 0);
    uint32_t div    = a12 + (a12 == 0);

    uint32_t div_total = div << 3;
    uint32_t r = (((uint32_t)v15.ch.r * 255) + (div_total >> 1)) / div_total * a_zero;
    uint32_t g = (((uint32_t)v15.ch.g * 255) + (div_total >> 1)) / div_total * a_zero;
    uint32_t b = (((uint32_t)v15.ch.b * 255) + (div_total >> 1)) / div_total * a_zero;

    v8.ch.r = (uint16_t)((r | -(r >> 8)) & 0xFF);
    v8.ch.g = (uint16_t)((g | -(g >> 8)) & 0xFF);
    v8.ch.b = (uint16_t)((b | -(b >> 8)) & 0xFF);
    v8.ch.a = (uint16_t)(((a12 * 255) + 2048) >> 12);
    return v8;
}

// Batch SIMD: 8 pixels per loop. Bitwise map: (X << 4) | (X >> 4) + (X > 0)
void Pixel::BatchRaw8ToFilter12SIMD(const Raw8Pixel *src, Filter12Pixel *dst, size_t count) {
    if (!IsInitialized) InitPixelOptimizations();
    size_t i = 0;
    for (; i + 7 < count; i += 8) {
        __m128i r0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));
        __m128i r1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 2]));
        __m128i r2 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 4]));
        __m128i r3 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 6]));

        __m128i v12_0 = _mm_or_si128(_mm_slli_epi16(r0, 4), _mm_srli_epi16(r0, 4));
        __m128i v12_1 = _mm_or_si128(_mm_slli_epi16(r1, 4), _mm_srli_epi16(r1, 4));
        __m128i v12_2 = _mm_or_si128(_mm_slli_epi16(r2, 4), _mm_srli_epi16(r2, 4));
        __m128i v12_3 = _mm_or_si128(_mm_slli_epi16(r3, 4), _mm_srli_epi16(r3, 4));

        __m128i mask0 = _mm_cmpeq_epi16(r0, _mm_setzero_si128());
        __m128i mask1 = _mm_cmpeq_epi16(r1, _mm_setzero_si128());
        __m128i mask2 = _mm_cmpeq_epi16(r2, _mm_setzero_si128());
        __m128i mask3 = _mm_cmpeq_epi16(r3, _mm_setzero_si128());

        v12_0 = _mm_add_epi16(v12_0, _mm_andnot_si128(mask0, _mm_set1_epi16(1)));
        v12_1 = _mm_add_epi16(v12_1, _mm_andnot_si128(mask1, _mm_set1_epi16(1)));
        v12_2 = _mm_add_epi16(v12_2, _mm_andnot_si128(mask2, _mm_set1_epi16(1)));
        v12_3 = _mm_add_epi16(v12_3, _mm_andnot_si128(mask3, _mm_set1_epi16(1)));

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), v12_0);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 2]), v12_1);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 4]), v12_2);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 6]), v12_3);
    }
    for (; i < count; ++i) {
        dst[i].ch.r = (uint16_t)(((uint32_t)src[i].ch.r << 4) | (src[i].ch.r >> 4)) + (src[i].ch.r > 0);
        dst[i].ch.g = (uint16_t)(((uint32_t)src[i].ch.g << 4) | (src[i].ch.g >> 4)) + (src[i].ch.g > 0);
        dst[i].ch.b = (uint16_t)(((uint32_t)src[i].ch.b << 4) | (src[i].ch.b >> 4)) + (src[i].ch.b > 0);
        dst[i].ch.a = (uint16_t)(((uint32_t)src[i].ch.a << 4) | (src[i].ch.a >> 4)) + (src[i].ch.a > 0);
    }
}

// Batch SIMD: 8 pixels per loop. Formula: (v + 8) >> 4, clamped to 255
void Pixel::BatchFilter12ToRaw8SIMD(const Filter12Pixel *src, Raw8Pixel *dst, size_t count) {
    size_t i = 0;
    for (; i + 7 < count; i += 8) {
        __m128i r0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));
        __m128i r1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 2]));
        __m128i r2 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 4]));
        __m128i r3 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 6]));

        __m128i offset = _mm_set1_epi16(8);
        __m128i max_val = _mm_set1_epi16(255);

        __m128i v8_0 = _mm_srli_epi16(_mm_add_epi16(r0, offset), 4);
        __m128i v8_1 = _mm_srli_epi16(_mm_add_epi16(r1, offset), 4);
        __m128i v8_2 = _mm_srli_epi16(_mm_add_epi16(r2, offset), 4);
        __m128i v8_3 = _mm_srli_epi16(_mm_add_epi16(r3, offset), 4);

        v8_0 = _mm_min_epu16(v8_0, max_val);
        v8_1 = _mm_min_epu16(v8_1, max_val);
        v8_2 = _mm_min_epu16(v8_2, max_val);
        v8_3 = _mm_min_epu16(v8_3, max_val);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), v8_0);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 2]), v8_1);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 4]), v8_2);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 6]), v8_3);
    }
    for (; i < count; ++i) {
        uint32_t r = (src[i].ch.r + 8) >> 4; dst[i].ch.r = (uint16_t)(r > 255 ? 255 : r);
        uint32_t g = (src[i].ch.g + 8) >> 4; dst[i].ch.g = (uint16_t)(g > 255 ? 255 : g);
        uint32_t b = (src[i].ch.b + 8) >> 4; dst[i].ch.b = (uint16_t)(b > 255 ? 255 : b);
        uint32_t a = (src[i].ch.a + 8) >> 4; dst[i].ch.a = (uint16_t)(a > 255 ? 255 : a);
    }
}

// Batch SIMD: 4 pixels per loop. Unpack to 32-bit, multiply alpha, blend original Alpha back via SSE4.1
void Pixel::BatchFilter12ToComp15SIMD(const Filter12Pixel *src, Comp15Pixel *dst, size_t count) {
    size_t i = 0;
    for (; i + 3 < count; i += 4) {
        __m128i r0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));
        __m128i r1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 2]));

        __m128i a0 = _mm_shuffle_epi32(_mm_unpacklo_epi16(r0, _mm_setzero_si128()), _MM_SHUFFLE(3, 3, 3, 3));
        __m128i a1 = _mm_shuffle_epi32(_mm_unpackhi_epi16(r0, _mm_setzero_si128()), _MM_SHUFFLE(3, 3, 3, 3));
        __m128i a2 = _mm_shuffle_epi32(_mm_unpacklo_epi16(r1, _mm_setzero_si128()), _MM_SHUFFLE(3, 3, 3, 3));
        __m128i a3 = _mm_shuffle_epi32(_mm_unpackhi_epi16(r1, _mm_setzero_si128()), _MM_SHUFFLE(3, 3, 3, 3));

        __m128i r0_lo = _mm_unpacklo_epi16(r0, _mm_setzero_si128());
        __m128i r0_hi = _mm_unpackhi_epi16(r0, _mm_setzero_si128());
        __m128i r1_lo = _mm_unpacklo_epi16(r1, _mm_setzero_si128());
        __m128i r1_hi = _mm_unpackhi_epi16(r1, _mm_setzero_si128());

        __m128i res0_lo = _mm_srli_epi32(_mm_add_epi32(_mm_mullo_epi32(r0_lo, a0), _mm_set1_epi32(256)), 9);
        __m128i res0_hi = _mm_srli_epi32(_mm_add_epi32(_mm_mullo_epi32(r0_hi, a1), _mm_set1_epi32(256)), 9);
        __m128i res1_lo = _mm_srli_epi32(_mm_add_epi32(_mm_mullo_epi32(r1_lo, a2), _mm_set1_epi32(256)), 9);
        __m128i res1_hi = _mm_srli_epi32(_mm_add_epi32(_mm_mullo_epi32(r1_hi, a3), _mm_set1_epi32(256)), 9);

        __m128i v15_0 = _mm_packus_epi32(res0_lo, res0_hi);
        __m128i v15_1 = _mm_packus_epi32(res1_lo, res1_hi);

        v15_0 = _mm_blend_epi16(v15_0, r0, 0x88);
        v15_1 = _mm_blend_epi16(v15_1, r1, 0x88);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), v15_0);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 2]), v15_1);
    }
    for (; i < count; ++i) {
        uint32_t a = src[i].ch.a;
        dst[i].ch.r = (uint16_t)(((uint32_t)src[i].ch.r * a + 256) >> 9);
        dst[i].ch.g = (uint16_t)(((uint32_t)src[i].ch.g * a + 256) >> 9);
        dst[i].ch.b = (uint16_t)(((uint32_t)src[i].ch.b * a + 256) >> 9);
        dst[i].ch.a = src[i].ch.a;
    }
}

// Batch SIMD: 2 pixels per loop. Un-premultiply using DivMinvLUT, safely handle Alpha==0 and clamp to 4096
void Pixel::BatchComp15ToFilter12SIMD(const Comp15Pixel *src, Filter12Pixel *dst, size_t count) {
    if (!IsInitialized) InitPixelOptimizations();
    size_t i = 0;
    for (; i + 1 < count; i += 2) {
        __m128i r_src = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));

        uint32_t a0 = _mm_extract_epi16(r_src, 3);
        uint32_t a1 = _mm_extract_epi16(r_src, 7);
        uint32_t div0 = DivMinvLUT[a0];
        uint32_t div1 = DivMinvLUT[a1];

        __m128i p0 = _mm_unpacklo_epi16(r_src, _mm_setzero_si128());
        __m128i p1 = _mm_unpackhi_epi16(r_src, _mm_setzero_si128());

        p0 = _mm_slli_epi32(p0, 9);
        p1 = _mm_slli_epi32(p1, 9);

        __m128i prod0_br = _mm_mul_epu32(p0, _mm_set1_epi32(div0));
        __m128i p0_ga = _mm_shuffle_epi32(p0, _MM_SHUFFLE(3, 3, 1, 1));
        __m128i prod0_ga = _mm_mul_epu32(p0_ga, _mm_set1_epi32(div0));

        __m128i res0_b = _mm_shuffle_epi32(prod0_br, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res0_g = _mm_shuffle_epi32(prod0_ga, _MM_SHUFFLE(3, 1, 3, 1));

        __m128i res0 = _mm_unpacklo_epi32(res0_b, res0_g);
        __m128i res0_r = _mm_shuffle_epi32(prod0_br, _MM_SHUFFLE(3, 3, 3, 3));
        res0 = _mm_blend_epi16(res0, res0_r, 0x30);

        __m128i prod1_br = _mm_mul_epu32(p1, _mm_set1_epi32(div1));
        __m128i p1_ga = _mm_shuffle_epi32(p1, _MM_SHUFFLE(3, 3, 1, 1));
        __m128i prod1_ga = _mm_mul_epu32(p1_ga, _mm_set1_epi32(div1));

        __m128i res1_b = _mm_shuffle_epi32(prod1_br, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res1_g = _mm_shuffle_epi32(prod1_ga, _MM_SHUFFLE(3, 1, 3, 1));

        __m128i res1 = _mm_unpacklo_epi32(res1_b, res1_g);
        __m128i res1_r = _mm_shuffle_epi32(prod1_br, _MM_SHUFFLE(3, 3, 3, 3));
        res1 = _mm_blend_epi16(res1, res1_r, 0x30);

        __m128i r_dst = _mm_packus_epi32(res0, res1);

        r_dst = _mm_insert_epi16(r_dst, a0, 3);
        r_dst = _mm_insert_epi16(r_dst, a1, 7);

        __m128i mask0 = _mm_cmpeq_epi16(_mm_set1_epi16(a0), _mm_setzero_si128());
        __m128i mask1 = _mm_cmpeq_epi16(_mm_set1_epi16(a1), _mm_setzero_si128());
        __m128i zero_mask = _mm_unpacklo_epi64(mask0, mask1);
        r_dst = _mm_andnot_si128(zero_mask, r_dst);

        r_dst = _mm_min_epu16(r_dst, _mm_set1_epi16(4096));

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), r_dst);
    }
    for (; i < count; ++i) {
        uint32_t a = src[i].ch.a;
        uint32_t div_lut = DivMinvLUT[a];
        uint32_t mask = (a == 0) ? 0 : 0xFFFF;

        uint32_t b = (uint32_t)(((uint64_t)(src[i].ch.b << 9) * div_lut) >> 32) & mask;
        uint32_t g = (uint32_t)(((uint64_t)(src[i].ch.g << 9) * div_lut) >> 32) & mask;
        uint32_t r = (uint32_t)(((uint64_t)(src[i].ch.r << 9) * div_lut) >> 32) & mask;

        dst[i].ch.b = (uint16_t)(b > 4096 ? 4096 : b);
        dst[i].ch.g = (uint16_t)(g > 4096 ? 4096 : g);
        dst[i].ch.r = (uint16_t)(r > 4096 ? 4096 : r);
        dst[i].ch.a = src[i].ch.a;
    }
}

// Batch SIMD: 4 pixels per loop in 16-bit pipeline. Map RGB via magic constant 33026; map Alpha to 4096
void Pixel::BatchRaw8ToComp15SIMD(const Raw8Pixel *src, Comp15Pixel *dst, size_t count) {
    if (!IsInitialized) InitPixelOptimizations();
    size_t i = 0;
    for (; i + 3 < count; i += 4) {
        __m128i r0 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));
        __m128i r1 = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i + 2]));

        __m128i a0_broadcast = _mm_shufflehi_epi16(_mm_shufflelo_epi16(r0, 0xFF), 0xFF);
        __m128i a1_broadcast = _mm_shufflehi_epi16(_mm_shufflelo_epi16(r1, 0xFF), 0xFF);

        __m128i rgb_a0 = _mm_mullo_epi16(r0, a0_broadcast);
        __m128i rgb_a1 = _mm_mullo_epi16(r1, a1_broadcast);

        __m128i comp_rgb0 = _mm_mulhi_epu16(rgb_a0, _mm_set1_epi16(33026));
        __m128i comp_rgb1 = _mm_mulhi_epu16(rgb_a1, _mm_set1_epi16(33026));

        __m128i a0_mapped = _mm_or_si128(_mm_slli_epi16(r0, 4), _mm_srli_epi16(r0, 4));
        __m128i a1_mapped = _mm_or_si128(_mm_slli_epi16(r1, 4), _mm_srli_epi16(r1, 4));

        __m128i mask0_nz = _mm_cmpeq_epi16(r0, _mm_setzero_si128());
        __m128i mask1_nz = _mm_cmpeq_epi16(r1, _mm_setzero_si128());

        a0_mapped = _mm_add_epi16(a0_mapped, _mm_andnot_si128(mask0_nz, _mm_set1_epi16(1)));
        a1_mapped = _mm_add_epi16(a1_mapped, _mm_andnot_si128(mask1_nz, _mm_set1_epi16(1)));

        __m128i result0 = _mm_blend_epi16(comp_rgb0, a0_mapped, 0x88);
        __m128i result1 = _mm_blend_epi16(comp_rgb1, a1_mapped, 0x88);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), result0);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i + 2]), result1);
    }
    for (; i < count; ++i) {
        uint32_t r = src[i].ch.r;
        uint32_t g = src[i].ch.g;
        uint32_t b = src[i].ch.b;
        uint32_t a = src[i].ch.a;

        dst[i].ch.r = (uint16_t)((r * a * 33026) >> 16);
        dst[i].ch.g = (uint16_t)((g * a * 33026) >> 16);
        dst[i].ch.b = (uint16_t)((b * a * 33026) >> 16);
        dst[i].ch.a = (uint16_t)(a > 0 ? ((a << 4) | (a >> 4)) + 1 : 0);
    }
}

// Batch SIMD: 2 pixels per loop. Un-premultiply, then downscale RGB via 510 and Alpha via 4080 to 8-bit
void Pixel::BatchComp15ToRaw8SIMD(const Comp15Pixel *src, Raw8Pixel *dst, size_t count) {
    if (!IsInitialized) InitPixelOptimizations();
    size_t i = 0;
    for (; i + 1 < count; i += 2) {
        __m128i r_src = _mm_loadu_si128(reinterpret_cast<const __m128i*>(&src[i]));

        uint32_t a0 = _mm_extract_epi16(r_src, 3);
        uint32_t a1 = _mm_extract_epi16(r_src, 7);
        uint32_t div0 = DivMinvLUT[a0];
        uint32_t div1 = DivMinvLUT[a1];

        __m128i p0 = _mm_unpacklo_epi16(r_src, _mm_setzero_si128());
        __m128i p1 = _mm_unpackhi_epi16(r_src, _mm_setzero_si128());

        p0 = _mm_slli_epi32(p0, 12);
        p1 = _mm_slli_epi32(p1, 12);

        __m128i prod0_br = _mm_mul_epu32(p0, _mm_set1_epi32(div0));
        __m128i p0_ga = _mm_shuffle_epi32(p0, _MM_SHUFFLE(3, 3, 1, 1));
        __m128i prod0_ga = _mm_mul_epu32(p0_ga, _mm_set1_epi32(div0));

        __m128i res0_b = _mm_shuffle_epi32(prod0_br, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res0_g = _mm_shuffle_epi32(prod0_ga, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res0 = _mm_unpacklo_epi32(res0_b, res0_g);

        __m128i prod1_br = _mm_mul_epu32(p1, _mm_set1_epi32(div1));
        __m128i p1_ga = _mm_shuffle_epi32(p1, _MM_SHUFFLE(3, 3, 1, 1));
        __m128i prod1_ga = _mm_mul_epu32(p1_ga, _mm_set1_epi32(div1));

        __m128i res1_b = _mm_shuffle_epi32(prod1_br, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res1_g = _mm_shuffle_epi32(prod1_ga, _MM_SHUFFLE(3, 1, 3, 1));
        __m128i res1 = _mm_unpacklo_epi32(res1_b, res1_g);

        __m128i r_dst = _mm_packus_epi32(res0, res1);

        r_dst = _mm_mulhi_epu16(r_dst, _mm_set1_epi16(510));
        __m128i a_mapped = _mm_mulhi_epu16(r_src, _mm_set1_epi16(4080));
        r_dst = _mm_blend_epi16(r_dst, a_mapped, 0x88);

        __m128i mask0 = _mm_cmpeq_epi16(_mm_set1_epi16(a0), _mm_setzero_si128());
        __m128i mask1 = _mm_cmpeq_epi16(_mm_set1_epi16(a1), _mm_setzero_si128());
        __m128i zero_mask = _mm_unpacklo_epi64(mask0, mask1);
        r_dst = _mm_andnot_si128(zero_mask, r_dst);

        r_dst = _mm_min_epu16(r_dst, _mm_set1_epi16(255));

        _mm_storeu_si128(reinterpret_cast<__m128i*>(&dst[i]), r_dst);
    }
    for (; i < count; ++i) {
        uint32_t a = src[i].ch.a;
        uint32_t div_lut = DivMinvLUT[a];
        uint32_t mask = (a == 0) ? 0 : 0xFFFF;

        uint32_t b = (uint32_t)(((uint64_t)(src[i].ch.b << 12) * div_lut) >> 32) & mask;
        uint32_t g = (uint32_t)(((uint64_t)(src[i].ch.g << 12) * div_lut) >> 32) & mask;
        uint32_t r = (uint32_t)(((uint64_t)(src[i].ch.r << 12) * div_lut) >> 32) & mask;

        b = (b * 510) >> 16;
        g = (g * 510) >> 16;
        r = (r * 510) >> 16;

        uint32_t final_a = (a * 4080) >> 16;

        dst[i].ch.b = (uint16_t)(b > 255 ? 255 : b);
        dst[i].ch.g = (uint16_t)(g > 255 ? 255 : g);
        dst[i].ch.r = (uint16_t)(r > 255 ? 255 : r);
        dst[i].ch.a = (uint16_t)(final_a > 255 ? 255 : final_a);
    }
}

// Batch SIMD: 4 pixels per loop. Unpack 8-bit channels into 16-bit channels
void Pixel::BatchPixel32ToRaw8SIMD(const Pixel32 *src, Raw8Pixel *dst, size_t count) {
    size_t i = 0;
    for (; i + 3 < count; i += 4) {
        __m128i src_v = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + i));

        __m128i zero = _mm_setzero_si128();
        __m128i dst_low = _mm_unpacklo_epi8(src_v, zero);
        __m128i dst_high = _mm_unpackhi_epi8(src_v, zero);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), dst_low);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i + 2), dst_high);
    }
    for (; i < count; ++i) {
        dst[i].ch.b = src[i].ch.b;
        dst[i].ch.g = src[i].ch.g;
        dst[i].ch.r = src[i].ch.r;
        dst[i].ch.a = src[i].ch.a;
    }
}

// Batch SIMD: 4 pixels per loop. Pack 16-bit channels down to 8-bit unsigned channels
void Pixel::BatchRaw8ToPixel32SIMD(const Raw8Pixel *src, Pixel32 *dst, size_t count) {
    size_t i = 0;
    for (; i + 3 < count; i += 4) {
        __m128i src_low = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + i));
        __m128i src_high = _mm_loadu_si128(reinterpret_cast<const __m128i*>(src + i + 2));

        __m128i dst_v = _mm_packus_epi16(src_low, src_high);

        _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), dst_v);
    }
    for (; i < count; ++i) {
        dst[i].ch.b = static_cast<uint8_t>(src[i].ch.b);
        dst[i].ch.g = static_cast<uint8_t>(src[i].ch.g);
        dst[i].ch.r = static_cast<uint8_t>(src[i].ch.r);
        dst[i].ch.a = static_cast<uint8_t>(src[i].ch.a);
    }
}
