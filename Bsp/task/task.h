#ifndef TASK_H
#define TASK_H

#include "main.h"
//#include "task3.h"
//#include "task2.h"
//#include "PID.h"
//
//// 1. 定义任务事件位域结构体 (节省内存且逻辑清晰)
//typedef struct {
//    volatile uint16_t Tick_50us : 1;
//    volatile uint16_t Tick_500us : 1;
//    volatile uint16_t Tick_1ms : 1;
//    volatile uint16_t Tick_5ms : 1;
//    volatile uint16_t Tick_100ms : 1;
//    volatile uint16_t reserved : 11;
//} TaskEvents;
//
//// 2. 定义调度器结构体
//typedef struct {
//    TaskEvents Event;
//} TaskScheduler;

//extern TaskScheduler g_Scheduler;
//
//// 任务管理器状态枚举
//typedef enum {
//    STATE_WAIT_VIN,
//    STATE_REFLOW,
//    STATE_SOFT_START,
//    STATE_RUNNING,
//    STATE_SHUTDOWN
//} SystemState;
//
//extern SystemState Boost_currentState;
//extern SystemState currentState;
//
//
//
///*系统状态管理*/
//typedef struct
//{
//    float32_t UI_SET;
//    float32_t UO_SET;
//
//    uint8_t  Mode;//取1:buck，0:boost
//    uint16_t Power_On_Times;//第几次上电(每断一次电源，但不断驱动会使该变量增加)
//    uint32_t cnt;//控制软起动
//    uint8_t Vin_test;//检测输入标志
//    uint8_t ENABLE_PID;//使能PID标志
//    uint8_t ENABLE_Droop;//使能下垂标志
//    uint8_t ALL_MOS_OFF_FLAG;//MOS全关断标志
//    uint8_t ON_LOAR_FLAG;//接通负载标志
//    uint8_t Parallel_operation_Flag;//并机运行标志
//
//    bool Operation_MODE;//true:开启并机模式
//    float32_t R_Value;
//
//    //软启动变量
//    uint32_t software_Start_T;
//    uint32_t software_hold_T;
//    float32_t D_m;//仅软开关过程设置的占空比
//    float32_t V_init;//软启动起始电压
//    float32_t D_Vo;//闭环软启动目标值增量
//
//    //adc采样量
//    float32_t V1;//一次侧电压adc转换成的实际值
//    float32_t V2;//二次侧电压adc转换成的实际值
//    float32_t I1_1;//一次侧电流adc转换成的实际值
//    float32_t I1_2;
//    float32_t I2;//二次侧电流adc转换成的实际值
//
//    float32_t D_real;//buck模式上管占空比
//    float32_t D2_real;//buck模式下管占空比
//    float32_t cal_Leq;//计算得到的等效电感
//    float32_t cal_fs;//计算得到的频率
//    float32_t Fs;//频率设置
//    uint16_t t_dead;//单边死区时间设置
//    float32_t I_ZVS;//电感负电流目标值
//
//    float32_t Cal_P;//计算的功率
//    //UI
//    bool LOCK;
//    float32_t I_rx;
//
//
//} SysState;
//
//extern void (*Alpha_State_Ptr)(void);
//extern SysState MySys;
//extern void T_Init(SysState*p);
//extern inline void lookup_tdead_Izvs_tol(float32_t Uin_set, float32_t Uout_set);
//inline void SetDeadParam(float32_t uin, float32_t uout, float32_t power);
//
//void Clear_MySys(SysState*p);
////void T1_Wait_Vin();
////void T2_Reflow_tube();
////void T3_Soft_Start();//软启动
////void T4_Simple_Module();//单模块运行
////void T4_Simple_Module2();//单模块2运行
////void T4_Double_Module();//双模块
//void Tx_Module_ALL_OFF();



#endif
