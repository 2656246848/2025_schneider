#ifndef MYPWM_H
#define MYPWM_H

#include "main.h"
#include "task.h"
#include "System_Config.h"
#include "Project_Types.h"

// 这种宏定义在编译时会被直接展开，性能处于巅峰
/**
 * @brief 修正后的 CMPA 更新宏（对应官方 CMPA 高 16 位逻辑）
 * @param base EPWM 模块基地址
 * @param val  16 位的计数值 (Ticks)
 */
#define UPDATE_DUTY(base, val)  (HWREGH((base) + EPWM_O_CMPA + 1U) = (uint16_t)(val))

#define UPDATE_DUTY_B(base, val) (HWREGH((base) + EPWM_O_CMPB + 1U) = (uint16_t)(val))

void HAL_PWM_UpdateVF(PowerConverter* p, float32_t Fs, float32_t duty_pu);//变频
void HAL_PWM_InitLeg(PowerConverter* p, uint16_t leg_idx, uint16_t period_ticks);//初始化
void Converter_UpdateControl(PowerConverter* p,float32_t duty);//占空比调节
void HAL_PWM_DisableOutputs(PowerConverter* p);
void HAL_PWM_EnableOutputs(PowerConverter* p);

#endif  // end of BOARD_H definition
