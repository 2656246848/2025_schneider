#include "mypwm.h"
//////#include "myadc.h"
//////#include "pid.h"
//
//
//uint32_t PWM_cont = 500;//500时为100K
//uint16_t PWM_Delay_time_up = 30;//*10单位ns
//uint16_t PWM_Delay_time_down = 30;
//uint32_t PWM_INTERUPPT_count = 0;

////RAM加速
//#pragma CODE_SECTION(Epwm_Deadtime_Update,".TI.ramfunc");
//#pragma CODE_SECTION(Epwm_Fs_Update,".TI.ramfunc");
//

void HAL_PWM_ConfigGlobalLoad(uint32_t base)
{
    // 1. 使能全局负载模式
    EPWM_enableGlobalLoad(base);

    // 2. 配置触发源：当计数器等于零 (Zero) 时，同步加载所有关联寄存器
    EPWM_setGlobalLoadTrigger(base, EPWM_GL_LOAD_PULSE_CNTR_ZERO);

    // 3. 将 TBPRD 和 CMPA 关联到全局负载总线
    // 这样，只有执行了全局触发，这两个寄存器的影子值才会同时翻转到物理寄存器
    EPWM_enableGlobalLoadRegisters(base, EPWM_GL_REGISTER_TBPRD_TBPRDHR |
                                         EPWM_GL_REGISTER_CMPA_CMPAHR);
}

//// 在 UpdateVF 中增加移相更新
void HAL_PWM_UpdateVF(PowerConverter* p, float32_t Fs, float32_t duty_pu)
{
    // 频率限制，防止除零或超频
    if(Fs < 1000.0f) Fs = 1000.0f;
    if(Fs > 500000.0f) Fs = 500000.0f;

    uint16_t new_prd = (uint16_t)(50000000.0f / Fs);

    // 获取死区 Ticks (假设已在结构体中存储，或者用固定宏)
    // 假设死区大约需要 20-30 ticks 的安全空间
    const uint16_t DB_MARGIN = 20;

    // 倒序更新：Slave -> Master
    for(int16_t i = p->total_legs - 1; i >= 0; i--)
    {
        uint32_t base = p->pwm_legs[i].base;
        uint16_t new_cmp = (uint16_t)((float32_t)new_prd * (1.0f - duty_pu));

        // --- 死区冲突保护 ---
        // 确保 CMPA 不会太靠近 0 或 PRD，防止死区吞没波形或自举电容失压
        if (new_cmp < DB_MARGIN) new_cmp = DB_MARGIN;
        if (new_cmp > (new_prd - DB_MARGIN)) new_cmp = new_prd - DB_MARGIN;

        UPDATE_DUTY(base, new_cmp);
        EPWM_setTimeBasePeriod(base, new_prd);

        // --- 同步冲突保护 ---
        if(p->pwm_legs[i].phase_shift_deg > 1.0f) // Slave
        {
            uint16_t phs = (uint16_t)((p->pwm_legs[i].phase_shift_deg / 360.0f) * 2.0f * new_prd);

            // 钳位：即使开启了 Sync Load PRD，稍微留点余量也是好的工程习惯
            if(phs >= new_prd - 2) phs = new_prd - 2;

            EPWM_setPhaseShift(base, phs);
        }
        else // Master
        {
            EPWM_setPhaseShift(base, 0);
        }
    }
}

/**
 * @brief 工业级 ePWM 桥臂初始化 (增减计数优化版)
 * @param leg 配置对象指针
 * @param period_ticks 周期计数值 (注意：增减计数下，此值应为频率对应 Ticks 的 1/2)
 * 关闭PWM中断，触发ADC用SOC就行，变频也可以利用影子寄存器
 * @brief F280025C 专用 ePWM 桥臂初始化 (移相同步 + Global Load 修正版)
 * @param leg 硬件配置对象
 * @param period_ticks 周期值 (增减计数下为 1/2 周期)
 */
