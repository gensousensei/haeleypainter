#ifndef TRANSFORM_SAMPLER_H
#define TRANSFORM_SAMPLER_H

/*
 * 使用说明：
 * - TileSampler::generate_lut: 根据缩放因子 t 计算 5x5 权重矩阵。
 * - TileSampler::get_weight: 根据采样点小数坐标从 LUT 获取插值权重。
 * - 无状态封装：全静态函数，无私有数据成员。
 */

#ifndef TILE_SAMPLER_H
#define TILE_SAMPLER_H

struct Weight2x2 {
    float w11, w12, w21, w22;
};

typedef Weight2x2 WeightTable5x5[5][5];

class TileSampler {
public:
    /**
     * @brief 生成 5x5 权重查找表
     * @param t 缩放比例因子 (约束于 0.1 ~ 2.0)
     * @param table 输出查找表数组
     */
    static void generate_lut(float t, WeightTable5x5& table) {
        const float midpoints[5] = {0.1f, 0.3f, 0.5f, 0.7f, 0.9f};
        float clamped_t = (t < 0.1f) ? 0.1f : ((t > 2.0f) ? 2.0f : t);

        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 5; ++j) {
                float xi = midpoints[i];
                float yj = midpoints[j];

                float a1x = 0.5f - (xi - 0.5f) / clamped_t;
                float a1y = 0.5f - (yj - 0.5f) / clamped_t;

                if (a1x < 0.0f) a1x = 0.0f; else if (a1x > 1.0f) a1x = 1.0f;
                if (a1y < 0.0f) a1y = 0.0f; else if (a1y > 1.0f) a1y = 1.0f;

                float a2x = 1.0f - a1x;
                float a2y = 1.0f - a1y;

                table[i][j].w11 = a1x * a1y;
                table[i][j].w12 = a1x * a2y;
                table[i][j].w21 = a2x * a1y;
                table[i][j].w22 = a2x * a2y;
            }
        }
    }

    /**
     * @brief 从 LUT 获取权重
     * @param table 预计算好的查找表
     * @param frac_x 小数坐标 [0.0, 1.0)
     * @param frac_y 小数坐标 [0.0, 1.0)
     * @return Weight2x2 权重矩阵
     */
    static Weight2x2 get_weight(const WeightTable5x5& table, float frac_x, float frac_y) {
        int idx_x = static_cast<int>(frac_x * 5.0f);
        int idx_y = static_cast<int>(frac_y * 5.0f);

        if (idx_x < 0) idx_x = 0; else if (idx_x > 4) idx_x = 4;
        if (idx_y < 0) idx_y = 0; else if (idx_y > 4) idx_y = 4;

        return table[idx_x][idx_y];
    }
};

#endif // TILE_SAMPLER_H
#endif // TRANSFORM_SAMPLER_H
