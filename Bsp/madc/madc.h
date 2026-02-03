#ifndef MADC_H
#define MADC_H

#include "main.h"
#include "myfilter.h"
#include "BUCK_BOOST_Fuction.h"

extern volatile uint16_t myADCResult[5];//在Cfg里定义，但是在这样extern出去，功能细分

void HAL_ADC_HardwareInit(const ADC_ModuleConfig* hw, const Sensing_Map* table, uint16_t num);
void ADC_App_ConfigSOC(const ADC_ModuleConfig* hw, const Sensing_Map* table, uint16_t num);

__interrupt void INT_myADC0_1_ISR(void);

#endif