void HAL_PWM_InitLeg(const PWM_Leg* leg, uint16_t period_ticks)
{
    uint32_t base = leg->base;

    // 1. 动态 GPIO 配置 (保持不变)
    GPIO_setPinConfig(leg->pin_a_config);
    GPIO_setPadConfig(leg->pin_a_number, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(leg->pin_a_number, GPIO_QUAL_SYNC);
    GPIO_setPinConfig(leg->pin_b_config);
    GPIO_setPadConfig(leg->pin_b_number, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(leg->pin_b_number, GPIO_QUAL_SYNC);

    // 2. 时基子模块 (TB) 基础配置 (保持不变)
    EPWM_setTimeBaseCounterMode(base, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setTimeBasePeriod(base, period_ticks);
    EPWM_setTimeBaseCounter(base, 0);
    EPWM_setClockPrescaler(base, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
    EPWM_setEmulationMode(base, EPWM_EMULATION_STOP_AFTER_FULL_CYCLE);

    // -------------------------------------------------------------------------
    // 3. 【关键修改】影子模式配置 (Shadow Mode)
    // -------------------------------------------------------------------------
    // A. 周期寄存器 (TBPRD)
    EPWM_setPeriodLoadMode(base, EPWM_PERIOD_SHADOW_LOAD);
    // 关键：指定 TBPRD 也在 CTR=0 时加载。这样它就和 CMPA 同步了！
    EPWM_selectPeriodLoadEvent(base, EPWM_SHADOW_LOAD_MODE_COUNTER_ZERO);

    // B. 比较寄存器 (CMPA)
    EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO);

    // 4. 移相与同步链配置 (保持不变，F280025C 逻辑)
    uint16_t phase_ticks = (uint16_t)((leg->phase_shift_deg / 360.0f) * 2.0f * period_ticks);
    EPWM_setPhaseShift(base, phase_ticks);
    EPWM_setCountModeAfterSync(base, leg->phase_direction);

    if (leg->phase_shift_deg == 0.0f) {
        // 【Master 逻辑】
        // Master 不需要加载相位，且负责对外广播 ZERO 脉冲
        EPWM_disablePhaseShiftLoad(base);
        EPWM_enableSyncOutPulseSource(base, EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);
    } else {
        EPWM_enablePhaseShiftLoad(base);
        EPWM_setSyncInPulseSource(base, leg->sync_src);
        EPWM_enableSyncOutPulseSource(base, EPWM_SYNC_OUT_PULSE_ON_SOFTWARE);
        // 关键：允许 Sync 信号触发周期的影子加载
        // 这样当 Master 发来 Sync 时，Slave 立刻更新 PRD 为大值，防止 PHS 越界
        EPWM_selectPeriodLoadEvent(base, EPWM_SHADOW_LOAD_MODE_COUNTER_SYNC);
    }

    // 5. 死区子模块 (DB) 配置 (保持不变)
    EPWM_setDeadBandDelayPolarity(base, EPWM_DB_RED, EPWM_DB_POLARITY_ACTIVE_HIGH);
    EPWM_setDeadBandDelayPolarity(base, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
    EPWM_setDeadBandDelayMode(base, EPWM_DB_RED, true);
    EPWM_setDeadBandDelayMode(base, EPWM_DB_FED, true);

    // 如果不使用 GL，死区时间无法同步变频更新。
    // 但通常死区时间很短且固定，不随频率变化影响不大，这里直接写 Active 即可
    uint16_t db_red_ticks = (uint16_t)(leg->deadband_red_ns * (DEVICE_SYSCLK_FREQ / 1000000000.0f));
    uint16_t db_fed_ticks = (uint16_t)(leg->deadband_fed_ns * (DEVICE_SYSCLK_FREQ / 1000000000.0f));
    EPWM_setRisingEdgeDelayCount(base, db_red_ticks);
    EPWM_setFallingEdgeDelayCount(base, db_fed_ticks);

    // 6. 动作限定 (AQ) (保持不变)
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
    EPWM_setActionQualifierAction(base, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);

    // 7. ADC 触发 (SOC) (保持不变)
    if (leg->adc_trigger_en) {
        EPWM_setADCTriggerSource(base, EPWM_SOC_A, EPWM_SOC_TBCTR_ZERO);//事件对应计数器位置
        EPWM_setADCTriggerEventPrescale(base, EPWM_SOC_A, 1);//每一次事件就发出一个SOC信号
        EPWM_enableADCTrigger(base, EPWM_SOC_A);
    }

    // -------------------------------------------------------------------------
    // 8. 彻底弃用 Global Load (回归简单)
    // -------------------------------------------------------------------------
    // 既然 GL 会导致死锁，直接禁用。
    // 我们依靠第 3 步的配置，让 PRD 和 CMPA 都在 CTR=0 时自动加载，实现“伪 GL”效果。
    EPWM_disableGlobalLoad(base);

    // 9. 初始值写入 (保持不变)
    // 写入初始周期，确保计数器能跑
    EPWM_setTimeBasePeriod(base, period_ticks);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_A, 0);

    // 10. 核心防御 (保持不变)
    EPWM_forceTripZoneEvent(base, EPWM_TZ_FORCE_EVENT_OST);
}


/**
 * @brief 更新指定桥臂的占空比
 * 只更新上管占空比COMA，下管一般在死区模式，互补
 * @param duty_pu 占空比标幺值 (0.0 到 1.0)
 * @param period_ticks 当前系统的周期计数值 (SYS_PWM_PRD_TICKS)
 */
// 在 BUCK_BOOST_Fuction.c 或 main.c 的中断中执行
void Converter_UpdateControl(PowerConverter* p,float32_t duty)
{
    // 2. 将标幺值转换为硬件 Ticks
    // 注意：SYS_PWM_PRD_TICKS 是你在 System_Config.h 中定义的常数
    uint16_t cmp_val = (uint16_t)((1.0f - duty) * (float32_t)SYS_PWM_PRD_TICKS);

    // 3. 极致性能更新：遍历所有桥臂
    for(uint16_t i = 0; i < p->total_legs; i++)
    {
        // 使用你的宏直接改写寄存器
        UPDATE_DUTY(p->pwm_legs[i].base, cmp_val);
    }
}



//void MY_EPWM_init(SysState *p)
//{
//    PWM_cont = PWM_cont = DEVICE_SYSCLK_FREQ  / (2 * p->Fs);//500时为100K
//    PWM_Delay_time_up = p->t_dead/10;//*10单位ns-->初始200ns
//    PWM_Delay_time_down = PWM_Delay_time_up;//上升沿和下降沿死区相同
//    PWM_INTERUPPT_count = 0;
//
//    EALLOW;
//    Epwm_PinMux_init();
//    Epwm_SYNC_init();
////    Epwm_ASYSCTL_init();
//    EPWM_init();
//    EPWM_INTERRUPT_init();
//    EDIS;
//}
//
////*****************************************************************************
////
//// PINMUX Configurations
////
////*****************************************************************************
//void Epwm_PinMux_init()
//{
//    // EPWM2 -> myEPWM2 Pinmux
//    //
//    GPIO_setPinConfig(myEPWM2_EPWMA_PIN_CONFIG);
//    GPIO_setPadConfig(myEPWM2_EPWMA_GPIO, GPIO_PIN_TYPE_STD);
//    GPIO_setQualificationMode(myEPWM2_EPWMA_GPIO, GPIO_QUAL_SYNC);
//
//    GPIO_setPinConfig(myEPWM2_EPWMB_PIN_CONFIG);
//    GPIO_setPadConfig(myEPWM2_EPWMB_GPIO, GPIO_PIN_TYPE_STD);
//    GPIO_setQualificationMode(myEPWM2_EPWMB_GPIO, GPIO_QUAL_SYNC);
//
//
//    // EPWM7 -> myEPWM7 Pinmux
//    //
//    GPIO_setPinConfig(myEPWM7_EPWMA_PIN_CONFIG);
//    GPIO_setPadConfig(myEPWM7_EPWMA_GPIO, GPIO_PIN_TYPE_STD);
//    GPIO_setQualificationMode(myEPWM7_EPWMA_GPIO, GPIO_QUAL_SYNC);
//
//    GPIO_setPinConfig(myEPWM7_EPWMB_PIN_CONFIG);
//    GPIO_setPadConfig(myEPWM7_EPWMB_GPIO, GPIO_PIN_TYPE_STD);
//    GPIO_setQualificationMode(myEPWM7_EPWMB_GPIO, GPIO_QUAL_SYNC);
//}
//
//
//void EPWM_init(){
//    EPWM_setClockPrescaler(myEPWM2_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
//    EPWM_setTimeBasePeriod(myEPWM2_BASE, PWM_cont);
//    EPWM_setTimeBaseCounter(myEPWM2_BASE, 0);
//    EPWM_setTimeBaseCounterMode(myEPWM2_BASE, EPWM_COUNTER_MODE_UP_DOWN);
//    EPWM_disablePhaseShiftLoad(myEPWM2_BASE);
//    EPWM_setPhaseShift(myEPWM2_BASE, 0);
//
//    EPWM_disableCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A);
//    EPWM_disableCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B);
//    EPWM_disableCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A);
//    EPWM_disableCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B);
//
//    //CMPA越大，2A占空比越低，死区模式下buck上管占空比越高
//    EPWM_setCounterCompareValue(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B, 0);//初始为0，确保2B低电平
//    //EPWM_setCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
//    EPWM_setCounterCompareValue(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A, PWM_cont);//确保2A低电平
//    //EPWM_setCounterCompareShadowLoadMode(myEPWM2_BASE, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
//
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
//
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
//    EPWM_setActionQualifierAction(myEPWM2_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
//
//
//    EPWM_enableInterrupt(myEPWM2_BASE);
//    EPWM_setInterruptSource(myEPWM2_BASE, EPWM_INT_TBCTR_ZERO);//EPWM_INT_TBCTR_PERIOD/EPWM_INT_TBCTR_ZERO，这个中断触发位置要和变频函数的计数值强制变化对应
//    EPWM_setInterruptEventCount(myEPWM2_BASE, 15);//4次进一次中断
//
//    //epwm触发ADC采样,注意相位
//    //这个SOC用于采集电感电流和输入电压
//    EPWM_enableADCTrigger(myEPWM2_BASE, EPWM_SOC_A);
//    EPWM_setADCTriggerSource(myEPWM2_BASE, EPWM_SOC_A, EPWM_SOC_TBCTR_PERIOD);//EPWM_SOC_TBCTR_ZERO/EPWM_SOC_TBCTR_PERIOD 这里将epwm中断和adc触发信号设置相隔半周期
//    EPWM_setADCTriggerEventPrescale(myEPWM2_BASE, EPWM_SOC_A, 6);//4次事件采样一次
//
////    //这个SOC_B配合epwm7的SOC_B用于采集输出电流和输出电压
//
//    EPWM_setClockPrescaler(myEPWM7_BASE, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);
//    EPWM_setTimeBasePeriod(myEPWM7_BASE, PWM_cont);
//    EPWM_setTimeBaseCounter(myEPWM7_BASE, 0);
//    EPWM_setTimeBaseCounterMode(myEPWM7_BASE, EPWM_COUNTER_MODE_UP_DOWN);
//    EPWM_disablePhaseShiftLoad(myEPWM7_BASE);
//    EPWM_setPhaseShift(myEPWM7_BASE, 0);
//
//    EPWM_setCounterCompareValue(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B, PWM_cont);
//    //EPWM_setCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
//    EPWM_setCounterCompareValue(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A, 0);
//    //EPWM_setCounterCompareShadowLoadMode(myEPWM7_BASE, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO_PERIOD);
//
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_B, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
//
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_ZERO);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_PERIOD);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_NO_CHANGE, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_LOW, EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA);
//    EPWM_setActionQualifierAction(myEPWM7_BASE, EPWM_AQ_OUTPUT_A, EPWM_AQ_OUTPUT_HIGH, EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA);
//
////    Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
////    Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
//}
//
////*****************************************************************************
////
//// SYNC Scheme Configurations
////
////*****************************************************************************
//void Epwm_SYNC_init(){
//    //
//    // SOCA
//    //
//    SysCtl_enableExtADCSOCSource(SYSCTL_ADCSOC_SRC_PWM2SOCA);
//    SysCtl_enableExtADCSOCSource(0);
//
//}
//
////功率管占空比设置函数,用于死区互补模式
//void buck_EPWM_DSET(float32_t D)
//{
//    EPwm2Regs.CMPA.bit.CMPA=D*PWM_cont;//CMP2A越大-->2A占空比越小-->buck续流占空比越大
//    //设置了死区后，B由A互补得到
//    EPwm7Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;
//}
////功率管占空比设置函数用于死区互补模式
//void boost_EPWM_DSET(float32_t D)
//{
//    EPwm2Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;//CMP2A越大-->2A占空比越小-->buck续流占空比越大
//    //设置了死区后，B由A互补得到
//    EPwm7Regs.CMPA.bit.CMPA=D*PWM_cont;
//}
//
//void EPWM_DSET_common(float32_t D){
//    EPwm2Regs.CMPA.bit.CMPA=D*PWM_cont;
//    EPwm2Regs.CMPB.bit.CMPB=(1-D)*PWM_cont;
//    EPwm7Regs.CMPA.bit.CMPA=(1-D)*PWM_cont;
//    EPwm7Regs.CMPB.bit.CMPB=D*PWM_cont;
//}
////占空比设置函数
//
//void EPWM_INTERRUPT_init(){
//    // Interrupt Setings for INT_myEPWM2
//    Interrupt_register(INT_myEPWM2, &INT_myEPWM2_ISR);
//    Interrupt_enable(INT_myEPWM2);
//}
//
////死区时间=Delay_time*10（ns）
//void Dead_Band_OPEN(uint32_t base,uint32_t Delay_time_up,uint32_t Delay_time_down)
//{
//    //开启死区模式
//     //EPWM_setDeadBandDelayPolarity(base, EPWM_DB_RED, EPWM_DB_POLARITY_ACTIVE_LOW);//无极性反转
//     EPWM_setDeadBandDelayMode(base, EPWM_DB_RED, true);
//     EPWM_setRisingEdgeDelayCount(base, Delay_time_up);
//     EPWM_setDeadBandDelayPolarity(base, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);//无极性反转
//     EPWM_setDeadBandDelayMode(base, EPWM_DB_FED, true);
//     EPWM_setFallingEdgeDelayCount(base, Delay_time_down);
////     // 设置输出A来自B通道信号（即 IN_MODE = 3）
////     EPWM_setDeadBandOutputSwapMode(base, EPWM_DB_OUTPUT_A, false);
////     EPWM_setDeadBandOutputSwapMode(base, EPWM_DB_OUTPUT_B, false);
//     //EPwm3Regs.DBCTL.bit.IN_MODE = 3;//极性翻转,epwmB控制电平，epwmA失效
//     //EPwm3Regs.DBCTL.bit.IN_MODE = 0;//极性翻转,epwmA控制电平，epwmB失效
//
//}
//
////EPWM强制输出,参数一:EPwm2Regs/EPwm2Regs,参数二:1(高电平)/0(低电平)
//void EPWM_FORCE_OUT(volatile struct EPWM_REGS *EPwmR,char FORCE_STATE)
//{
//    if(FORCE_STATE==0)//强制低电平
//    {
//        //EPwmRegs->AQSFRC.all=0x2D;//该寄存器配置只能强制一次
//        EPwmR->AQCSFRC.all=0x03;//该寄存器配置连续强制动作 配置低四位0101是都输出低电平
//    }
//    if(FORCE_STATE==1)//强制高电平
//    {
//        EPwmR->AQCSFRC.all=0x0A;//该寄存器配置连续强制动作 配置低四位1010是都输出高电平
//    }
//}
//////EPWM强制输出,只开下管
////void ONLY_OPEN_Q2_4()
////{
////    EPwm2Regs.AQCSFRC.all=0x09;//该寄存器配置连续强制动作 配置低四位1001是A低电平B高电平
////    EPwm7Regs.AQCSFRC.all=0x09;
////}
////取消强制输出
//void EPWM_FORCE_OUT_OFF()
//{
//    EPwm2Regs.AQCSFRC.all=0x00;
//    EPwm7Regs.AQCSFRC.all=0x00;
//}
//
//void M1_MOS_OFF()//关闭模块一两个管子，注意要在非死区互补模式下进行
//{
//    //关闭模块一两个管子，注意要在非死区互补模式下进行
//    CLOSE_M1_POW_MOS;
//    CLOSE_M1_FWD_MOS;
//    //EPWM_FORCE_OUT(&EPwm2Regs,0);
//}
//
//void M2_MOS_OFF()//关闭模块一两个管子，仅对未进过死区模式的模块有效
//{
//    //关闭模块一两个管子，注意要在非死区互补模式下进行
//    CLOSE_M2_POW_MOS;
//    CLOSE_M2_FWD_MOS;
//}
//
////开关管全关且退出死区模式
//void MOS_ALLOFF()
//{
//    D_set = 0.0f;
////    EPwm2Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
////    EPwm7Regs.DBCTL.bit.OUT_MODE =0;//退出死区模式
//    M1_MOS_OFF();//关闭模块一两个管子
//    M2_MOS_OFF();//关闭模块二两个管子
//}
//
//void Epwm_Deadtime_Update(uint16_t PWM_Delay_time_up_new,uint16_t PWM_Delay_time_down_new)//死区时间调整单位ns
//{
//    PWM_Delay_time_up = PWM_Delay_time_up_new/10;
//    PWM_Delay_time_down = PWM_Delay_time_down_new/10;
//    //EPWM_setDeadBandDelayPolarity(myEPWM2_BASE, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
//    //EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_RED, true);
//    EPWM_setRisingEdgeDelayCount(myEPWM2_BASE, PWM_Delay_time_up);
//    //EPWM_setDeadBandDelayMode(myEPWM2_BASE, EPWM_DB_FED, true);
//    EPWM_setFallingEdgeDelayCount(myEPWM2_BASE, PWM_Delay_time_down);
//
//    //EPWM_setDeadBandDelayPolarity(myEPWM7_BASE, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
//    //EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_RED, true);
//    EPWM_setRisingEdgeDelayCount(myEPWM7_BASE, PWM_Delay_time_up);
//    //EPWM_setDeadBandDelayMode(myEPWM7_BASE, EPWM_DB_FED, true);
//    EPWM_setFallingEdgeDelayCount(myEPWM7_BASE, PWM_Delay_time_down);
//}
//
//void Epwm_Fs_Update(float32_t Fs)//Epwm调频，输入时检测负载设置频率
//{
//    PWM_cont =(uint32_t)((100000000u/Fs)/2);//根据频率更新周期计数值,1e8是浮点型，无FPU时不能直接隐式转换
//    // Step 1: 关闭 TBCLK 同步链路
//    //SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
//
//    //保证占空比不变
//    if(MySys.Mode)//buck模式
//    {
//#ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//        EPwm7Regs.CMPB.bit.CMPB=PWM_cont;//epwm7CMPB必须始终=周期值
//#endif
//#ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//        EPwm2Regs.CMPA.bit.CMPA=PWM_cont;//epwm2CMPA必须始终=周期值
//#endif
//#ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//#endif
//    }
//    else//boost模式
//    {
//#ifdef simple_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//        EPwm7Regs.CMPB.bit.CMPB=PWM_cont;//epwm7CMPB必须始终=周期值
//#endif
//#ifdef simple_mode2
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//        EPwm2Regs.CMPA.bit.CMPA=PWM_cont;//epwm2CMPA必须始终=周期值
//#endif
//#ifdef double_mode
//        EPwm2Regs.CMPA.bit.CMPA=(1-D_set)*PWM_cont;
//        EPwm7Regs.CMPA.bit.CMPA=D_set*PWM_cont;
//#endif
//    }
//
//    // Step 2: 配置所有 ePWM 模块
//    // ---- 配置 EPWM1（主模块）----
//    //EPwm2Regs.TBCTL.bit.PHSEN    = 0;   // 主模块不加载相位
//    //EPwm2Regs.TBCTL.bit.SWFSYNC = TB_CTR_ZERO;
//    EPwm2Regs.TBPRD              = PWM_cont;
////    if(EPwm2Regs.TBCTR + 230 < PWM_cont)
////    {
////        EPwm2Regs.TBCTR              += 230;   // 强制从0计数开始,这个值取决于中断触发相位
////    }
//    // ---- 配置 EPWM2（从模块）----
//    //EPwm7Regs.TBCTL.bit.PHSEN    = 1;   // 从模块加载相位
//    //EPwm7Regs.TBCTL.bit.SWFSYNC = TB_SYNC_IN;
//    //EPwm7Regs.TBPHS.bit.TBPHS    = EPwm2Regs.TBPRD / 2;  // 半周期相移
//    EPwm7Regs.TBPRD              = PWM_cont;
////    if(EPwm7Regs.TBCTR + 230 < PWM_cont)
////    {
////        EPwm7Regs.TBCTR              += 230;   // 清零，等待同步时刻加载相位
////    }
//
//
//    // Step 3: 开启同步链路
//    //SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
//
//}
//
//void test()
//{
//    //开互补模式
//    Dead_Band_OPEN(myEPWM2_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
//    Dead_Band_OPEN(myEPWM7_BASE,PWM_Delay_time_up,PWM_Delay_time_down);
//}
//void test_bianpin()
//{
//        if(once_t)
//        {
//            once_t =0;
//            test();
//        }
//        if(MySys.Fs<2.5e5)
//        {
//            D_set = 0.5;
//            MySys.Fs+=1000;
//            EALLOW;
//            Epwm_Fs_Update(MySys.Fs);
//            EDIS;
//        }
//}
//__interrupt void INT_myEPWM2_ISR(void)
//{
//    PWM_INTERUPPT_count++;
//    if(PWM_INTERUPPT_count>=8000000)
//    {
//        PWM_INTERUPPT_count=0;
//    }
//    if(PWM_INTERUPPT_count%1000 == 0)//原本是2
//    {
//    #ifdef BianPin
//        if(fabsf(MySys.Fs-MySys.cal_fs)>2000)//变化太小就不调频了
//        {
//            MySys.Fs=MySys.cal_fs;
//            Epwm_Fs_Update(MySys.Fs);
//        }
//    #endif
//    }
//    //test_bianpin();//开启这个需要关闭输入电压检测和主函数task指针任务
//
//    EPWM_clearEventTriggerInterruptFlag(myEPWM2_BASE);
//    Interrupt_clearACKGroup(INT_myEPWM2_INTERRUPT_ACK_GROUP);
//}
