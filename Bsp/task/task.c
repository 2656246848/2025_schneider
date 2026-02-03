#include "mypwm.h"
#include "task.h"

//SysState MySys;

///*任务指针状态初始化*/
//SystemState currentState = STATE_WAIT_VIN;
//SystemState Boost_currentState = STATE_WAIT_VIN;

// 实际定义并初始化
TaskScheduler g_Scheduler = {0};

//void (*Alpha_State_Ptr)(void) = NULL;  // Base States pointer
//void (*A_Task_Ptr)(void);       // State pointer A branch--双模块
//void (*B_Task_Ptr)(void);       // State pointer B branch--单模块
//
////static float Soft_Start_T=1e-4;//续流充电1ms，最小值是5e-5(一个定时器中断周期)
////static float Soft_Start_hold_T=6;//软启动持续400ms
//
////查表进行设置
////inline void lookup_tdead_Izvs_tol(float32_t Uin_set, float32_t Uout_set)
////{
////    uint16_t i = 0;
////    MySys.t_dead = t_dead_default;//默认死区时间150ns
////    MySys.I_ZVS = I_ZVS_default;//默认负电流1.0A
////    for (i = 0; i < (sizeof(g_rules)/sizeof(g_rules[0])); ++i)
////    {
////        if (fabsf(Uin_set  - (float)g_rules[i].uin ) <= 0.5f && fabsf(Uout_set - (float)g_rules[i].uout) <= 0.5f)
////        {
////            MySys.t_dead =  g_rules[i].tdead;
////            MySys.I_ZVS =  g_rules[i].Izvs;
////        }
////    }
////}
//#define VOLTAGE_TOLERANCE 5  // 电压匹配容差 ±3V
//inline void SetDeadParam(float32_t uin, float32_t uout, float32_t power)
//{
////    int i =0;
////    for (i = 0; i < sizeof(g_rules)/sizeof(g_rules[0]); i++)
////    {
////        if (abs(g_rules[i].uin - uin) <= VOLTAGE_TOLERANCE &&
////            abs(g_rules[i].uout - uout) <= VOLTAGE_TOLERANCE &&
////            power >= g_rules[i].p_min &&
////            power <  g_rules[i].p_max)
////        {
////            MySys.t_dead = g_rules[i].tdead;
////            MySys.I_ZVS  = g_rules[i].Izvs;
////            return;
////        }
////    }
////
////    // 没找到匹配规则，使用默认值
////    MySys.t_dead = t_dead_default;//默认死区时间250ns
////    MySys.I_ZVS = I_ZVS_default;//默认负电流1.2A
//}
//
//
//
//void Clear_MySys(SysState*p)//每当输入断开执行此程序
//{
//    p->Power_On_Times++;
//    p->ALL_MOS_OFF_FLAG=1;
//    p->ENABLE_PID=0;
//    p->ENABLE_Droop =0;
//    p->Vin_test=0;
//    p->cnt=0;
//    p->D_m=0.0;
//    p->LOCK = false;
//    p->Operation_MODE = true;
//    //lcd显示解锁
//    while(p->ALL_MOS_OFF_FLAG==0)//一直等到完成所有开关关断
//    {
//        Tx_Module_ALL_OFF();//开关全关掉且退出死区模式
//    }
//    Alpha_State_Ptr = &ProcessStateMachine;
//}
//
//
//void T_Init(SysState*p)//指针初始化函数
//{
////    p->ALL_MOS_OFF_FLAG=1;
////    p->ENABLE_PID=0;
////    p->Power_On_Times=0;
////    p->Vin_test=0;
////    p->cnt=0;
////
////    p->ON_LOAR_FLAG = 0;
////    p->Parallel_operation_Flag  = 0;
////    p->R_Value = R;
////    p->I_rx = 0.0;
////
////    p->LOCK = false;
////
////    p->software_Start_T=(int)(Soft_Start_T*20000);//转换成次数，20e3是根据定时器频率算的
////    p->software_hold_T=(int)(Soft_Start_hold_T*20000);
////    p->V1=0.0f;//一次侧电压adc转换成的实际值
////    p->V2=0.0f;//二次侧电压adc转换成的实际值
////    p->I1_1=0.0f;//一次侧电流adc转换成的实际值
////    p->I1_2=0.0f;
////    p->I2=0.0f;//二次侧电流adc转换成的实际值
////    p->D_m=0.0;
////    //lookup_tdead_Izvs_tol(MySys.UI_SET, MySys.UO_SET);
////    SetDeadParam(MySys.UI_SET, MySys.UO_SET,500.0);
////    p->D_real =0.0;
////    p->D2_real =0.0;
////    p->cal_Leq = Ln;
////    p->Cal_P = 0.0f;
////    if(p->UI_SET>p->UO_SET)
////    {
////        Alpha_State_Ptr = &ProcessStateMachine;
////        p->Mode = 1;//buck模式
////        p->Fs = 1.5e5;
////        p->cal_fs=p->Fs;
////        p->V_init = p->UO_SET/4;
////    }
////    else if(p->UI_SET<=p->UO_SET)//boost模式
////    {
////        Alpha_State_Ptr = &Boost_ProcessStateMachine;
////        p->Mode = 0;
////        p->Fs = 1.5e5;//初始150K开关频率
////        p->cal_fs=p->Fs;
////        p->V_init = p->UI_SET*1.5f;
////    }
////    p->D_Vo=(p->UO_SET-p->V_init)/(int)(p->software_hold_T);
//}
//
//void Tx_Module_ALL_OFF()//开关管全关断
//{
//    EPwm2Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
//    EPwm7Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
//    EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_RED, false);
//    EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_FED, false);
//    EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_RED, false);
//    EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_FED, false);
//    D_set=0.0;
//    M1_MOS_OFF();
//    M2_MOS_OFF();
//    MySys.ALL_MOS_OFF_FLAG=1;
//
//}

