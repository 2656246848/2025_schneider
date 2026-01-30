#ifndef __MYDMA_H__
#define __MYDMA_H__

#ifdef __cplusplus
extern "C" {
#endif


#include "driverlib.h"
#include "device.h"


#define INT_myDMA0_INTERRUPT_ACK_GROUP INTERRUPT_ACK_GROUP7

void initializeDMA(void);
extern __interrupt void INT_myDMA0_ISR(void);

#ifdef __cplusplus
}
#endif

#endif  // end of BOARD_H definition

