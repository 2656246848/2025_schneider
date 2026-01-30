#include "mypwm.h"
#include "main.h"
#include "timer.h"
#include "madc.h"
#include "pid.h"
#include "myspi.h"
#include "Lcd_Driver.h"
//#include "oled.h"
#include "myiic.h"
#include "GUI.h"
#include "Uart.h"
#include "mydma.h"
#include "key.h"
#include "ui.h"
#include "link.h"

#pragma CODE_SECTION(Cal_Fs,".TI.ramfunc");

int16_t write_once=0;//初始化操作标志
float32_t Last_fs =0.0;

void Cal_Fs(SysState*p);
void R_LOAD_test(SysState*p);
void Parallel_operation(SysState*p);

void my_delay_us(uint32_t time)//比系统更准
{
    SysCtl_delay((time*100-9)/5);
}

void BSP_init()
{
    EALLOW;
    //GPIO_init();
    Keys_init();
    Timer0_init();
    initializeDMA();
    MY_Adc_init();//ADC
    MySPI_init();
    mySCI_init();
    EDIS;
}

void main(void){
    #ifdef _FLASH
    memcpy(&RamfuncsLoadStart, &RamfuncsLoadEnd, (size_t)&RamfuncsRunStart);
    #endif

    // 1.系统初始化
    Device_init();
    Device_initGPIO();
    Interrupt_initModule();//初始化PIE和CPU中断标志
//     Initialize the PIE vector table with pointers to the shell interrupt
//     Service Routines (ISR).
    Interrupt_initVectorTable();

    //2.结构体、变量初始化
    //默认输入输出
    MySys.UI_SET = Uin_default;
    MySys.UO_SET = Uo_default;
    T_Init(&MySys);
    if(MySys.UI_SET>MySys.UO_SET){
        PID_W_Init(&Vo_pid,&pidParams1,MySys.UO_SET);//PID参数初始化,设定输出电压
    }
    else{
        PID_W_Init(&Vo_pid,&pidParams2,MySys.UO_SET);//PID参数初始化,设定输出电压
    }

    //3.外设初始化
    BSP_init();

    //4.屏幕初始化
    UI_Init();

    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    MY_EPWM_init(&MySys);//PWM初始化
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

    configCPUTimer(myCPUTIMER0_BASE, DEVICE_SYSCLK_FREQ, 50);//SysCtl_enablePeripheral后才能开启定时器0-->20kHZ

    Interrupt_enableMaster();// Enables CPU interrupts
    CPUTimer_startTimer(myCPUTIMER0_BASE);


    while(1)
    {
        if(Timer0_1_Task)//50us一次
        {
            if(MySys.Mode)//buck 模式
            {
                MySys.Vin_test = (MySys.V1 > ENABLE_VIN) ? 1 : 0;//更新输入电压状态
            }
            else//boost模式
            {
                MySys.Vin_test = (MySys.V2 > ENABLE_VIN) ? 1 : 0;//更新输入电压状态
            }

           (*Alpha_State_Ptr)();
           //更新占空比
           if(MySys.ENABLE_PID)
           {
               if(Alpha_State_Ptr==&ProcessStateMachine)
               {
                   PID_OUT_DUTY(&Vo_pid);
               }
               else if(Alpha_State_Ptr==&Boost_ProcessStateMachine)
               {
                   Boost_PID_OUT_DUTY(&Vo_pid);
               }
           }
            Timer0_1_Task=0;
        }
        if(Timer0_9_Task)//
        {
            R_LOAD_test(&MySys);//负载检测
            SCI_FSM();//串口通信
            if(!MySys.Mode)//boost模式要检测并机和带载状态
            {
                //Parallel_operation(&MySys);//并机检测
            }
            Timer0_9_Task=0;
        }
        if(Timer0_11_Task)//500us执行一次
        {
            if(MySys.Operation_MODE){//并机模式
//                SCI_FSM();//串口通信
                if(MySys.ENABLE_Droop)//下垂控制是PID频率的1/5
                {
                    if(MySys.Operation_MODE)
                    {
                        Droop_Control(&Vo_pid);
                    }
                }
            }
            Timer0_11_Task=0;
        }
        if(Timer0_101_Task)//5ms
       {
            if(!MySys.LOCK)//非锁死状态可以按键设置
            {
                Keys_scanService();
                UI_cursor_twink();
            }
            //************************更新采样************************//
        #ifndef USE_ADC_FILTER
            ADC_cal(myADCResult,real_adc_value);
        #endif
        #ifdef USE_ADC_FILTER
            calculateAverage(myADCResult);//计算队列平均值
            ADC_cal(ap,real_adc_value);
        #endif
            V_I_CAL(real_adc_value);

            //调频计算
            Cal_Fs(&MySys);
//************************更新系统工作状态************************//
            Timer0_101_Task=0;
       }
        if(Timer0_2000_Task)
        {
            UI_State_Show(lcd_refresh_step);
            Timer0_2000_Task=0;
        }
    }
}


void Cal_Fs(SysState*p)
{
#ifdef double_mode
    if(p->Mode)//buck模式
    {
        if(p->D_real>=0.5)
        {
            //cal_Leq =Input(0);
            p->cal_Leq = (1.0f-alpha*alpha)*Ln/(1.0f+alpha*(1.0f-p->D_real)/p->D_real);
        }
        else if(p->D_real<0.5 && p->D_real>=0.0)
        {
            //cal_Leq = Input(0);
            p->cal_Leq = (1.0f-alpha*alpha)*Ln/(1.0f+alpha*p->D_real/(1.0f-p->D_real));
        }
        else
        {
            p->cal_Leq = (1.0f-alpha*alpha)*Ln;
        }

        if(p->cal_Leq*(2*p->I_ZVS+p->I2))
        {
            //if(D_real<0.5 && D_real>=0.0)
            //{
            Last_fs = (p->V1-p->V2)*p->D_real/(p->cal_Leq*(2*p->I_ZVS+p->I2));//注意死区时间是否上升沿加下降沿死区
            //}
            //else if(D_real>=0.5)
            //{
                //Last_fs = V1*D_real*D2_real/(cal_Leq*(2*I_zvs+I2));
            //}
            Last_fs = Last_fs>Fs_Max ? Fs_Max:Last_fs;
            Last_fs = Last_fs<Fs_Min ? Fs_Min:Last_fs;
            p->cal_fs=Last_fs;
        }
    }
    else//boost模式
    {
        if(p->D2_real>=0.5)
        {
            p->cal_Leq = (1.0f-alpha*alpha)*Ln/(1.0f+alpha*(1.0f-p->D2_real)/p->D2_real);
        }
        else if(p->D2_real<0.5 && p->D2_real>=0.0)
        {
            p->cal_Leq = (1.0f-alpha*alpha)*Ln/(1.0f+alpha*p->D2_real/(1.0f-p->D2_real));
        }
        else
        {
            p->cal_Leq = (1.0f-alpha*alpha)*Ln;
        }

        if(p->cal_Leq*(2*p->I_ZVS+p->I2))
        {
            Last_fs = (p->V2)*p->D2_real/(p->cal_Leq*(2*p->I_ZVS+p->I2));//注意死区时间是否上升沿加下降沿死区，这里I2与仿真里差一个负号
            Last_fs = Last_fs>Fs_Max ? Fs_Max:Last_fs;
            Last_fs = Last_fs<Fs_Min ? Fs_Min:Last_fs;
            p->cal_fs=Last_fs;
        }
    }
#endif
#ifndef double_mode
    p->cal_Leq = Ln;
    if(p->Mode)//buck模式
    {
        Last_fs = (p->V1-p->V2)*p->D_real/(p->cal_Leq*(2*I_zvs+2*p->I2));
    }
    else
    {
        Last_fs = (p->V2)*p->D2_real/(p->cal_Leq*(2*I_zvs+2*p->I2));
    }
    Last_fs = Last_fs>Fs_Max ? Fs_Max:Last_fs;
    Last_fs = Last_fs<Fs_Min ? Fs_Min:Last_fs;
    p->cal_fs=Last_fs;
#endif
}

void R_LOAD_test(SysState*p)//检测是否连接负载
{
    if(Boost_currentState == STATE_RUNNING)
    {
        MySys.Cal_P = MySys.V2*MySys.I2;//输出功率
        SetDeadParam(MySys.UI_SET, MySys.UO_SET,MySys.Cal_P);
        //更新死区设置
        Epwm_Deadtime_Update(MySys.t_dead,MySys.t_dead);
    }
}

void Parallel_operation(SysState*p)//并机检测
{
    if(MySys.Parallel_operation_Flag)//上一次检测有另一个模块在运行
    {
        if(Boost_currentState == STATE_WAIT_VIN || Boost_currentState == STATE_REFLOW)
        {

        }
    }
    else//上一次没检测到另一个模块
    {
        if(Boost_currentState == STATE_WAIT_VIN || Boost_currentState == STATE_REFLOW)//本机还未开始输出,通过检测输出电压判断有无另一模块在运行
        {
            if(p->V1>p->V_init && p->V1 < (MySys.UO_SET - p->D_Vo))//另一个模块在软启动阶段
            {
                Boost_currentState = STATE_SOFT_START;//直接进入软启动阶段
                p->V_init = p->V1;//更改软起动起始电压
                Vo_pid.sv = p->V1;
                Vo_pid.sv_droop = Vo_pid.sv;
                p->software_hold_T = (uint32_t)((MySys.UO_SET-p->V_init)/p->D_Vo);//更改软启动持续时间
            }
            else if(MySys.UO_SET-p->V1 <= p->D_Vo || p->V1 >= MySys.UO_SET)//另一个模块软起动差不多结束或已经结束
            {

                Vo_pid.sv = MySys.UO_SET;
                Vo_pid.feedforward = 1-(MySys.UI_SET/Vo_pid.sv);//更新前馈
                Boost_currentState = STATE_RUNNING;//直接进入输出阶段
            }
            MySys.cnt=0;
            MySys.ENABLE_PID=1;
            MySys.ENABLE_Droop = 1;
            MySys.Power_On_Times++;
            MySys.Parallel_operation_Flag = 1;//并机运行标志，本机是第二个输出的模块
            //开启下垂控制
        }
        else//本机开始输出了，已知负载R大小时，通过检测单模块输出电流是否在总电流1/2附近 判断有无另一模块在运行。否则通过检测串口信息
        {

        }

       // MySys.Parallel_operation_Flag = 1;
    }
}
