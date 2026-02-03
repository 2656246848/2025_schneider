#ifndef MYPWM_H
#define MYPWM_H

#include "main.h"
#include "task.h"
#include "BUCK_BOOST_Fuction.h"

// 这种宏定义在编译时会被直接展开，性能处于巅峰
/**
 * @brief 修正后的 CMPA 更新宏（对应官方 CMPA 高 16 位逻辑）
 * @param base EPWM 模块基地址
 * @param val  16 位的计数值 (Ticks)
 */
#define UPDATE_DUTY(base, val)  (HWREGH((base) + EPWM_O_CMPA + 1U) = (uint16_t)(val))

#define UPDATE_DUTY_B(base, val) (HWREGH((base) + EPWM_O_CMPB + 1U) = (uint16_t)(val))

//
////#define OPEN_M1_POW_MOS
////#define OPEN_M1_FWD_MOS
//
//////#define software_T_Finsh (software_T+202)//软开关完成时间
////
////
//// EPWM2 -> myEPWM2 Pinmux
////
////
//// EPWM2_A - GPIO Settings
////
//#define GPIO_PIN_EPWM2_A 2
//#define myEPWM2_EPWMA_GPIO 2
//#define myEPWM2_EPWMA_PIN_CONFIG GPIO_2_EPWM2_A
////
//// EPWM2_B - GPIO Settings
////
//#define GPIO_PIN_EPWM2_B 3
//#define myEPWM2_EPWMB_GPIO 3
//#define myEPWM2_EPWMB_PIN_CONFIG GPIO_3_EPWM2_B
//
////
//// EPWM7 -> myEPWM7 Pinmux
////
////
//// EPWM7_A - GPIO Settings
////
//#define GPIO_PIN_EPWM7_A 12
//#define myEPWM7_EPWMA_GPIO 12
//#define myEPWM7_EPWMA_PIN_CONFIG GPIO_12_EPWM7_A
////
//// EPWM7_B - GPIO Settings
////
//#define GPIO_PIN_EPWM7_B 13
//#define myEPWM7_EPWMB_GPIO 13
//#define myEPWM7_EPWMB_PIN_CONFIG GPIO_13_EPWM7_B
////
//// EPWM Configurations
////
////*****************************************************************************
//#define myEPWM2_BASE EPWM2_BASE
//#define myEPWM2_TBPRD 250
//#define myEPWM2_COUNTER_MODE EPWM_COUNTER_MODE_UP_DOWN
//#define myEPWM2_TBPHS 0
//#define myEPWM2_CMPA 125
//#define myEPWM2_CMPB 125
//#define myEPWM2_CMPC 0
//#define myEPWM2_CMPD 0
//#define myEPWM2_DBRED 15
//#define myEPWM2_DBFED 15
//#define myEPWM2_TZA_ACTION EPWM_TZ_ACTION_HIGH_Z
//#define myEPWM2_TZB_ACTION EPWM_TZ_ACTION_HIGH_Z
//#define myEPWM2_INTERRUPT_SOURCE EPWM_INT_TBCTR_DISABLED
//#define myEPWM7_BASE EPWM7_BASE
//#define myEPWM7_TBPRD 250
//#define myEPWM7_COUNTER_MODE EPWM_COUNTER_MODE_UP_DOWN
//#define myEPWM7_TBPHS 0
//#define myEPWM7_CMPA 125
//#define myEPWM7_CMPB 125
//#define myEPWM7_CMPC 0
//#define myEPWM7_CMPD 0
//#define myEPWM7_DBRED 15
//#define myEPWM7_DBFED 15
//#define myEPWM7_TZA_ACTION EPWM_TZ_ACTION_HIGH_Z
//#define myEPWM7_TZB_ACTION EPWM_TZ_ACTION_HIGH_Z
//#define myEPWM7_INTERRUPT_SOURCE EPWM_INT_TBCTR_DISABLED
//
////Epwm
//#define INT_myEPWM2 INT_EPWM2
//#define INT_myEPWM2_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP3
//extern __interrupt void INT_myEPWM2_ISR(void);
//extern uint32_t PWM_cont;
//extern uint16_t PWM_Delay_time_up;
//extern uint16_t PWM_Delay_time_down;
//
//void    Epwm_PinMux_init();
////void    Epwm_ASYSCTL_init();
//void    MY_EPWM_init(SysState *p);
//void    Epwm_SYNC_init();
//void    EPWM_init();
//void    EPWM_INTERRUPT_init();
//void    buck_EPWM_DSET(float32_t D);
//void    boost_EPWM_DSET(float32_t D);
//void    EPWM_DSET_common(float32_t D);
//
//void M1_MOS_OFF();
//void M2_MOS_OFF();
//void MOS_ALLOFF();
////void EPWM_FORCE_OUT(volatile struct EPWM_REGS *EPwmR,char FORCE_STATE);
////void EPWM_FORCE_OUT_OFF();
//void Dead_Band_OPEN(uint32_t base,uint32_t Delay_time_up,uint32_t Delay_time_down);
//void Epwm_Fs_Update(float32_t Fs);
//void Epwm_Deadtime_Update(uint16_t PWM_Delay_time_up_new,uint16_t PWM_Delay_time_down_new);//调死区
//
////仅限非死区互补模式时使用
//#define OPEN_M1_POW_MOS EPwm2Regs.CMPB.bit.CMPB=EPwm2Regs.TBPRD;//模块1功率管（buck）对应2B
//#define OPEN_M1_FWD_MOS EPwm2Regs.CMPA.bit.CMPA=0;
//#define OPEN_M2_POW_MOS EPwm7Regs.CMPB.bit.CMPB=0;
//#define OPEN_M2_FWD_MOS EPwm7Regs.CMPA.bit.CMPA=EPwm7Regs.TBPRD;
////TBPRDHR
//#define CLOSE_M1_POW_MOS EPwm2Regs.CMPB.bit.CMPB=0;
//#define CLOSE_M1_FWD_MOS EPwm2Regs.CMPA.bit.CMPA=EPwm2Regs.TBPRD;
//#define CLOSE_M2_POW_MOS EPwm7Regs.CMPB.bit.CMPB=EPwm7Regs.TBPRD;
//#define CLOSE_M2_FWD_MOS EPwm7Regs.CMPA.bit.CMPA=0;
//

void HAL_PWM_UpdateVF(PowerConverter* p, float32_t Fs, float32_t duty_pu);//变频
void HAL_PWM_InitLeg(const PWM_Leg* leg, uint16_t period_ticks);//初始化
void Converter_UpdateControl(PowerConverter* p,float32_t duty);//占空比调节

#endif  // end of BOARD_H definition
