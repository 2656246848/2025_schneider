#include "mypwm.h"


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
 * @brief F280025C 专用 ePWM 桥臂初始化 (V4.3 修正驱动库类型兼容)
 */
void HAL_PWM_InitLeg(PowerConverter* p, uint16_t leg_idx, uint16_t period_ticks)
{
    // 获取当前桥臂配置指针
    PWM_Leg* leg = &p->pwm_legs[leg_idx];
    uint32_t base = leg->base;

    // --- 步骤 1: 拓扑决策点 (Decision Point) ---
    uint16_t cmp_offset;
    EPWM_ActionQualifierOutputModule aq_module;
    uint16_t db_input_src; // 修正：DriverLib 使用 uint16_t 配合宏定义
    EPWM_ActionQualifierOutputEvent aq_up_evt, aq_down_evt;

    if (p->ctrl.topology == TOPOLOGY_BOOST)
    {
        // BOOST 模式：控制 A 管 (CMPA)
        cmp_offset   = EPWM_O_CMPA;
        aq_module    = EPWM_ACTION_QUALIFIER_A; // 对应枚举 EPWM_ActionQualifierOutputModule
        db_input_src = EPWM_DB_INPUT_EPWMA;     // 使用宏定义 0U
        aq_up_evt    = EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPA;
        aq_down_evt  = EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPA;
    }
    else
    {
        // BUCK 模式：控制 B 管 (CMPB)
        cmp_offset   = EPWM_O_CMPB;
        aq_module    = EPWM_ACTION_QUALIFIER_B; // 对应枚举 EPWM_ActionQualifierOutputModule
        db_input_src = EPWM_DB_INPUT_EPWMB;     // 使用宏定义 1U
        aq_up_evt    = EPWM_AQ_OUTPUT_ON_TIMEBASE_UP_CMPB;
        aq_down_evt  = EPWM_AQ_OUTPUT_ON_TIMEBASE_DOWN_CMPB;
    }

    // --- 步骤 2: 绑定运行时控制指针 ---
    // 根据 hw_epwm.h 确认：CMPx 整数部分 = 起始地址 + 偏移量 + 1
    leg->p_active_cmp_reg = (volatile uint16_t*)(base + cmp_offset + 1);

    // --- 步骤 3: 硬件配置执行 (受 EALLOW 保护) ---
    EALLOW;

    // 3.1 GPIO 初始化
    GPIO_setPinConfig(leg->pin_a_config);
    GPIO_setQualificationMode(leg->pin_a_number, GPIO_QUAL_SYNC);
    GPIO_setPinConfig(leg->pin_b_config);
    GPIO_setQualificationMode(leg->pin_b_number, GPIO_QUAL_SYNC);

    // 3.2 时基子模块 (TB)
    EPWM_setTimeBaseCounterMode(base, EPWM_COUNTER_MODE_UP_DOWN);
    EPWM_setTimeBasePeriod(base, period_ticks);
    EPWM_setTimeBaseCounter(base, 0);
    EPWM_setClockPrescaler(base, EPWM_CLOCK_DIVIDER_1, EPWM_HSCLOCK_DIVIDER_1);

    // 3.3 影子寄存器
    EPWM_setPeriodLoadMode(base, EPWM_PERIOD_SHADOW_LOAD);
    EPWM_selectPeriodLoadEvent(base, EPWM_SHADOW_LOAD_MODE_COUNTER_ZERO);
    EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_A, EPWM_COMP_LOAD_ON_CNTR_ZERO);
    EPWM_setCounterCompareShadowLoadMode(base, EPWM_COUNTER_COMPARE_B, EPWM_COMP_LOAD_ON_CNTR_ZERO);

    // 3.4 移相与同步链
    uint16_t phase_ticks = (uint16_t)((leg->phase_shift_deg / 360.0f) * 2.0f * (float32_t)period_ticks);
    EPWM_setPhaseShift(base, phase_ticks);
    EPWM_setCountModeAfterSync(base, leg->phase_direction);
    if (leg->phase_shift_deg == 0.0f) {
        EPWM_disablePhaseShiftLoad(base);
        EPWM_enableSyncOutPulseSource(base, EPWM_SYNC_OUT_PULSE_ON_CNTR_ZERO);
    } else {
        EPWM_enablePhaseShiftLoad(base);
        EPWM_setSyncInPulseSource(base, leg->sync_src);
        EPWM_enableSyncOutPulseSource(base, EPWM_SYNC_OUT_PULSE_ON_SOFTWARE);
        EPWM_selectPeriodLoadEvent(base, EPWM_SHADOW_LOAD_MODE_COUNTER_SYNC);
    }

    // 3.5 动作限定器 (AQ)
    EPWM_setActionQualifierAction(base, aq_module, EPWM_AQ_OUTPUT_HIGH, aq_up_evt);
    EPWM_setActionQualifierAction(base, aq_module, EPWM_AQ_OUTPUT_LOW,  aq_down_evt);

    // 3.6 死区模块 (DB)
    EPWM_setDeadBandDelayPolarity(base, EPWM_DB_RED, EPWM_DB_POLARITY_ACTIVE_HIGH);
    EPWM_setDeadBandDelayPolarity(base, EPWM_DB_FED, EPWM_DB_POLARITY_ACTIVE_LOW);
    EPWM_setDeadBandDelayMode(base, EPWM_DB_RED, true);
    EPWM_setDeadBandDelayMode(base, EPWM_DB_FED, true);

    // 关键修正：这里调用两个专门的设置函数
    EPWM_setRisingEdgeDeadBandDelayInput(base, db_input_src);
    EPWM_setFallingEdgeDeadBandDelayInput(base, db_input_src);

    uint16_t db_red_ticks = (uint16_t)(leg->deadband_red_ns * (DEVICE_SYSCLK_FREQ / 1e9f));
    uint16_t db_fed_ticks = (uint16_t)(leg->deadband_fed_ns * (DEVICE_SYSCLK_FREQ / 1e9f));
    EPWM_setRisingEdgeDelayCount(base, db_red_ticks);
    EPWM_setFallingEdgeDelayCount(base, db_fed_ticks);

    // 3.7 ADC 触发 & 安全防御
    if (leg->adc_trigger_en) {
        EPWM_setADCTriggerSource(base, EPWM_SOC_A, EPWM_SOC_TBCTR_ZERO);
        EPWM_setADCTriggerEventPrescale(base, EPWM_SOC_A, 1);
        EPWM_enableADCTrigger(base, EPWM_SOC_A);
    }

    EPWM_disableGlobalLoad(base);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_A, 0);
    EPWM_setCounterCompareValue(base, EPWM_COUNTER_COMPARE_B, 0);

    EPWM_forceTripZoneEvent(base, EPWM_TZ_FORCE_EVENT_OST);

    EDIS;
}

