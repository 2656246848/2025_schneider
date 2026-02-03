#ifndef KEY_H
#define KEY_H

//
// Included Files
//

#include "main.h"

// ======================= PinMux Configurations =======================
// 这里显式将对应引脚设成 GPIO 功能
#define myGPIO0_GPIO_PIN_CONFIG  GPIO_0_GPIO0
#define myGPIO1_GPIO_PIN_CONFIG  GPIO_1_GPIO1
#define myGPIO5_GPIO_PIN_CONFIG  GPIO_5_GPIO5
#define myGPIO6_GPIO_PIN_CONFIG  GPIO_6_GPIO6

// ---- 你的四个按键GPIO号（沿用你工程里的定义）----
#define KEY3   myGPIO0   // 0
#define KEY4   myGPIO1   // 1
#define KEY1   myGPIO6   // 5
#define KEY2   myGPIO5   // 6

// ======================= GPIO Definitions ============================
#define myGPIO0   0U
#define myGPIO1   1U
#define myGPIO5   5U
#define myGPIO6   6U

void myGPIO0_init(void);
void myGPIO1_init(void);
void myGPIO5_init(void);
void myGPIO6_init(void);

// ======================= INPUTXBAR Configurations ====================
// 保留以兼容原结构；此示例中不需要手动设置，因为 GPIO_setInterruptPin 会配置 X-BAR
void myINPUTXBARINPUT0_init(void);
void myINPUTXBARINPUT1_init(void);
void myINPUTXBARINPUT2_init(void);
void myINPUTXBARINPUT3_init(void);

// ======================= INTERRUPT Configurations ====================
// XINT1..4 的向量与 ACK 组
#define INT_myGPIO0_XINT                 INT_XINT1
#define INT_myGPIO0_XINT_INTERRUPT_ACK_GROUP   INTERRUPT_ACK_GROUP1

#define INT_myGPIO1_XINT                 INT_XINT2
#define INT_myGPIO1_XINT_INTERRUPT_ACK_GROUP   INTERRUPT_ACK_GROUP1

#define INT_myGPIO5_XINT                 INT_XINT3
#define INT_myGPIO5_XINT_INTERRUPT_ACK_GROUP   INTERRUPT_ACK_GROUP12

#define INT_myGPIO6_XINT                 INT_XINT4
#define INT_myGPIO6_XINT_INTERRUPT_ACK_GROUP   INTERRUPT_ACK_GROUP12

__interrupt void INT_myGPIO0_XINT_ISR(void);
__interrupt void INT_myGPIO1_XINT_ISR(void);
__interrupt void INT_myGPIO5_XINT_ISR(void);
__interrupt void INT_myGPIO6_XINT_ISR(void);

// ======================= XINT Configurations =========================
// 使用 GPIO 封装的外部中断 API（无需 xint.h）
#define myGPIO0_XINT        GPIO_INT_XINT1
#define myGPIO1_XINT        GPIO_INT_XINT2
#define myGPIO5_XINT        GPIO_INT_XINT3
#define myGPIO6_XINT        GPIO_INT_XINT4

#define myGPIO_XINT_TYPE    GPIO_INT_TYPE_FALLING_EDGE

void myGPIO0_XINT_init(void);
void myGPIO1_XINT_init(void);
void myGPIO5_XINT_init(void);
void myGPIO6_XINT_init(void);

// ======================= Board init 集合 =============================
void Keys_init(void);
void Keys_PinMux_init(void);
void Keys_INPUTXBAR_init(void);
void Keys_GPIO_init(void);
void Keys_XINT_init(void);
void Keys_INTERRUPT_init(void);

// 供 ISR 设置的事件标志（volatile）
extern volatile bool keys_scan_request;

#ifdef __cplusplus
}
#endif


#endif
