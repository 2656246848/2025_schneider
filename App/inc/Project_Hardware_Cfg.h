#ifndef PROJECT_HARDWARE_CFG_H_
#define PROJECT_HARDWARE_CFG_H_

#include "main.h"
#include "BUCK_BOOST_Fuction.h" // 包含结构体定义 (Sensing_Map, ConverterConfig等)

// ==============================================================================
// 1. 全局宏定义 (对外暴露，用于 DMA 和 算法)
// ==============================================================================

// DMA 块传输大小 (必须是 2 的幂，用于位移优化)
// 这是一个“真理”参数，影响 DMA 配置和 ProcessEngine 算法
#define DMA_BLOCK_SIZE      8
// 系统最大支持的 DMA 通道数 (根据 RAM 数组分配)
#define MAX_DMA_CHANNELS    6


// ==============================================================================
// 2. 全局变量声明 (extern)
// ==============================================================================

// DMA 原始数据缓冲区 (分配在 RAMGS0)
// mydma.c 和 ProcessEngine 需要访问它
extern volatile uint16_t g_AdcRawBuffers[MAX_DMA_CHANNELS][DMA_BLOCK_SIZE];

// ==============================================================================
// 3. 配置表对外声明
// ==============================================================================

// 硬件采样映射表
extern const Sensing_Map G_Sensing_Table[];

// 采样通道总数 (计数器)
extern const uint16_t G_Sensing_Num;

// PWM 桥臂配置表
extern const PWM_Leg G_PWM_Leg_Table[];
extern const uint16_t G_Total_Legs;

// 系统顶层配置描述符 (main 函数使用)
extern const ConverterConfig G_Default_System_Config_V1;

#endif /* PROJECT_HARDWARE_CFG_H_ */
