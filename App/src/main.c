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
#include "BUCK_BOOST_Fuction.h"
#include "Project_Hardware_Cfg.h"
#include "System_Config.h"

unsigned int test_Flag  = 1;
//#pragma CODE_SECTION(Cal_Fs,".TI.ramfunc");


// --- 全局调度变量 ---
extern TaskScheduler g_Scheduler;

void my_delay_us(uint32_t time)//比系统更准
{
    SysCtl_delay((time*100-9)/5);
}

void BSP_init()
{
    EALLOW;
//    GPIO_init();
//    Keys_init();
    // 1. 设置引脚复用功能 (Mux) -> 只有这个函数用 GPIO_35_GPIO35 宏
    GPIO_setPinConfig(GPIO_35_GPIO35);

    // 2. 设置物理属性 (Pad) -> 注意这里用数字 35
    // GPIO_PIN_TYPE_STD: 推挽输出 (最常用)
    // 也可以或上 GPIO_PIN_TYPE_PULLUP (虽然推挽输出通常不需要内部上拉，但为了防误触可加)
    GPIO_setPadConfig(35, GPIO_PIN_TYPE_STD);

    // 3. 设置方向 (Direction) -> 核心步骤！
    GPIO_setDirectionMode(35, GPIO_DIR_MODE_OUT);

//    // 4. (可选) 设置初始电平 -> 建议在切方向之前设定，防止瞬间脉冲
    //GPIO_writePin(35, 1);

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

    // --- 步骤 1: 系统基础硬件初始化 (TI 标准流程) ---
    Device_init();
    Device_initGPIO();
    Interrupt_initModule();//初始化PIE和CPU中断标志
//     Initialize the PIE vector table with pointers to the shell interrupt
//     Service Routines (ISR).
    Interrupt_initVectorTable();

    // --- 步骤 2: 软件对象初始化 (依赖注入) ---
    //  定义配置描述符
    Converter_Init(&g_Converter, &G_Default_System_Config_V1);

    // 假设这些值来自外部（如上位机或采样初值）
    float32_t v_in_nominal = 75.0f;
    float32_t v_out_target = 400.0f;

    // 动态决定拓扑：直接修改 g_Converter 对象的运行状态，而不是配置包
    if (v_in_nominal > v_out_target) {
        g_Converter.topology = TOPOLOGY_BUCK;
    } else {
        g_Converter.topology = TOPOLOGY_BOOST;
    }

    // 设置标幺化控制目标
    // 质变点：利用双基准，输出在二次侧，使用 BASE_VOLTAGE_2
    g_Converter.ctrl.target_v_pu = TO_PU(v_out_target, BASE_VOLTAGE_1);

    // --- 步骤 5: 外设驱动初始化 (BSP 层) ---
    BSP_init();
    GPIO_writePin(35, 1);
    //PWM初始化
    EALLOW;

    // 获取系统唯一的硬件配置入口 (定义在 Project_Hardware_Cfg.c)
    // 所有的硬件细节、引脚、采样窗、基准都封装在这里面
    const ConverterConfig* cfg = &G_Default_System_Config_V1;

    // - - - 2ADC初始化配置
    // --- 2.1 硬件层初始化 (HAL) ---
    // 职责：根据配置表自动遍历引脚配置、开启 ADC 电源、设置基准
    // 这一步完成后，ADC 硬件基座已经处于“待机”状态
    HAL_ADC_HardwareInit(cfg->adc_hw, cfg->sensing_table, cfg->num_sensors);

    // --- 2.2. 业务序列初始化 (SOC Config) ---
    // 职责：根据配置表排布 SOC 采样顺序，绑定触发源 (ePWM2_SOCA)
    // 这一步完成后，ADC 已经“上膛”，只要有触发脉冲就会开始顺序采样
    ADC_App_ConfigSOC(cfg->adc_hw, cfg->sensing_table, cfg->num_sensors);

    // --- 2.3 注入式 DMA 初始化
    // 这一行代码会自动完成以下工作：
    // 1. 遍历 Sensing Table，自动开启 6 个 DMA 通道
    // 2. 将 ADC 寄存器映射到 RAMGS 数组
    // 3. 注册并使能 "末端通道" 的 ISR (INT_myDMA_LastCH_ISR)
    // 4. 开启 ADC 连续模式防锁死
    // 在 DMA 初始化之后，EINT 之前
    g_AdcRawBuffers[0][0] = 0xAAAA;
    g_AdcRawBuffers[0][1] = 0x5555;
    App_DMA_Initialize(cfg->adc_hw);
    // - - - 3EPWM初始化配置
    SysCtl_disablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    // 质变点：利用对象中的配置表自动初始化所有桥臂
    for(uint16_t i = 0; i < g_Converter.total_legs; i++)
    {
        // 调用 HAL 层函数，根据配置表自动完成底层寄存器设置
        // SYS_PWM_PRD_TICKS 是你在 System_Config.h 中定义的周期计数值
        HAL_PWM_InitLeg(&g_Converter.pwm_legs[i], (uint16_t)SYS_PWM_PRD_TICKS);
    }
    // 同步所有 PWM 计数器（TI 标准流程）
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);
    EDIS;

    // 配置 CPU 定时器：作为控制环路的主时钟 (20kHz / 50us)
    configCPUTimer(myCPUTIMER0_BASE, DEVICE_SYSCLK_FREQ, CONTROL_PERIOD_US);
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_TBCLKSYNC);



    for(uint16_t i = 0; i < g_Converter.total_legs; i++) {
        // 修正：使用 [i] 和正确的 FLAG 掩码
        EPWM_clearTripZoneFlag(g_Converter.pwm_legs[i].base, EPWM_TZ_FLAG_OST);
    }
    Converter_UpdateControl(&g_Converter, 0.3f);

    configCPUTimer(myCPUTIMER0_BASE, DEVICE_SYSCLK_FREQ, SYS_CONTROL_PERIOD_US);//SysCtl_enablePeripheral后才能开启定时器0-->20kHZ
    Interrupt_enableMaster();// Enables CPU interrupts
    CPUTimer_startTimer(myCPUTIMER0_BASE);


    while(1)
    {
        if(g_Scheduler.Event.Tick_500us == 1)
        {
            //GPIO_togglePin(35);
            g_Scheduler.Event.Tick_500us = 0;
        }
        if(g_Scheduler.Event.Tick_1ms == 1)
        {
            g_Scheduler.Event.Tick_1ms = 0;
        }
        if(g_Scheduler.Event.Tick_100ms == 1)
        {
            Converter_RefreshPhysicalValues(&g_Converter);
            g_Scheduler.Event.Tick_100ms = 0;
        }
    }
}

