#include "mydma.h"
#include "myfilter.h"

#pragma DATA_SECTION(test_d, "ramgs0");
#pragma DATA_SECTION(test_r, "ramgs0");
uint32_t dma_int_counter = 0;
uint32_t test_d[5]={1,2,3,4,5};
uint32_t test_r[5]={0,0,0,0,0};

void configureDMAChannels();
void DMA_INTERRUPT_init(void);

// initializeDMA - Initialize DMA through hard reset
//
void initializeDMA(void)
{
    Interrupt_register(INT_DMA_CH1, INT_myDMA0_ISR);
    // Perform a hard reset on DMA
    DMA_initController();
    // Allow DMA to run free on emulation suspend
    DMA_setEmulationMode(DMA_EMULATION_FREE_RUN);
    //DMA_setEmulationMode(DMA_EMULATION_STOP);
    configureDMAChannels();

    DMA_INTERRUPT_init();//使能中断
    //使能
    DMA_startChannel(DMA_CH1_BASE);
    DMA_startChannel(DMA_CH2_BASE);
    DMA_startChannel(DMA_CH3_BASE);
    DMA_startChannel(DMA_CH4_BASE);
    DMA_startChannel(DMA_CH5_BASE);
}

void configureDMAChannels(void)
{
    DMA_ConfigParams dmaConfig = {
          .transferTrigger     = DMA_TRIGGER_ADCA1,
          .interruptMode       = DMA_INT_AT_END,//传输完成时进中断，由transferSize 设定数据量
          .enableInterrupt     = 1,
          .configSize          = DMA_CFG_SIZE_16BIT,
          .transferMode        = DMA_CFG_ONESHOT_DISABLE,//每次触发时 只搬运一次
          .reinitMode          = DMA_CFG_CONTINUOUS_ENABLE,  // 可循环重用通道

          .burstSize           = 1,         // 每次传1个数据
          .transferSize        = QUEUE_SIZE,

          .srcAddr             = (uint32_t)&AdcaResultRegs.ADCRESULT0,
          .destAddr            = (uint32_t)adcQueue0,
          //.srcAddr             = (uint32_t)test_d,
          //.destAddr            = (uint32_t)test_r,

          .srcBurstStep        = 0,
          .srcTransferStep     = 0,
          .destBurstStep       = 1,
          .destTransferStep    = 1,

          .srcWrapSize         = 0xFFFF,    // 不回绕
          .srcWrapStep         = 0,

          .destWrapSize        = QUEUE_SIZE,         // rData[0] ~ rData[4] 共5个位置,内循环读5个值后回到初始位置
          .destWrapStep        = 0         // 外循环回绕0，初始位置地址-0
    };
    DMA_configChannel(DMA_CH1_BASE, &dmaConfig);

    dmaConfig.srcAddr             = (uint32_t)&AdcaResultRegs.ADCRESULT1,
    dmaConfig.destAddr            = (uint32_t)adcQueue1,
    DMA_configChannel(DMA_CH2_BASE, &dmaConfig);

    dmaConfig.srcAddr             = (uint32_t)&AdcaResultRegs.ADCRESULT2,
    dmaConfig.destAddr            = (uint32_t)adcQueue2,
    DMA_configChannel(DMA_CH3_BASE, &dmaConfig);

    dmaConfig.srcAddr             = (uint32_t)&AdcaResultRegs.ADCRESULT3,
    dmaConfig.destAddr            = (uint32_t)adcQueue3,
    DMA_configChannel(DMA_CH4_BASE, &dmaConfig);

    dmaConfig.srcAddr             = (uint32_t)&AdcaResultRegs.ADCRESULT4,
    dmaConfig.destAddr            = (uint32_t)adcQueue4,
    DMA_configChannel(DMA_CH5_BASE, &dmaConfig);

}

void DMA_INTERRUPT_init(void)
{
    Interrupt_enable(INT_DMA_CH1);
    EINT;
}

__interrupt void INT_myDMA0_ISR(void)//
{
    dma_int_counter++;
    Interrupt_clearACKGroup(INT_myDMA0_INTERRUPT_ACK_GROUP);
}
