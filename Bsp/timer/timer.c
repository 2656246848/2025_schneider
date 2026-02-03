#include "timer.h"
#include "System_Config.h"
#include "BUCK_BOOST_Fuction.h"
#include "task.h"
//#include "myadc.h"
//#include "myepwm.h"
//#include "pid.h"

/*********定时器0任务变量************/
Uint32 Systime=0;   // 全局变量，用于存储毫秒级计数值
volatile unsigned int Timer0_1_Task;
volatile unsigned int Timer0_4_Task;
volatile unsigned int Timer0_9_Task;
volatile unsigned int Timer0_11_Task;
volatile unsigned int Timer0_101_Task;
volatile unsigned int Timer0_2000_Task;
volatile unsigned int Timer0_100000_Task;

void Timer0_init()
{
	EALLOW;
	CPUTIMER_init();
	TIM_INTERRUPT_init();
	EDIS;
}

void CPUTIMER_init(){
	//myCPUTIMER0 initialization 
	CPUTimer_setEmulationMode(myCPUTIMER0_BASE, CPUTIMER_EMULATIONMODE_RUNFREE);
	CPUTimer_setPreScaler(myCPUTIMER0_BASE, 0U);//无分频
	CPUTimer_setPeriod(myCPUTIMER0_BASE, 100000U);
	CPUTimer_enableInterrupt(myCPUTIMER0_BASE);
	CPUTimer_stopTimer(myCPUTIMER0_BASE);//所有外设初始化完毕才开定时器

	CPUTimer_reloadTimerCounter(myCPUTIMER0_BASE);
}

//配置定时器中断
void TIM_INTERRUPT_init(){
	
	// Interrupt Setings for INT_myCPUTIMER0
	Interrupt_register(INT_myCPUTIMER0, &INT_myCPUTIMER0_ISR);
	Interrupt_enable(INT_myCPUTIMER0);

}

//定时器period单位为us
void configCPUTimer(uint32_t cpuTimer, float freq, float period)
{
    uint32_t temp;

    //
    // Initialize timer period:
    //
    temp = (uint32_t)((freq / 1000000) * period);
    CPUTimer_setPeriod(cpuTimer, temp);

    //
    // Set pre-scale counter to divide by 1 (SYSCLKOUT):
    //
    CPUTimer_setPreScaler(cpuTimer, 0);

    //
    // Initializes timer control register. The timer is stopped, reloaded,
    // free run disabled, and interrupt enabled.
    // Additionally, the free and soft bits are set
    //
    CPUTimer_stopTimer(cpuTimer);
    CPUTimer_reloadTimerCounter(cpuTimer);
    CPUTimer_setEmulationMode(cpuTimer,
                              CPUTIMER_EMULATIONMODE_STOPAFTERNEXTDECREMENT);
    CPUTimer_enableInterrupt(cpuTimer);
    //CPUTimer_startTimer(cpuTimer);

}

uint32_t tim_cnt1=0,tim_cnt2=0,tim_cnt0=0;

__interrupt void INT_myCPUTIMER0_ISR(void)
{
    // --- 1. 硬实时控制任务 (High Priority) ---
    // 核心 50us 控制环路直接在 ISR 中执行，消除 while(1) 轮询带来的时间抖动
    // 注意：raw_adc_data 应根据你实际的 ADC 结果寄存器获取
//    Converter_UpdateMeasurements(&g_Converter, raw_adc_data);
//    Converter_ControlLoop(&g_Converter);

    // --- 2. 软实时任务分发 (Lower Priority) ---
    // 使用简单的自减计数器替代取模运算 (%)，大幅降低 CPU 开销
    static uint16_t cnt_500us = TICKS_500US;
    static uint16_t cnt_1ms   = TICKS_1MS;
    static uint16_t cnt_5ms   = TICKS_5MS;
    static uint16_t cnt_100ms = TICKS_100MS;

    // 500us 任务节拍
    if (--cnt_500us == 0) {
        g_Scheduler.Event.Tick_500us = 1;
        cnt_500us = TICKS_500US;
    }

    // 1ms 任务节拍 (对应原 Timer0_9_Task)
    if (--cnt_1ms == 0) {
        g_Scheduler.Event.Tick_1ms = 1;
        cnt_1ms = TICKS_1MS;
    }

    // 5ms 任务节拍 (对应原 Timer0_101_Task)
    if (--cnt_5ms == 0) {
        g_Scheduler.Event.Tick_5ms = 1;
        cnt_5ms = TICKS_5MS;
    }

    // 100ms 任务节拍 (UI刷新等)
    if (--cnt_100ms == 0) {
        g_Scheduler.Event.Tick_100ms = 1;
        cnt_100ms = TICKS_100MS;
    }

    // 全局系统心跳
    Systime++;
    if(Systime>=8000000) Systime=0;

    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
}

