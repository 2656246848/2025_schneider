#include "mydma.h"
#include "madc.h"
#include "myfilter.h"
#include "Project_Hardware_Cfg.h" // 必须包含此头文件以获取 MAX_DMA_CHANNELS 和 DMA_BLOCK_SIZE

// =============================================================
// 【必须补上这句】告诉编译器这是一个 [6][8] 的二维数组
// 否则 &g_AdcRawBuffers[i][0] 算出来的地址是错的！
// =============================================================
extern volatile uint16_t g_AdcRawBuffers[6][8]; // 临时调试用

// 硬件查找表
static const uint32_t DMA_CH_MAP[] = {
    DMA_CH1_BASE, DMA_CH2_BASE, DMA_CH3_BASE,
    DMA_CH4_BASE, DMA_CH5_BASE, DMA_CH6_BASE
};

static const uint32_t DMA_INT_MAP[] = {
    INT_DMA_CH1, INT_DMA_CH2, INT_DMA_CH3,
    INT_DMA_CH4, INT_DMA_CH5, INT_DMA_CH6
};

//// 确保这两个宏定义可见，如果头文件里没定义，这里为了编译通过需补上
#ifndef DMA_BLOCK_SIZE
#define DMA_BLOCK_SIZE  8
#endif
#ifndef MAX_DMA_CHANNELS
#define MAX_DMA_CHANNELS 6
#endif


// =============================================================
// 5. 批量配置逻辑
// =============================================================
void HAL_DMA_ConfigOneChannel(uint32_t ch_base,
                              DMA_Trigger trigger,
                              uint32_t src_addr,
                              uint32_t dest_addr,
                              uint16_t queue_size,
                              bool enable_int)
{
    DMA_ConfigParams dmaConfig = {
          .transferTrigger      = trigger,
          .interruptMode        = DMA_INT_AT_END,
          .configSize           = DMA_CFG_SIZE_16BIT,
          .transferMode         = DMA_CFG_ONESHOT_DISABLE,
          .reinitMode           = DMA_CFG_CONTINUOUS_ENABLE,

          .burstSize            = 1,
          .srcBurstStep         = 0,
          .destBurstStep        = 1,

          .transferSize         = queue_size,

          // 【必须补上这两行！！！】
          .srcAddr              = src_addr,  // <--- 这里的变量名要和函数参数一致
          .destAddr             = dest_addr, // <--- 这里的变量名要和函数参数一致

          .srcWrapSize          = 0xFFFF,
          .srcWrapStep          = 0,
          .srcTransferStep      = 0,

          .destWrapSize         = queue_size,
          .destWrapStep         = 0,
          .destTransferStep     = 1,

          .enableInterrupt      = (enable_int ? 1 : 0)
    };

    DMA_configChannel(ch_base, &dmaConfig);
    DMA_enableTrigger(ch_base);
    DMA_startChannel(ch_base);
}

void App_DMA_Initialize(const ADC_ModuleConfig* hw)
{
    EALLOW;
    DMA_initController();
    DMA_setEmulationMode(DMA_EMULATION_FREE_RUN);

    DMA_Trigger trigger = (hw->base == ADCA_BASE) ? DMA_TRIGGER_ADCA1 : DMA_TRIGGER_ADCC1;

    for(uint16_t i = 0; i < G_Sensing_Num; i++)
    {
        if(i >= MAX_DMA_CHANNELS) break;
        bool isLast = (i == G_Sensing_Num - 1);

        // 1. 获取配置
        const Sensing_Map* cfg = &G_Sensing_Table[i];

        // 2. 直接读取绑定的地址 (无需计算)
        // 这一步是 V4.0 的精髓：地址是在 Cfg.c 里算好的，这里直接拿来用
        uint32_t srcAddr  = (uint32_t)cfg->adc_reg_src;
        uint32_t destAddr = (uint32_t)cfg->dma_buf_ptr;

        // -------------------------------------------------------------
        // 【终极调试陷阱】(如果还不放心，加上这个)
        // 如果这里 destAddr 还是 0，那就真是见鬼了
        // -------------------------------------------------------------
        // if (destAddr == 0) while(1);

        HAL_DMA_ConfigOneChannel(
            DMA_CH_MAP[i],
            trigger,
            srcAddr,
            destAddr,
            DMA_BLOCK_SIZE,
            isLast // 只有最后一个通道开中断
        );

        if(isLast)
        {
            uint32_t intNum = DMA_INT_MAP[i];
            Interrupt_register(intNum, &INT_myDMA_FrameComplete_ISR);
            Interrupt_enable(intNum);
        }
    }

    // ADC 连续模式配置
    ADC_enableContinuousMode(hw->base, ADC_INT_NUMBER1);
    ADC_clearInterruptStatus(hw->base, ADC_INT_NUMBER1);
    ADC_clearInterruptOverflowStatus(hw->base, ADC_INT_NUMBER1);

    EINT;
    EDIS;
}
// 定义调试计数器
uint32_t dma_int_counter = 0;
// =============================================================
// 6. 中断管理
// =============================================================
void DMA_INTERRUPT_init(void)
{
    // 只开启 CH6 的中断
    Interrupt_enable(INT_DMA_CH6);
}

// 帧结束中断
__interrupt void INT_myDMA_FrameComplete_ISR(void)
{
    dma_int_counter++;

    // ---------------------------------------------------------
    // 这里现在可以安全地调用 Engine 了，因为 g_AdcRawBuffers 有数据了
    // ---------------------------------------------------------
     Sensing_ProcessEngine(&g_Converter);

    Interrupt_clearACKGroup(INTERRUPT_ACK_GROUP7);
}
