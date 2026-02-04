#include "task3.h"
//#include "task.h"
#include "mypwm.h"

void Boost_UpdatePWM();
void Boost_InitiateShutdown(SysState*p);

void Boost_ProcessStateMachine() {
    switch(Boost_currentState) {
        case STATE_WAIT_VIN:
            if(MySys.Vin_test)
            {
                Boost_currentState = STATE_REFLOW;
                #ifdef simple_mode
                OPEN_M1_POW_MOS;//先开模块1下管
                #endif
                #ifdef simple_mode2
                OPEN_M2_POW_MOS;//先开模块2上管
                #endif
                #ifdef double_mode
                OPEN_M1_POW_MOS;
                OPEN_M2_POW_MOS;//开boost续流管
                #endif
                MySys.LOCK = true;

            }
            break;

        case STATE_REFLOW:
            if(++MySys.cnt >= MySys.software_Start_T || MySys.V1>=0.8f*MySys.UI_SET) {
                MySys.cnt=0;
                MySys.ENABLE_PID=1;
                MySys.ENABLE_Droop = 1;
                MySys.Power_On_Times++;
                #ifdef simple_mode
                //EPwm2Regs.AQCSFRC.all=0x00;//取消PWM引脚强制输出
                Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
                #endif
                #ifdef simple_mode2
                //EPwm3Regs.AQCSFRC.all=0x00;//取消PWM引脚强制输出
                Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
                #endif
                #ifdef double_mode
                //EPWM_FORCE_OUT_OFF();//取消PWM引脚强制输出
                Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
                Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
                #endif
                Boost_currentState = STATE_SOFT_START;
                Vo_pid.sv = MySys.V_init;
                Vo_pid.sv_droop = Vo_pid.sv;
            }
            break;

        case STATE_SOFT_START:
            Vo_pid.sv += MySys.D_Vo;//固定斜率上升
            Vo_pid.sv_droop += MySys.D_Vo;
            Vo_pid.feedforward = 1-(MySys.UI_SET/Vo_pid.sv);//更新前馈
            if(++MySys.cnt >= MySys.software_hold_T) {
                Vo_pid.sv = MySys.UO_SET;//确保软启动结束设定值正确
                Boost_currentState = STATE_RUNNING;
            }
            break;

        case STATE_RUNNING:
            // 正常运行处理
            break;

        case STATE_SHUTDOWN:
            EPwm2Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
            EPwm7Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
            EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_RED, false);
            EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_FED, false);
            EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_RED, false);
            EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_FED, false);
            D_set=0.0;
            M1_MOS_OFF();
            M2_MOS_OFF();
            MySys.ALL_MOS_OFF_FLAG=1;
            Boost_currentState = STATE_WAIT_VIN;
            break;
    }

    if(MySys.Vin_test == 0 && Boost_currentState != STATE_SHUTDOWN) {

        Boost_InitiateShutdown(&MySys);
        Boost_currentState = STATE_SHUTDOWN;
    }
}

void Boost_InitiateShutdown(SysState*p) {
//    if(p->Power_On_Times)//上过电了
//    {
//        //2.结构体、变量初始化
//        T_Init(&MySys);
//        if(p->UI_SET>p->UO_SET){
//            PID_W_Init(&Vo_pid,&pidParams1,p->UO_SET);//PID参数初始化,设定输出电压
//        }
//        else{
//            PID_W_Init(&Vo_pid,&pidParams2,p->UO_SET);//PID参数初始化,设定输出电压
//        }
//    }
}
