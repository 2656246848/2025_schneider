/**
 * @file System_Config.h
 * @brief 全局时基与物理常数定义
 * * @note 质变点：
 * 1. 它是工程中唯一的“时间源头”。修改此处频率，全系统的采样、控制、调度将自动同步。
 * 2. 严禁在此包含业务逻辑头文件（如 PID.h），保持其纯粹性以避免循环包含。
 */


#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

// --- 1. 全系统唯一频率源头 ---
#define SYS_CONTROL_FREQ_HZ     40000          // 核心控制频率 20kHz
#define CTRL_PERIOD_S       (1.0f / SYS_CONTROL_FREQ_HZ) // 控制周期：0.00005s
#define SYS_CONTROL_PERIOD_US   (1000000 / SYS_CONTROL_FREQ_HZ) // 50us

// --- 2. 任务周期定义 (单位: us) ---
#define TASK_PERIOD_500US       500
#define TASK_PERIOD_1MS         1000
#define TASK_PERIOD_5MS         5000
#define TASK_PERIOD_100MS       100000

// --- 3. 定时器自动计算分频计数 (TICKS) ---
#define TICKS_500US    (TASK_PERIOD_500US / SYS_CONTROL_PERIOD_US)
#define TICKS_1MS      (TASK_PERIOD_1MS   / SYS_CONTROL_PERIOD_US)
#define TICKS_5MS      (TASK_PERIOD_5MS   / SYS_CONTROL_PERIOD_US)
#define TICKS_100MS    (TASK_PERIOD_100MS / SYS_CONTROL_PERIOD_US)

// ---  开关频率设定 ---
#define SWITCHING_FREQ          200000.0f       // 目标开关频率 100kHz
#define SYS_PWM_PRD_TICKS       ((uint32_t)(DEVICE_SYSCLK_FREQ / (2.0f * SWITCHING_FREQ)))
// --- 4. 控制环路时间常数 ---
#define CONTROL_PERIOD_US       (1000000.0f / SWITCHING_FREQ) // 对应 10us

// --- 4. EPWM时钟   ---
#define EPWM_CLK_FREQ           100000000LL  // 通常与系统时钟一致
#define NS_TO_TICKS(ns)         ((ns) * (EPWM_CLK_FREQ / 1000000000LL))


//// --- 硬件物理常数 ---
//#define V_REF                   3.3f            // ADC 参考电压，通常为 3.3V
//#define ADC_RESOLUTION          4095.0f         // 12位 ADC 的最大值 (2^12 - 1)

//// --- 标幺化基准值 (Base Values) ---
//// 这些值通常略大于系统的硬件极限值，确保 PU 值永远不会溢出 1.0
//#define BASE_VOLTAGE_1            400.0f           // 一次侧电压基准值 400V (对应 PU=1.0)
//#define BASE_VOLTAGE_2            75.0f           // 二次侧电压基准值 75V (对应 PU=1.0)
//#define BASE_CURRENT_1            1.5f           // 电流基准值 20A (对应 PU=1.0)
//#define BASE_POWER              (BASE_VOLTAGE_1 * BASE_CURRENT_1)          // 功率基准值 500W (对应 PU=1.0)



// ==========================================================================
//  6. PID 系数归一化助手
// ==========================================================================
// 将模拟域积分系数 (Ki_Hz) 转换为数字域系数 (Ki_Dig)
// Ki_Dig = Ki_Analog * Ts
#define PID_DIGITAL_KI(Ki_Hz)   ((Ki_Hz) * SYS_CONTROL_PERIOD_S)


#endif
