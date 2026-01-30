#include "mypwm.h"
////#include "myadc.h"
////#include "pid.h"
//

uint32_t PWM_cont = 500;//500时为100K
uint16_t PWM_Delay_time_up = 30;//*10单位ns
uint16_t PWM_Delay_time_down = 30;
uint32_t PWM_INTERUPPT_count = 0;
//测试用：
char once_t = 1;
char Flag = 0;
uint32_t c1,c2=0;

//RAM加速
#pragma CODE_SECTION(Epwm_Deadtime_Update,".TI.ramfunc");
#pragma CODE_SECTION(Epwm_Fs_Update,".TI.ramfunc");

void MY_EPWM_init(SysState *p)
{
    PWM_cont = PWM_cont = 100000000 / (2 * p->Fs);//500时为100K
    PWM_Delay_time_up = p->t_dead/10;//*10单位ns-->初始200ns
    PWM_Delay_time_down = PWM_Delay_time_up;//上升沿和下降沿死区相同
    PWM_INTERUPPT_count = 0;

    EALLOW;
    Epwm_PinMux_init();
    Epwm_SYNC_init();
//    Epwm_ASYSCTL_init();
    EPWM_init();
    EPWM_INTERRUPT_init();
    EDIS;
}

//*****************************************************************************
//
// PINMUX Configurations
//
//*****************************************************************************
void Epwm_PinMux_init()
{
    // EPWM2 -> myEPWM2 Pinmux
    //
    GPIO_setPinConfig(myEPWM2_EPWMA_PIN_CONFIG);
    GPIO_setPadConfig(myEPWM2_EPWMA_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(myEPWM2_EPWMA_GPIO, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(myEPWM2_EPWMB_PIN_CONFIG);
    GPIO_setPadConfig(myEPWM2_EPWMB_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(myEPWM2_EPWMB_GPIO, GPIO_QUAL_SYNC);


    // EPWM7 -> myEPWM7 Pinmux
    //
    GPIO_setPinConfig(myEPWM7_EPWMA_PIN_CONFIG);
    GPIO_setPadConfig(myEPWM7_EPWMA_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(myEPWM7_EPWMA_GPIO, GPIO_QUAL_SYNC);

    GPIO_setPinConfig(myEPWM7_EPWMB_PIN_CONFIG);
    GPIO_setPadConfig(myEPWM7_EPWMB_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(myEPWM7_EPWMB_GPIO, GPIO_QUAL_SYNC);
}


void EPWM_init(){
    EPWM_setClockPrescaler(myEPWM2_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
    EPWM_setTimeBasePeriod(myEPWM2_BASE, PWM_cont);
    EPWM_setTimeBaseCounter(myEPWM2_BASE, 0);
    EPWM_setTimeBaseCounterMode(myEPWM2_BASE, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_disablePhaseShiftLoad(myEPWM2_BASE);
    EPWM_setPhaseShift(myEPWM2_BASE, 0);

    EPWM_disableCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A);
    EPWM_disableCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B);
    EPWM_disableCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A);
    EPWM_disableCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B);

    //CMPA越大，2A占空比越低，死区模式下buck上管占空比越高
    EPWM_setCounterCompareValue(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B, 0);//初始为0，确保2B低电平
    //EPWM_setCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
    EPWM_setCounterCompareValue(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A, PWM_cont);//确保2A低电平
    //EPWM_setCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);

    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);

    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);


    EPWM_enableInterrupt(myEPWM2_BASE);
    EPWM_setInterruptSource(myEPWM2_BASE, EPWM_INT_TBCTR_ZERO);//EPWM_INT_TBCTR_PERIOD/EPWM_INT_TBCTR_ZERO，这个中断触发位置要和变频函数的计数值强制变化对应
    EPWM_setInterruptEventCount(myEPWM2_BASE, 15);//4次进一次中断

    //epwm触发ADC采样,注意相位
    //这个SOC用于采集电感电流和输入电压
    EPWM_enableADCTrigger(myEPWM2_BASE, EPWM_SOC_A);
    EPWM_setADCTriggerSource(myEPWM2_BASE, EPWM_SOC_A, EPWM_SOC_TBCTR_PERIOD);//EPWM_SOC_TBCTR_ZERO/EPWM_SOC_TBCTR_PERIOD 这里将epwm中断和adc触发信号设置相隔半周期
    EPWM_setADCTriggerEventPrescale(myEPWM2_BASE, EPWM_SOC_A, 6);//4次事件采样一次

//    //这个SOC_B配合epwm7的SOC_B用于采集输出电流和输出电压

    EPWM_setClockPrescaler(myEPWM7_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
    EPWM_setTimeBasePeriod(myEPWM7_BASE, PWM_cont);
    EPWM_setTimeBaseCounter(myEPWM7_BASE, 0);
    EPWM_setTimeBaseCounterMode(myEPWM7_BASE, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_disablePhaseShiftLoad(myEPWM7_BASE);
    EPWM_setPhaseShift(myEPWM7_BASE, 0);

    EPWM_setCounterCompareValue(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B, PWM_cont);
    //EPWM_setCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
    EPWM_setCounterCompareValue(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A, 0);
    //EPWM_setCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);

    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);

    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);

//    Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
//    Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
}

//*****************************************************************************
//
// SYNC Scheme Configurations
//
//*****************************************************************************
void Epwm_SYNC_init(){
    //
    // SOCA
    //
    SysCtl_enableExtADCSOCSource(SYSCTL_ADCSOC_SRC_PWM2SOCA);
    SysCtl_enableExtADCSOCSource(0);

}

//功率管占空比设置函数,用于死区互补模式
void buck_EPWM_DSET(float32_t D)
{
    EPwm2Regs.CMPA.bit.CMPA=D*PWM_cont;//CMP2A越大-->2A占空比越小-->buck续流占空比越大
    //设置了死区后，B由A互补得到
    EPwm7Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;
}
//功率管占空比设置函数用于死区互补模式
void boost_EPWM_DSET(float32_t D)
{
    EPwm2Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;//CMP2A越大-->2A占空比越小-->buck续流占空比越大
    //设置了死区后，B由A互补得到
    EPwm7Regs.CMPA.bit.CMPA=D*PWM_cont;
}

void EPWM_DSET_common(float32_t D){
    EPwm2Regs.CMPA.bit.CMPA=D*PWM_cont;
    EPwm2Regs.CMPB.bit.CMPB=(1-D)*PWM_cont;
    EPwm7Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;
    EPwm7Regs.CMPB.bit.CMPB=D*PWM_cont;
}
//占空比设置函数

void EPWM_INTERRUPT_init(){
    // Interrupt Setings for INT_myEPWM2
    Interrupt_register(INT_myEPWM2, &INT_myEPWM2_ISR);
    Interrupt_enable(INT_myEPWM2);
}

//死区时间=Delay_time*10（ns）
void Dead_Band_OPEN(uint32_t base,uint32_t Delay_time_up,uint32_t Delay_time_down)
{
    //开启死区模式
     //EPWM_setDeadBandDelayPolarity(base, EPWM_DB_RED, EPWM_DB_POLARITY_ACTIVE_LOW);//无极性反转
     EPWM_setDeadBandDelayMode(base, EPWM_DB_RED, true);
     EPWM_setRisingEdgeDelayCount(base, Delay_time_up);
     EPWM_setDeadBandDelayPolarity(base, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);//无极性反转
     EPWM_setDeadBandDelayMode(base, EPWM_DB_FED, true);
     EPWM_setFallingEdgeDelayCount(base, Delay_time_down);
//     // 设置输出A来自B通道信号（即 IN_MODE = 3）
//     EPWM_setDeadBandOutputSwapMode(base, EPWM_DB_OUTPUT_A, false);
//     EPWM_setDeadBandOutputSwapMode(base, EPWM_DB_OUTPUT_B, false);
     //EPwm3Regs.DBCTL.bit.IN_MODE = 3;//极性翻转,epwmB控制电平，epwmA失效
     //EPwm3Regs.DBCTL.bit.IN_MODE = 0;//极性翻转,epwmA控制电平，epwmB失效

}

//EPWM强制输出,参数一:EPwm2Regs/EPwm2Regs,参数二:1(高电平)/0(低电平)
void EPWM_FORCE_OUT(volatile struct EPWM_REGS *EPwmR,char FORCE_STATE)
{
    if(FORCE_STATE==0)//强制低电平
    {
        //EPwmRegs->AQSFRC.all=0x2D;//该寄存器配置只能强制一次
        EPwmR->AQCSFRC.all=0x03;//该寄存器配置连续强制动作 配置低四位0101是都输出低电平
    }
    if(FORCE_STATE==1)//强制高电平
    {
        EPwmR->AQCSFRC.all=0x0A;//该寄存器配置连续强制动作 配置低四位1010是都输出高电平
    }
}
////EPWM强制输出,只开下管
//void ONLY_OPEN_Q2_4()
//{
//    EPwm2Regs.AQCSFRC.all=0x09;//该寄存器配置连续强制动作 配置低四位1001是A低电平B高电平
//    EPwm7Regs.AQCSFRC.all=0x09;
//}
//取消强制输出
void EPWM_FORCE_OUT_OFF()
{
    EPwm2Regs.AQCSFRC.all=0x00;
    EPwm7Regs.AQCSFRC.all=0x00;
}

void M1_MOS_OFF()//关闭模块一两个管子，注意要在非死区互补模式下进行
{
    //关闭模块一两个管子，注意要在非死区互补模式下进行
    CLOSE_M1_POW_MOS;
    CLOSE_M1_FWD_MOS;
    //EPWM_FORCE_OUT(&EPwm2Regs,0);
}

void M2_MOS_OFF()//关闭模块一两个管子，仅对未进过死区模式的模块有效
{
    //关闭模块一两个管子，注意要在非死区互补模式下进行
    CLOSE_M2_POW_MOS;
    CLOSE_M2_FWD_MOS;
}

//开关管全关且退出死区模式
void MOS_ALLOFF()
{
    D_set = 0.0f;
//    EPwm2Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
//    EPwm7Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
    M1_MOS_OFF();//关闭模块一两个管子
    M2_MOS_OFF();//关闭模块二两个管子
}

void Epwm_Deadtime_Update(uint16_t PWM_Delay_time_up_new,uint16_t PWM_Delay_time_down_new)//死区时间调整单位ns
{
    PWM_Delay_time_up = PWM_Delay_time_up_new/10;
    PWM_Delay_time_down = PWM_Delay_time_down_new/10;
    //EPWM_setDeadBandDelayPolarity(myEPWM2_BASE, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
    //EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_RED, true);
    EPWM_setRisingEdgeDelayCount(myEPWM2_BASE, PWM_Delay_time_up);
    //EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_FED, true);
    EPWM_setFallingEdgeDelayCount(myEPWM2_BASE, PWM_Delay_time_down);

    //EPWM_setDeadBandDelayPolarity(myEPWM7_BASE, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
    //EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_RED, true);
    EPWM_setRisingEdgeDelayCount(myEPWM7_BASE, PWM_Delay_time_up);
    //EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_FED, true);
    EPWM_setFallingEdgeDelayCount(myEPWM7_BASE, PWM_Delay_time_down);
}

void Epwm_Fs_Update(float32_t Fs)//Epwm调频，输入时检测负载设置频率
{
    PWM_cont =(uint32_t)((100000000u/Fs)/2);//根据频率更新周期计数值,1e8是浮点型，无FPU时不能直接隐式转换
    // Step 1: 关闭 TBCLK 同步链路
    //SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

    //保证占空比不变
    if(MySys.Mode)//buck模式
    {
#ifdef simple_mode
        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
        EPwm7Regs.CMPB.bit.CMPB=PWM_cont;//epwm7CMPB必须始终=周期值
#endif
#ifdef simple_mode2
        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
        EPwm2Regs.CMPA.bit.CMPA=PWM_cont;//epwm2CMPA必须始终=周期值
#endif
#ifdef double_mode
        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
#endif
    }
    else//boost模式
    {
#ifdef simple_mode
        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
        EPwm7Regs.CMPB.bit.CMPB=PWM_cont;//epwm7CMPB必须始终=周期值
#endif
#ifdef simple_mode2
        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
        EPwm2Regs.CMPA.bit.CMPA=PWM_cont;//epwm2CMPA必须始终=周期值
#endif
#ifdef double_mode
        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
#endif
    }

    // Step 2: 配置所有 ePWM 模块
    // ---- 配置 EPWM1（主模块）----
    //EPwm2Regs.TBCTL.bit.PHSEN    = 0;   // 主模块不加载相位
    //EPwm2Regs.TBCTL.bit.SWFSYNC = TB_CTR_ZERO;
    EPwm2Regs.TBPRD              = PWM_cont;
//    if(EPwm2Regs.TBCTR + 230 < PWM_cont)
//    {
//        EPwm2Regs.TBCTR              += 230;   // 强制从0计数开始,这个值取决于中断触发相位
//    }
    // ---- 配置 EPWM2（从模块）----
    //EPwm7Regs.TBCTL.bit.PHSEN    = 1;   // 从模块加载相位
    //EPwm7Regs.TBCTL.bit.SWFSYNC = TB_SYNC_IN;
    //EPwm7Regs.TBPHS.bit.TBPHS    = EPwm2Regs.TBPRD / 2;  // 半周期相移
    EPwm7Regs.TBPRD              = PWM_cont;
//    if(EPwm7Regs.TBCTR + 230 < PWM_cont)
//    {
//        EPwm7Regs.TBCTR              += 230;   // 清零，等待同步时刻加载相位
//    }


    // Step 3: 开启同步链路
    //SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);

}

void test()
{
    //开互补模式
    Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
    Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
}
void test_bianpin()
{
        if(once_t)
        {
            once_t =0;
            test();
        }
        if(MySys.Fs<2.5e5)
        {
            D_set = 0.5;
            MySys.Fs+=1000;
            EALLOW;
            Epwm_Fs_Update(MySys.Fs);
            EDIS;
        }
}
__interrupt void INT_myEPWM2_ISR(void)
{
    PWM_INTERUPPT_count++;
    if(PWM_INTERUPPT_count>=8000000)
    {
        PWM_INTERUPPT_count=0;
    }
    if(PWM_INTERUPPT_count%1000 == 0)//原本是2
    {
    #ifdef BianPin
        if(fabsf(MySys.Fs-MySys.cal_fs)>2000)//变化太小就不调频了
        {
            MySys.Fs=MySys.cal_fs;
            Epwm_Fs_Update(MySys.Fs);
        }
    #endif
    }
    //test_bianpin();//开启这个需要关闭输入电压检测和主函数task指针任务

    EPWM_clearEventTriggerInterruptFlag(myEPWM2_BASE);
    Interrupt_clearACKGroup(INT_myEPWM2_INTERRUPT_ACK_GROUP);
}
