#include "timer.h"
//#include "myadc.h"
//#include "myepwm.h"
//#include "pid.h"
#include "oled.h"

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
    //GPIO_togglePin(23);
    Systime++;
    Timer0_1_Task=1;
    if(Systime%4==0)
        Timer0_4_Task=1;
    if(Systime%9==0)
        Timer0_9_Task=1;
    if(Systime%11==0)
        Timer0_11_Task=1;
    if(Systime%101==0)
        Timer0_101_Task=1;
    if(Systime%2000==0)
        Timer0_2000_Task=1;
    if(Systime%100000==0)
        Timer0_100000_Task=1;
    if(Systime>=8000000) Systime=0;

    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP1);
}

