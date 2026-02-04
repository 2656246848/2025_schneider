#ifndef TIMER_H
#define TIMER_H

// Included Files

#include "main.h"
#include "Project_Types.h"


#define myCPUTIMER0_BASE CPUTIMER0_BASE
void Timer0_init();

// Interrupt Settings for INT_myCPUTIMER0
#define INT_myCPUTIMER0 INT_TIMER0
#define INT_myCPUTIMER0_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP1
extern __interrupt void INT_myCPUTIMER0_ISR(void);


extern Uint32 Systime;
extern TaskScheduler g_Scheduler;

void    Timer0_init();
void	CPUTIMER_init();
void	TIM_INTERRUPT_init();
void configCPUTimer(uint32_t cpuTimer, float freq, float period);

#endif  // end of BOARD_H definition
