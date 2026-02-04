#ifndef MYFILTER_H_
#define MYFILTER_H_

#include "driverlib.h"
#include "device.h"
#include "Project_Hardware_Cfg.h"

/* ==============================================================================
 * 算法状态结构体定义
 * 职责：定义不同算法所需的 RAM 空间大小。
 * 这些结构体在这里公开，是为了让 Hardware_Cfg.c 能静态分配内存。
 * ============================================================================== */

// 1. 中值平均滤波器的私有状态 (需要外部分配 FIFO 缓冲区)
typedef struct {
    uint16_t* fifo_ptr;
    uint16_t  fifo_idx;
} MedianAvg_State;

// 2. 滑动平均滤波器 (SMA) 的私有状态 (支持 O(1) 优化)
typedef struct {
    uint16_t* fifo_ptr;
    uint16_t  fifo_idx;
    uint32_t  sum_raw;
} SMA_State;

// 3. 一阶低通滤波器 (LPF) 的私有状态 (极致精简)
typedef struct {
    float32_t last_out;
} LPF_State;

/* ==============================================================================
 * 算法插件函数声明
 * 注意：所有签名必须与 Function.h 中的 FilterFunc 完全一致：
 * uint16_t (*)(const Sensing_Map*, void*, uint16_t)
 * ============================================================================== */

/**
 * @brief 极速块平均算法 (DMA 专用预处理)
 * @note 将 DMA 搬运回来的块数据压缩为 1 个平均值。
 * 使用 static inline 确保在任何调用处（如 ramfunc 段）都能高效执行。
 */
static inline uint16_t Math_DMABlock_Average(volatile uint16_t* buffer)
{
    uint32_t sum = 0;
    uint16_t i;
    // 编译器会自动优化此循环（RPT 指令）
    for(i = 0; i < DMA_BLOCK_SIZE; i++) {
        sum += buffer[i];
    }
    // 利用位移替代除法 (前提：DMA_BLOCK_SIZE 必须是 2 的幂)
    #if DMA_BLOCK_SIZE == 8
        return (uint16_t)(sum >> 3);
    #elif DMA_BLOCK_SIZE == 4
        return (uint16_t)(sum >> 2);
    #else
        return (uint16_t)(sum / DMA_BLOCK_SIZE);
    #endif
}

/**
 * @brief 中值平均滤波器插件 (剔除极值) - O(N)
 */
uint16_t Filter_MedianAverage_Step(const Sensing_Map* cfg, void* var, uint16_t raw);

/**
 * @brief 滑动平均滤波器插件 (Rolling Sum) - O(1)
 */
uint16_t Filter_SMA_Step(const Sensing_Map* cfg, void* var, uint16_t raw);

/**
 * @brief 一阶低通滤波器插件 (IIR LPF) - O(1)
 */
uint16_t Filter_LPF_Step(const Sensing_Map* cfg, void* var, uint16_t raw);

#endif /* MYFILTER_H_ */
