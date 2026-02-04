#include "main.h"
#include "timer.h"
#include "mypwm.h"
#include "madc.h"
#include "mydma.h"
//#include "PID.h"
//#include "myspi.h"
//#include "Lcd_Driver.h"
//#include "myiic.h"
//#include "GUI.h"
//#include "Uart.h"
//#include "key.h"
//#include "ui.h"
//#include "link.h"
#include "task.h"
#include "Project_Types.h"
#include "System_Config.h"
#include "Project_Hardware_Cfg.h"
#include "BUCK_BOOST_Fuction.h"

unsigned int test_Flag  = 1;
//#pragma CODE_SECTION(Cal_Fs,".TI.ramfunc");

void my_delay_us(uint32_t time)//比系统更准
{
    SysCtl_delay((time*100-9)/5);
}

void BSP_init()
{
    EALLOW;
//    GPIO_init();
//    Keys_init();
//    // 1. 设置引脚复用功能 (Mux) -> 只有这个函数用 GPIO_35_GPIO35 宏
//    GPIO_setPinConfig(GPIO_35_GPIO35);
//    GPIO_setPadConfig(35, GPIO_PIN_TYPE_STD);
//    // 3. 设置方向 (Direction) -> 核心步骤！
//    GPIO_setDirectionMode(35, GPIO_DIR_MODE_OUT);

    Timer0_init();
//    initializeDMA();
//    MY_Adc_init();//ADC
//    MySPI_init();
//    mySCI_init();
//    UI_Init();
    EDIS;
}

void main(void){
    #ifdef _FLASH
    memcpy(&RamfuncsLoadStart, &RamfuncsLoadEnd, (size_t)&RamfuncsRunStart);
    #endif

    // --- 步骤 0: 系统基础硬件初始化 (TI 标准流程) ---
    Device_init();
    Device_initGPIO();
    Interrupt_initModule();//初始化PIE和CPU中断标志
    Interrupt_initVectorTable();

    // --- 步骤 1: 软件对象初始化 (依赖注入) ---
    // 职责：将静态配置表(Cfg)注入到动态运行对象(Converter)中
    Converter_Init(&g_Converter, &G_Default_System_Config_V1);

    // --- 步骤 2: 动态运行模式决策 ---
    // 假设这些值来自外部（如上位机或采样初值）
    float32_t v_in_nominal = 75.0f;
    float32_t v_out_target = 400.0f;

    // 【修改点】访问路径变更：topology 现在位于 ctrl 成员内
    if (v_in_nominal > v_out_target) {
        g_Converter.ctrl.topology = TOPOLOGY_BUCK;
    } else {
        g_Converter.ctrl.topology = TOPOLOGY_BOOST;
    }

    // --- 步骤 3: 设置控制目标 (标幺化) ---
    // 【修改点】利用 System_Config.h 中的统一宏进行转换
    // 这里的 BASE_VOLTAGE_1 已经在 System_Config.h 中统一定义
    g_Converter.ctrl.target_v_pu = TO_PU(v_out_target, BASE_VOLTAGE_1);

    // --- 步骤 4: 外设驱动初始化 (根据配置表自动适配) ---
    BSP_init();

    EALLOW;
    const ConverterConfig* cfg = &G_Default_System_Config_V1;

    // 4.1 ADC & DMA 初始化 (V4.0 核心)
    // 根据配置表自动排布 SOC 并绑定 DMA 缓冲区地址
    HAL_ADC_HardwareInit(cfg->adc_hw, cfg->sensing_table, cfg->num_sensors);
    ADC_App_ConfigSOC(cfg->adc_hw, cfg->sensing_table, cfg->num_sensors);
    App_DMA_Initialize(cfg->adc_hw);

    // 4.2 PWM 初始化
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    for(uint16_t i = 0; i < g_Converter.total_legs; i++)
    {
        // 利用 System_Config.h 中的 SYS_PWM_PRD_TICKS 自动计算周期
        // 传入对象指针、当前桥臂索引、以及周期 Ticks
        // 函数内部会根据 p->ctrl.topology 自动选择 CMPA 或 CMPB 控制逻辑
        HAL_PWM_InitLeg(&g_Converter, i, (uint16_t)SYS_PWM_PRD_TICKS);
}
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    EDIS;

    // --- 步骤 5: 系统启动与中断使能 ---
    // 配置控制环路主时钟 (例如 25us 周期，对应 40kHz)
    configCPUTimer(myCPUTIMER0_BASE, DEVICE_SYSCLK_FREQ, SYS_CONTROL_PERIOD_US);//SysCtl_enablePeripheral后才能开启定时器0-->20kHZ
    Interrupt_enableMaster();// Enables CPU interrupts
    CPUTimer_startTimer(myCPUTIMER0_BASE);

    for(uint16_t i = 0; i < g_Converter.total_legs; i++) {
        // 修正：使用 [i] 和正确的 FLAG 掩码
        EPWM_clearTripZoneFlag(g_Converter.pwm_legs[i].base, EPWM_TZ_FLAG_OST);
    }
    Converter_UpdateControl(&g_Converter, 0.3f);

    while(1)
    {
        if(g_Scheduler.Event.Tick_500us == 1)
        {
            //GPIO_togglePin(35);
            g_Scheduler.Event.Tick_500us = 0;
        }
        if(g_Scheduler.Event.Tick_1ms == 1)
        {
            //Converter_StateMachine(&g_Converter);//状态机
            g_Scheduler.Event.Tick_1ms = 0;
        }
        if(g_Scheduler.Event.Tick_100ms == 1)
        {
            Converter_RefreshPhysicalValues(&g_Converter);//物理量还原
            g_Scheduler.Event.Tick_100ms = 0;
        }
    }
}

