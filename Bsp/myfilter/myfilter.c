#include "myfilter.h"

/* ==============================================================================
 * 算法实现插件
 * ============================================================================== */
#include "System_Config.h" // 确保能看到 DMA_BLOCK_SIZE

// ... 原有的滤波器结构体定义 (MedianAvg_State, SMA_State 等) ...


/**
 * @brief 中值平均滤波器插件 (单步迭代优化版)
 * @note 复杂度: O(N) - 遍历寻找极值。适用于剔除明显的开关尖峰。
 */
#pragma CODE_SECTION(Filter_MedianAverage_Step, ".TI.ramfunc");
uint16_t Filter_MedianAverage_Step(const Sensing_Map* cfg, void* var, uint16_t raw) {
    // 强制类型转换为私有状态
    MedianAvg_State* s = (MedianAvg_State*)var;

    uint16_t* p_buf = s->fifo_ptr;
    const uint16_t n = cfg->filter_depth;
    uint16_t idx    = s->fifo_idx;

    uint32_t sum     = 0;
    uint16_t max_val = 0;
    uint16_t min_val = 4095;
    uint16_t i;

    // 更新环形缓冲区
    p_buf[idx] = raw;
    if (++idx >= n) idx = 0;
    s->fifo_idx = idx;

    // 寻找极值并求和 (O(N))
    for (i = 0; i < n; i++) {
        uint16_t val = p_buf[i];
        sum += val;
        if (val > max_val) max_val = val;
        if (val < min_val) min_val = val;
    }

    if (n > 2) {
        return (uint16_t)((sum - max_val - min_val) / (n - 2));
    }
    return raw;
}

/**
 * @brief 滑动平均滤波器 (SMA) - O(1) 累加和优化版
 * @note 复杂度: O(1) - 无论 fifo_size 多大，计算耗时恒定。
 */
#pragma CODE_SECTION(Filter_SMA_Step, ".TI.ramfunc");
uint16_t Filter_SMA_Step(const Sensing_Map* cfg, void* var, uint16_t raw) {
    SMA_State* s = (SMA_State*)var;
    uint16_t* p_buf = s->fifo_ptr;
    uint16_t idx = s->fifo_idx;

    // 一进一出逻辑：减去最老的，加上最新的
    s->sum_raw = s->sum_raw - p_buf[idx] + raw;

    // 更新缓冲区
    p_buf[idx] = raw;
    if (++idx >= cfg->filter_depth) idx = 0;
    s->fifo_idx = idx;

    // 直接除以窗口大小 (建议 N 为 2 的幂以优化为位移)
    return (uint16_t)(s->sum_raw / cfg->filter_depth);
}

/**
 * @brief 一阶低通滤波器 (LPF) - 工业级首选
 * @note 复杂度: O(1) - 极速，无需缓冲区，相位延迟可控。
 * 公式: $y[k] = y[k-1] + \alpha \cdot (x[k] - y[k-1])$
 */
#pragma CODE_SECTION(Filter_LPF_Step, ".TI.ramfunc");
uint16_t Filter_LPF_Step(const Sensing_Map* cfg, void* var, uint16_t raw) {
    LPF_State* s = (LPF_State*)var;

    // alpha 系数：建议根据系统截止频率预计算好。
    // 例如：0.1f 滤波强，0.5f 响应快
    const float32_t alpha = 0.2f;

    // 执行滤波计算
    s->last_out += alpha * ((float32_t)raw - s->last_out);

    return (uint16_t)s->last_out;
}
