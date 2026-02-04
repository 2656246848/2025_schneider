/**
 * @file System_Config.h
 * @brief 全局配置层 - 包含时钟、物理基准、系统常数
 */

#ifndef SYSTEM_CONFIG_H_
#define SYSTEM_CONFIG_H_

// 引入 Device 头文件以获取 DEVICE_SYSCLK_FREQ 定义
#include "f28002x_device.h"

// ==========================================================================
// 1. 物理层基准定义 (Physical Base Values) - 【新增】从 Function.h 移入
// ==========================================================================
// 这些值定义了 PU = 1.0 时对应的物理量
// --------------------------------------------------------------------------
#define BASE_VOLTAGE_1          400.0f          // 一次侧基准电压 (V)
#define BASE_VOLTAGE_2          75.0f           // 二次侧基准电压 (V)
#define BASE_CURRENT_1          1.5f            // 基准电流 (A)
#define BASE_POWER              (BASE_VOLTAGE_1 * BASE_CURRENT_1) // 600W

// ==========================================================================
// 2. 标幺化转换宏 (PU Macros) - 【新增】从 Function.h 移入
// ==========================================================================
#define TO_PU(val, base)        ((float32_t)(val) / (base))
#define FROM_PU(pu, base)       ((float32_t)(pu) * (base))

// ==========================================================================
// 3. 全系统唯一时基 (Time Base)
// ==========================================================================
// 控制环路频率 (20kHz -> 50us)
#define SYS_CONTROL_FREQ_HZ     40000
#define CTRL_PERIOD_S           (1.0f / SYS_CONTROL_FREQ_HZ)
#define SYS_CONTROL_PERIOD_US   (1000000 / SYS_CONTROL_FREQ_HZ) // 25us (注意你原注释写50us但计算是25us，请核对)

// 硬件开关频率 (200kHz)
#define SWITCHING_FREQ          200000.0f
// PWM 周期计数值 (用于 HAL_PWM_Init)
#define SYS_PWM_PRD_TICKS       ((uint32_t)(DEVICE_SYSCLK_FREQ / (2.0f * SWITCHING_FREQ)))

// ==========================================================================
// 4. 任务调度周期 (Task Periods)
// ==========================================================================
#define TASK_PERIOD_500US       500
#define TASK_PERIOD_1MS         1000
#define TASK_PERIOD_5MS         5000
#define TASK_PERIOD_100MS       100000

// 自动计算计数器阈值 (Tick Counts)
#define TICKS_500US             (TASK_PERIOD_500US / SYS_CONTROL_PERIOD_US)
#define TICKS_1MS               (TASK_PERIOD_1MS   / SYS_CONTROL_PERIOD_US)
#define TICKS_5MS               (TASK_PERIOD_5MS   / SYS_CONTROL_PERIOD_US)
#define TICKS_100MS             (TASK_PERIOD_100MS / SYS_CONTROL_PERIOD_US)

// ==========================================================================
// 5. 辅助计算宏 (Helpers)
// ==========================================================================
#define EPWM_CLK_FREQ           100000000LL
#define NS_TO_TICKS(ns)         ((ns) * (EPWM_CLK_FREQ / 1000000000LL))

// PID 系数归一化助手: Ki_Dig = Ki_Analog * Ts
#define PID_DIGITAL_KI(Ki_Hz)   ((Ki_Hz) * CTRL_PERIOD_S)

#endif /* SYSTEM_CONFIG_H_ */
