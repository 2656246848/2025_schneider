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
