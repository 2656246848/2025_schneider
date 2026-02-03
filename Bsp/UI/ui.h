#ifndef __UI_H__
#define __UI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "key.h"
#include "task.h"

#define  W_12 12 //12size字体的宽度
#define  H_12 12 //12size字体的长度
#define  dH  (H_12+1)

//初始光标位置
//长方形光标
// 参数定义
#define x1_default 120
#define y1_default 17
#define x2_default  160
#define y2_default  (y1_default+5)

#define param_num   3
#define cousor_time_set 100//光标闪烁频率，越大频率越慢
#define cousor_color BLACK

extern uint8_t lcd_refresh_step;

void UI_Init(void);
void UI_State_Show(uint8_t lcd_step);
//void Lcd_Update_Uset(SysState*p);
void UI_show_cursor();
void UI_cursor_twink();
void Operation_MODE_Change(void);

//光标位置查询表
typedef struct {
    uint8_t param;        // 参数号
    uint8_t digit;       // 位号(个/十/百)
    uint16_t sx; // 光标x坐标
    uint16_t sy; // 光标y坐标
    uint16_t sx2; // 光标x坐标
    uint16_t sy2; // 光标y坐标

} cursor_p;
//查表初始化
static const cursor_p p_x_y[] = {
    /*参数一*/
    {0, 0, x1_default,y1_default, x2_default,y2_default},
    {0, 1, x1_default,y1_default, x2_default,y2_default},
    {0, 2, x1_default,y1_default, x2_default,y2_default},

    /*参数二：输入电压*/
    {1, 2, 98,y1_default+14,108,y1_default+17},    //百位
    {1, 1, 98+8,y1_default+14,108+8,y1_default+17},   //十位
    {1, 0, 98+16,y1_default+14,108+16,y1_default+17},    //个位

    /*参数三：输入电压*/
    {2, 2, 138,y1_default+14,148,y1_default+17},    //百位
    {2, 1, 138+8,y1_default+14,148+8,y1_default+17},   //十位
    {2, 0, 138+16,y1_default+14,148+16,y1_default+17},    //个位

    // 后续加规则只需在此处追加
};


/*按键部分*/
// 主动低：按下=0，未按=1
static inline uint16_t KEY_READ(uint32_t gpio) { return (GPIO_readPin(gpio)==0u); }

// ---- 扫描周期与去抖参数（可按需调整）----
#define KEYS_SCAN_PERIOD_US   (1000U)  // 1ms 扫描一次
#define KEYS_DEBOUNCE_TICKS   (5U)     // 连续5次(≈5ms)一致才算稳定


// 工具：把4个键读成bitmask（按下=1）
static inline uint16_t Keys_readRawMask(void)
{
    uint16_t m = 0;
    if (KEY_READ(KEY1)) m |= (1u<<0);
    if (KEY_READ(KEY2)) m |= (1u<<1);
    if (KEY_READ(KEY3)) m |= (1u<<2);
    if (KEY_READ(KEY4)) m |= (1u<<3);
    return m;
}

void Keys_scanService(void);



#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */
