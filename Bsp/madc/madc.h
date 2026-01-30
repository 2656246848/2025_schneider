#ifndef MADC_H
#define MADC_H

//
// Included Files
//

#include "main.h"
#include "myfilter.h"

#define USE_ADC_FILTER

#define myADC0_BASE ADCA_BASE
#define myADC0_RESULT_BASE ADCARESULT_BASE


// Interrupt Settings for INT_myADCA_1
#define INT_myADC0_1 INT_ADCA1
#define INT_myADC0_1_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP1
extern __interrupt void INT_myADC0_1_ISR(void);

//ADC部分
extern uint16_t myADCResult[5];
extern float32_t real_adc_value[5];
//extern float32_t Vin,Vo,Iin1,Iin2,Io;

//ADC部分

//函数
void    ADC_ASYSCTL_init();
void    ADC_init();
void    myADC_INTERRUPT_init();
void    MY_Adc_init();
void ADC_READ();
void ADC_save(volatile uint16_t* ADC_Result);
void ADC_cal(volatile uint16_t* ADC_Result,float32_t* ADC_Real_value);
void V_I_CAL(float32_t* FINAL_Result);
void MyADC_Update();
#endif
