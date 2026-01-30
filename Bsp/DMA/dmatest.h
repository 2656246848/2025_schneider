#ifndef __DMATEST_H__
#define __DMATEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern uint16_t sData[15];
extern uint16_t rData[15];

void initDMA(void);
void fail(void);
__interrupt void dmaISR(void);

#ifdef __cplusplus
}
#endif

#endif  // end of BOARD_H definition
