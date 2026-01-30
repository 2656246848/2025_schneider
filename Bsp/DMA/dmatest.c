//
// FILE: dma_test.c
//
// TITLE: Simple DMA Test Program (RAM to RAM)
//

#include "driverlib.h"
#include "device.h"

#define BURST       1
#define TRANSFER    5

// DMA buffers
#pragma DATA_SECTION(sData, "ramgs0");
#pragma DATA_SECTION(rData, "ramgs0");

uint16_t sData[15];
uint16_t rData[15];

volatile uint16_t dma_done = 0;

__interrupt void dmaISR(void);
void initDMA(void);
void fail(void);

//void main(void)
//{
//    uint16_t i;
//
//    Device_init();
//    Interrupt_initModule();
//    Interrupt_initVectorTable();
//
//    Interrupt_register(INT_DMA_CH6, dmaISR);
//
//    // 初始化测试数据
//    for(i = 0; i < 128; i++) {
//        sData[i] = i;
//        rData[i] = 0;
//    }
//
//    initDMA();
//
//    Interrupt_enable(INT_DMA_CH6);
//    EINT;
//
//    DMA_startChannel(DMA_CH6_BASE);
//
//    while(!dma_done) {
//        DMA_forceTrigger(DMA_CH6_BASE); // 触发一次传输
//        DEVICE_DELAY_US(100);          // 简单延迟
//    }
//
//    ESTOP0;  // DMA 测试结束，停止执行
//}

void initDMA(void)
{
    DMA_initController();

    DMA_ConfigParams dmaConfig = {
          .transferTrigger     = DMA_TRIGGER_ADCA1,
          .interruptMode       = DMA_INT_AT_END,
          .enableInterrupt     = 1,
          .configSize          = DMA_CFG_SIZE_16BIT,
          .transferMode        = DMA_CFG_ONESHOT_DISABLE,//每次触发时 只搬运一次
          .reinitMode          = DMA_CFG_CONTINUOUS_ENABLE,  // 可循环重用通道

          .burstSize           = 1,         // 每次传1个数据
          .transferSize        = 15,        // 总共搬15次 sData[0]~sData[14]

          .srcAddr             = (uint32_t)sData,
          .destAddr            = (uint32_t)rData,

          .srcBurstStep        = 1,
          .destBurstStep       = 1,
          .srcTransferStep     = 1,
          .destTransferStep    = 1,

          .srcWrapSize         = 0xFFFF,    // 不回绕
          .srcWrapStep         = 0,

          .destWrapSize        = 5,         // rData[0] ~ rData[4] 共5个位置
          .destWrapStep        = 0         // 回绕回0
    };

    DMA_configChannel(DMA_CH6_BASE, &dmaConfig);
}

__interrupt void dmaISR(void)
{
    uint16_t i = 0;
    DMA_stopChannel(DMA_CH6_BASE);
    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP7);

//    for (i = 0; i < 8; i++) {
//        if (rData[i] != i) {
//            fail(); // 数据校验失败
//        }
//    }

    dma_done = 1;  // 测试完成
}

void fail(void)
{
    ESTOP0;
    while(1);
}
