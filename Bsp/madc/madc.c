#include "madc.h"
#include "task.h"

/**
 * @brief ADC 模块基础硬件初始化 (完全参数化版)
 * @param hw 模块级硬件配置指针
 * @param table 采样映射表指针
 * @param num 传感器数量
 */
void HAL_ADC_HardwareInit(const ADC_ModuleConfig* hw, const Sensing_Map* table, uint16_t num)
{
    EALLOW;
    // 1. 引脚配置
    //GPIO_setPinConfig(GPIO_233_GPIO233);//Iout
    for(uint16_t i = 0; i < num; i++) {
        GPIO_setAnalogMode(table[i].gpioNumber, GPIO_ANALOG_ENABLED);
    }

    // 2. 基准设置 (回归旧代码验证过的 Internal 模式)
    ASysCtl_disableTemperatureSensor();
    // Set the analog voltage reference selection to internal.
    ASysCtl_setAnalogReferenceInternal( ASYSCTL_VREFHIA | ASYSCTL_VREFHIC );
    // Set the internal analog voltage reference selection to 1.65V/2.5.
    ASysCtl_setAnalogReference2P5( ASYSCTL_VREFHIA | ASYSCTL_VREFHIC );

    ADC_setOffsetTrimAll(ADC_REFERENCE_INTERNAL, ADC_REFERENCE_2_5V);
    ADC_setINLTrim(hw->base);


    // 3. 模块配置
    ADC_setPrescaler(hw->base, ADC_CLK_DIV_2_0);
    ADC_setInterruptPulseMode(hw->base, ADC_PULSE_END_OF_CONV);
    ADC_enableConverter(hw->base);
    EDIS;

/*注释下面两行关闭adc中断*/
//    Interrupt_register(INT_ADCA1, &INT_myADC0_1_ISR);
//    Interrupt_enable(INT_ADCA1);

    //*****************涓柇璁剧疆
    // ADC Interrupt 1 Configuration
    //      SOC/EOC number  : 1
    //      Interrupt Source: enabled
    //      Continuous Mode : disabled
    ADC_setInterruptSource(ADCA_BASE, ADC_INT_NUMBER1, ADC_SOC_NUMBER5);//？？？？
    ADC_enableInterrupt(ADCA_BASE, ADC_INT_NUMBER1);
    ADC_clearInterruptStatus(ADCA_BASE, ADC_INT_NUMBER1);
    // [核心修复] 开启连续中断模式
    // 允许 ADC 在标志位未清除的情况下，依然产生新的中断脉冲给 DMA
    ADC_enableContinuousMode(ADCA_BASE, ADC_INT_NUMBER1);

    DEVICE_DELAY_US(1000);
}

/**
 * @brief 业务采样序列配置 (完全参数化版)
 * 职责：解析配置表，实现“引脚->SOC->内存”的流水线自动化
 */
void ADC_App_ConfigSOC(const ADC_ModuleConfig* hw, const Sensing_Map* table, uint16_t num)
{
    EALLOW;

    // 1. 优先级与模式配置
    ADC_setSOCPriority(hw->base, hw->prio);
    ADC_disableBurstMode(hw->base);

    // 2. 自动化 SOC 排队逻辑
    // i 既是配置表的索引，也直接对应 SOC0, SOC1... 确保地址连续
    for(uint16_t i = 0; i < num; i++)
    {
        const Sensing_Map* map = &table[i];

        // 核心配置：将表中描述的通道、窗口、触发源绑定到 SOC[i]
        ADC_setupSOC(hw->base, (ADC_SOCNumber)i, hw->trigger,
                     map->channel, map->sampleWindow);

        // 禁用 SOC 内部中断触发 (由硬件触发源 hw->trigger 控制)
        ADC_setInterruptSOCTrigger(hw->base, (ADC_SOCNumber)i, ADC_INT_SOC_TRIGGER_NONE);
    }

    // 3. 中断与 DMA 触发源绑定
    // 自动将“中断信号”绑定在“序列中最后一个 SOC”的结束点上
    ADC_setInterruptSource(hw->base, hw->intNum, (ADC_SOCNumber)(num - 1));

    // 4. 开启 DMA 脉冲链
    ADC_enableContinuousMode(hw->base, hw->intNum);
    ADC_enableInterrupt(hw->base, hw->intNum);

    // 5. 初始状态清理
    ADC_clearInterruptStatus(hw->base, hw->intNum);

    EDIS;
}


uint32_t cnt=0;
__interrupt void INT_myADC0_1_ISR(void)
{
    cnt++;
    if(cnt>=8000000)
    {
        cnt=0;
    }

    ADC_clearInterruptStatus(ADCA_BASE, ADC_INT_NUMBER1);
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
}
