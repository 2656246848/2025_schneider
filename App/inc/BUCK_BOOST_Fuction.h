/**
 * @file BUCK_BOOST_Fuction.h
 * @brief 业务逻辑接口层 (API)
 * @note 本文件只包含函数声明，不包含结构体定义！
 */

#ifndef BUCK_BOOST_FUCTION_H
#define BUCK_BOOST_FUCTION_H

#ifdef __cplusplus
extern "C" {
#endif

/*==============================================================================
 * 1. 外部依赖
 *============================================================================*/
#include "main.h"
#include "Project_Types.h" // <--- 核心依赖：必须包含类型定义

/*==============================================================================
 * 2. 核心接口 API (Public Methods)
 *============================================================================*/

/** @brief 采样处理引擎：硬件数据 -> 滤波 -> 标幺化 */
void Sensing_ProcessEngine(PowerConverter* p);

/** @brief 对象初始化：注入配置并完成硬件预设 */
void Converter_Init(PowerConverter* p, const ConverterConfig* config);

/** @brief 采样引擎包装函数 (50us ISR 调用) */
void Converter_UpdateMeasurements(PowerConverter* p);

/** @brief 控制闭环：根据状态机执行 PID 运算 (50us ISR 调用) */
void Converter_ControlLoop(PowerConverter* p);

/** @brief 状态机调度：管理软启动、保护复位等逻辑 (1ms Task 调用) */
void Converter_StateMachine(PowerConverter* p);

/** @brief 数据转换：将标幺值还原为物理单位用于 UI (100ms Task 调用) */
void Converter_RefreshPhysicalValues(PowerConverter* p);

/** @brief 安全保护检查：检测过压、过流等异常 */
bool Converter_CheckProtection(PowerConverter* p);

/*==============================================================================
 * 3. 外部全局引用
 *============================================================================*/
// 全局唯一的运行实例
extern PowerConverter g_Converter;

#ifdef __cplusplus
}
#endif

#endif // BUCK_BOOST_FUCTION_H
