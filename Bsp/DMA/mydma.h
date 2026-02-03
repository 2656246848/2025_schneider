#ifndef MYDMA_H_
#define MYDMA_H_

#include "driverlib.h"
#include "device.h"
#include "BUCK_BOOST_Fuction.h"// 包含配置结构体定义

void App_DMA_Initialize(const ADC_ModuleConfig* hw);
__interrupt void INT_myDMA_FrameComplete_ISR(void);

#endif