/**
 * @brief 更新指定桥臂的占空比
 * 只更新上管占空比COMA，下管一般在死区模式，互补
 * @param duty_pu 占空比标幺值 (0.0 到 1.0)
 * @param period_ticks 当前系统的周期计数值 (SYS_PWM_PRD_TICKS)
 */
// 在 BUCK_BOOST_Fuction.c 或 main.c 的中断中执行
/**
 * @brief 硬件占空比物理更新 (底层执行器)
 * @param p 转换器对象
 * @param duty_pu 逻辑占空比 (0.0~1.0)
 * @note 职责：处理逻辑占空比到物理寄存器 (CMPA/CMPB) 的最终映射
 */
void Converter_UpdateControl(PowerConverter* p, float32_t duty_pu) {
    // 1. 计算 Ticks (逻辑保持不变)
    uint16_t cmp_val = (uint16_t)((1.0f - duty_pu) * (float32_t)SYS_PWM_PRD_TICKS);

    // 2. 极致性能更新：不再有 if，只有一行地址解引用
    for(uint16_t i = 0; i < p->total_legs; i++) {
        *(p->pwm_legs[i].p_active_cmp_reg) = cmp_val;
    }
}


/** @brief 硬件级封锁所有输出 (OST 模式) */
void HAL_PWM_DisableOutputs(PowerConverter* p) {
    EALLOW;
    for(uint16_t i = 0; i < p->total_legs; i++) {
        uint32_t base = p->pwm_legs[i].base;
        // 配置动作（如果在初始化已配好，此处可省略，仅保留 Force）
        EPWM_setTripZoneAction(base, EPWM_TZ_ACTION_EVENT_TZA, EPWM_TZ_ACTION_LOW);
        EPWM_setTripZoneAction(base, EPWM_TZ_ACTION_EVENT_TZB, EPWM_TZ_ACTION_LOW);
        // 立即触发硬件封锁
        EPWM_forceTripZoneEvent(base, EPWM_TZ_FORCE_EVENT_OST);
    }
    EDIS;
}

/** @brief 解除硬件封锁，允许发波 */
void HAL_PWM_EnableOutputs(PowerConverter* p) {
    EALLOW;
    for(uint16_t i = 0; i < p->total_legs; i++) {
        // 清除 OST 标志位，硬件恢复发波能力
        EPWM_clearTripZoneFlag(p->pwm_legs[i].base, EPWM_TZ_FLAG_OST);
    }
    EDIS;
}


