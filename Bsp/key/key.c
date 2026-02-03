#include "key.h"
#include "ui.h"

// ISR 只置这个标志；主循环/定时器看到后调用 Keys_scanService()
volatile bool keys_scan_request = false;

// ======================= Board_init =======================
void Keys_init(void)
{
    EALLOW;

    Keys_PinMux_init();
    Keys_INPUTXBAR_init();   // 此示例里为空实现，可保留
    Keys_GPIO_init();
    Keys_XINT_init();
    Keys_INTERRUPT_init();

    EDIS;
}

// ======================= PINMUX ===========================
void Keys_PinMux_init(void)
{
    // 将四个按键引脚固定成 GPIO 功能，避免被其他外设复用
    GPIO_setPinConfig(myGPIO0_GPIO_PIN_CONFIG);
    GPIO_setPinConfig(myGPIO1_GPIO_PIN_CONFIG);
    GPIO_setPinConfig(myGPIO5_GPIO_PIN_CONFIG);
    GPIO_setPinConfig(myGPIO6_GPIO_PIN_CONFIG);
}

// ======================= GPIO =============================
static inline void _one_key_gpio_init(uint32_t gpio)
{
    // 上拉输入；若外部已上拉，可改为 GPIO_PIN_TYPE_STD
    GPIO_setPadConfig(gpio, GPIO_PIN_TYPE_PULLUP);

    // 输入方向
    GPIO_setDirectionMode(gpio, GPIO_DIR_MODE_IN);

    // 采样方式：同步采样。如需硬件去抖，可改 GPIO_QUAL_6SAMPLE 并设置周期。
//    GPIO_setQualificationMode(gpio, GPIO_QUAL_SYNC);
    // 若要硬件去抖，放开下面两行为例（6样本、周期举例 50000）：
     GPIO_setQualificationMode(gpio, GPIO_QUAL_6SAMPLE);
     GPIO_setQualificationPeriod(gpio, 50000U); // SYSCLK=100MHz → 每样本 ~0.5ms
}

void Keys_GPIO_init(void)
{
    myGPIO0_init();
    myGPIO1_init();
    myGPIO5_init();
    myGPIO6_init();
}

void myGPIO0_init(void) { _one_key_gpio_init(myGPIO0); }
void myGPIO1_init(void) { _one_key_gpio_init(myGPIO1); }
void myGPIO5_init(void) { _one_key_gpio_init(myGPIO5); }
void myGPIO6_init(void) { _one_key_gpio_init(myGPIO6); }

// ======================= INPUTXBAR =========================
// 本例中不用手动设置，因为 GPIO_setInterruptPin() 会配置 Input X-BAR
void Keys_INPUTXBAR_init(void)
{
    myINPUTXBARINPUT0_init();
    myINPUTXBARINPUT1_init();
    myINPUTXBARINPUT2_init();
    myINPUTXBARINPUT3_init();
}
void myINPUTXBARINPUT0_init(void) { /* 空实现 */ }
void myINPUTXBARINPUT1_init(void) { /* 空实现 */ }
void myINPUTXBARINPUT2_init(void) { /* 空实现 */ }
void myINPUTXBARINPUT3_init(void) { /* 空实现 */ }

// ======================= XINT（用 GPIO 封装 API） =========
void Keys_XINT_init(void)
{
    myGPIO0_XINT_init();
    myGPIO1_XINT_init();
    myGPIO5_XINT_init();
    myGPIO6_XINT_init();
}

void myGPIO0_XINT_init(void)
{
    GPIO_setInterruptType(myGPIO0_XINT, myGPIO_XINT_TYPE); // 下降沿
    GPIO_setInterruptPin(myGPIO0, myGPIO0_XINT);           // 绑定 GPIO0 → XINT1（经 Input X-BAR）
    GPIO_enableInterrupt(myGPIO0_XINT);
}

void myGPIO1_XINT_init(void)
{
    GPIO_setInterruptType(myGPIO1_XINT, myGPIO_XINT_TYPE);
    GPIO_setInterruptPin(myGPIO1, myGPIO1_XINT);           // GPIO1 → XINT2
    GPIO_enableInterrupt(myGPIO1_XINT);
}

void myGPIO5_XINT_init(void)
{
    GPIO_setInterruptType(myGPIO5_XINT, myGPIO_XINT_TYPE);
    GPIO_setInterruptPin(myGPIO5, myGPIO5_XINT);           // GPIO5 → XINT3
    GPIO_enableInterrupt(myGPIO5_XINT);
}

void myGPIO6_XINT_init(void)
{
    GPIO_setInterruptType(myGPIO6_XINT, myGPIO_XINT_TYPE);
    GPIO_setInterruptPin(myGPIO6, myGPIO6_XINT);           // GPIO6 → XINT4
    GPIO_enableInterrupt(myGPIO6_XINT);
}

// ======================= INTERRUPT ========================
void Keys_INTERRUPT_init(void)
{
    // 注册 ISR
    Interrupt_register(INT_myGPIO0_XINT, &INT_myGPIO0_XINT_ISR);
    Interrupt_register(INT_myGPIO1_XINT, &INT_myGPIO1_XINT_ISR);
    Interrupt_register(INT_myGPIO5_XINT, &INT_myGPIO5_XINT_ISR);
    Interrupt_register(INT_myGPIO6_XINT, &INT_myGPIO6_XINT_ISR);

    // 使能 PIE 的 XINT 入口
    Interrupt_enable(INT_myGPIO0_XINT);
    Interrupt_enable(INT_myGPIO1_XINT);
    Interrupt_enable(INT_myGPIO5_XINT);
    Interrupt_enable(INT_myGPIO6_XINT);

    // 开全局中断
    EINT;
    ERTM;
}

// ======================= ISR ==============================
__interrupt void INT_myGPIO0_XINT_ISR(void)
{
    keys_scan_request = true; // 有键事件，提示尽快扫描
    // TODO: 你的按键0处理逻辑
    Interrupt_clearACKGroup(INT_myGPIO0_XINT_INTERRUPT_ACK_GROUP); // Group1
}

__interrupt void INT_myGPIO1_XINT_ISR(void)
{
    keys_scan_request = true; // 有键事件，提示尽快扫描
    // TODO: 你的按键1处理逻辑
    Interrupt_clearACKGroup(INT_myGPIO1_XINT_INTERRUPT_ACK_GROUP); // Group1
}

__interrupt void INT_myGPIO5_XINT_ISR(void)
{
    keys_scan_request = true; // 有键事件，提示尽快扫描
    // TODO: 你的按键2处理逻辑
    Interrupt_clearACKGroup(INT_myGPIO5_XINT_INTERRUPT_ACK_GROUP); // Group12
}

__interrupt void INT_myGPIO6_XINT_ISR(void)
{
    keys_scan_request = true; // 有键事件，提示尽快扫描
    // TODO: 你的按键3处理逻辑
    Interrupt_clearACKGroup(INT_myGPIO6_XINT_INTERRUPT_ACK_GROUP); // Group12
}
