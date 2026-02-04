#include "ui.h"
#include "myspi.h"
#include "Lcd_Driver.h"
#include "GUI.h"
#include "myfilter.h"
#include "mypwm.h"

uint8_t lcd_refresh_step = 0;//lcd状态更新步数，分布更新减少刷新时间


uint8_t selected_param = 0; // 当前选中的参数 0: x1, 1: y1, 2: x2, 3: y2
uint8_t selected_digit = 0; // 当前选中的位 0: 个位, 1: 十位, 2: 百位

volatile bool cursor_F = false;//光标闪烁标志
uint16_t cousor_time = 0;

/*初始化设置：*/
//四个按键 上，下，

//UI 初始化
void UI_Init(void)
{
    LCD_Init();
    LCD_ShowString(0,0,12,"V:",0);
    LCD_ShowString(0,1*dH,12,"I1:",0);
    LCD_ShowString(0,2*dH,12,"I2:",0);
    Show_Str(50, 2*dH, CYAN,BLUE, "Io:",12,0);
    LCD_ShowString(0,3*dH,12,"D:",0);
    LCD_ShowString(0,4*dH,12,"Fs:",0);
    Show_Str(0, 5*dH, BLUE,WHITE, "N0. /",12,0);
    Show_Str(36, 5*dH, BLUE,WHITE, "R-",12,0);
    Show_Str(80, 5*dH, GRAYBLUE,WHITE, "SV:",12,0);//目标电压
    Show_Str(105, 20, RED,WHITE, "   ->   ",12,0);
    Lcd_Update_Uset(&MySys);
    Show_Str(101, 0, BROWN,WHITE, "N1",16,0);
    if(MySys.Operation_MODE == false){
            Show_Str(120, 0, CYAN,BLUE, "ALONE",16,0);}
    else {Show_Str(120, 0, CYAN,RED, "PARAL",16,0);}
    LCD_DrawLine(97,0,97,5*dH);
    UI_show_cursor(0,0);
}

//系统状态更新
void UI_State_Show(uint8_t lcd_step)
{
    switch (lcd_step)
    {
    case 0:
        LCD_ShowFloatNum_test(17, 0, MySys.V1, 1, 12);
        LCD_ShowFloatNum_test(50+5, 0, MySys.V2, 1, 12);
        break;

    case 1:
        LCD_ShowFloatNum_test(17,1*dH, MySys.I1_1, 2, 12);
        LCD_ShowFloatNum_test(50,1*dH,MySys.I1_2,2,12);
        break;

    case 2:
        LCD_ShowFloatNum_test(17, 2*dH, MySys.I2, 2, 12);
        LCD_ShowFloatNum_test(69, 2*dH, MySys.I1_1+MySys.I1_2, 2, 12);//Io
        //LCD_ShowFloatNum_test(50, 2*dH, real_adc_value[2], 2, 12);//test代码
        break;

    case 3:
        LCD_ShowFloatNum_test(17, 3*dH, MySys.D_real, 2, 12); // D
        LCD_ShowFloatNum_test(50, 3*dH, MySys.D2_real, 2, 12);
        break;

    case 4:
        LCD_ShowNum(17, 4*dH, MySys.cal_fs, 6, 12);
        //LCD_ShowFloatNum_test(34, 4*dH, MySys.cal_Leq * 1e6, 3, 12); // Leq
        //LCD_ShowFloatNum_test(50, 5*dH, MySys.I1_2+MySys.I1_1, 3, 12);
        if(MySys.ON_LOAR_FLAG)
        {
           Show_Str(50, 5*dH, DARKBLUE,WHITE, "ON ",12,0);
        }
        else
        {
            Show_Str(50, 5*dH, DARKBLUE,WHITE, "OFF",12,0);
        }
        break;
    case 5:

        LCD_ShowNum(95, 5*dH, (uint16_t)Vo_pid.sv,3, 12);
        LCD_ShowFloatNum_test(130, 5*dH, Vo_pid.sv_droop,1, 12);
        break;
    case 6:
        LCD_ShowFloatNum_test(130, 4*dH, MySys.I_rx,2, 12);
       // LCD_ShowNum(100,3*dH, MySys.t_dead,3, 12);
       // LCD_ShowNum(100, 4*dH,ap[4], 4, 12);//test代码
        //LCD_ShowFloatNum_test(100, 4*dH, MySys.Cal_P,1, 12);
        break;
    default:
        lcd_refresh_step = 0;
        break;
    }
    lcd_refresh_step++;
    if (lcd_refresh_step > 6)
        lcd_refresh_step = 0;
}

void UI_OFF_cursor(uint8_t selected_param,uint8_t selected_digit)//传入参数序号，和位号
{
    uint16_t i = 0;//轮询表
    for (i = 0; i < (sizeof(p_x_y)/sizeof(p_x_y[0])); ++i)
    {
        if (selected_param == p_x_y[i].param && selected_digit == p_x_y[i].digit)
        {
            //更新x1，y1坐标
            LCD_Fill(p_x_y[i].sx,p_x_y[i].sy,p_x_y[i].sx2,p_x_y[i].sy2,WHITE);
        }
    }
}

void UI_show_cursor(uint8_t selected_param,uint8_t selected_digit)//传入参数序号，和位号
{
    uint16_t i = 0;//轮询表
    for (i = 0; i < (sizeof(p_x_y)/sizeof(p_x_y[0])); ++i)
    {
        if (selected_param == p_x_y[i].param && selected_digit == p_x_y[i].digit)
        {
            //更新x1，y1坐标
            LCD_Fill(p_x_y[i].sx,p_x_y[i].sy,p_x_y[i].sx2,p_x_y[i].sy2,cousor_color);
        }
    }
}

void UI_cursor_twink()//光标闪烁
{
    uint16_t i = 0;//轮询表
    for (i = 0; i < (sizeof(p_x_y)/sizeof(p_x_y[0])); ++i)
    {
        if (selected_param == p_x_y[i].param && selected_digit == p_x_y[i].digit)//更新x1，y1坐标
        {

            cousor_time++;
            if(cursor_F)
            {
                if(cousor_time>=cousor_time_set){
                    cursor_F = false;
                    cousor_time = 0;
                    LCD_Fill(p_x_y[i].sx,p_x_y[i].sy,p_x_y[i].sx2,p_x_y[i].sy2,WHITE);//关光标
                }
            }
            else
            {
                if(cousor_time>=cousor_time_set){
                    cursor_F = true;
                    cousor_time = 0;
                    LCD_Fill(p_x_y[i].sx,p_x_y[i].sy,p_x_y[i].sx2,p_x_y[i].sy2,cousor_color);//开光标
                }
            }
        }
    }
}

void Operation_MODE_Change(void)
{
    MySys.Operation_MODE = !MySys.Operation_MODE;
    if(MySys.Operation_MODE == false){
            Show_Str(120, 0, CYAN,BLUE, "ALONE",16,0);}
    else {Show_Str(120, 0, CYAN,RED, "PARAL",16,0);}
}

float32_t Update_parameter_Value_Ret(float32_t parameter, bool add)//调试完后可以根据测试要求按档位调，不必调个十百位太慢了
{
    if(add)
    {
        if (fabsf(parameter - 75)<3)return 150.0f;

        else if(fabsf(parameter - 150)<3)return 240.0f;

        else if(fabsf(parameter - 240)<3)return 400.0f;

        else if(fabsf(parameter - 400)<3)return 75.0f;
    }
    else
    {
        if (fabsf(parameter - 75)<3)return 400.0f;

       else if(fabsf(parameter - 150)<3)return 75.0f;

       else if(fabsf(parameter - 240)<3)return 150.0f;

       else if(fabsf(parameter - 400)<3)return 240.0f;

    }
    return 75.0f;
}

//更新电压设置值
void Lcd_Update_Uset(SysState*p)
{
    LCD_ShowNum(100,20, (uint16_t)p->UI_SET,3, 12);
    LCD_ShowNum(140,20, (uint16_t)p->UO_SET,3, 12);
    //更新死区、zvs电流
    //lookup_tdead_Izvs_tol(MySys.UI_SET, MySys.UO_SET);
    SetDeadParam(MySys.UI_SET, MySys.UO_SET,0.0f);
    //更新死区设置
    Epwm_Deadtime_Update(MySys.t_dead,MySys.t_dead);
    //更新任务指针
    if(p->UI_SET>p->UO_SET)
    {
        Alpha_State_Ptr = &ProcessStateMachine;
        p->Mode = 1;//buck模式
        p->Fs = 1.5e5;
        p->cal_fs=p->Fs;
        p->V_init = p->UO_SET/4;
        //PID重置
        PID_W_Init(&Vo_pid,&pidParams1,p->UO_SET);//PID参数初始化,设定输出电压
    }
    else if(p->UI_SET<=p->UO_SET)//boost模式
    {
        Alpha_State_Ptr = &Boost_ProcessStateMachine;
        p->Mode = 0;
        p->Fs = 1.5e5;//初始150K开关频率
        p->cal_fs=p->Fs;
        p->V_init = p->UI_SET*1.12f;
        PID_W_Init(&Vo_pid,&pidParams2,p->UO_SET);//PID参数初始化,设定输出电压
    }
    p->D_Vo=(p->UO_SET-p->V_init)/(int)(p->software_hold_T);
}


uint16_t k1,k2,k3,k4,k1_2,k3_4=0;

//声明
__attribute__((weak)) void Keys_onMaskChange(uint16_t newMask, uint16_t oldMask);
__attribute__((weak)) void Keys_onCombo(uint16_t stableMask);

// 去抖/状态机
typedef struct {
    uint16_t stableMask;        // 稳定的按下位图（1=按下）
    uint16_t lastRawMask;       // 上一拍原始位图
    uint16_t cnt[4];            // 每个键的“变化计数器”
} KeysDebounce_t;

static KeysDebounce_t gKD = {0};

static inline uint16_t bitcount4(uint16_t x)
{
    // 只用到低4位，快速统计置位数
    x = (x & 0xF);
    x = (x & 0x5) + ((x >> 1) & 0x5);
    x = (x & 0x3) + ((x >> 2) & 0x3);
    return x;
}

void Keys_scanService(void)
{
    // 1) 读取原始按键（主动低→按下=1）
    uint16_t raw = Keys_readRawMask();

    // 2) 去抖：逐键比较 raw 与 stable，不一致则计数，一致则清零；
    //    计数达到 KEYS_DEBOUNCE_TICKS 时更新 stable
    uint16_t oldStable = gKD.stableMask;
    uint16_t newStable = oldStable;

    // 四个键的位顺序：bit0=GPIO0, bit1=GPIO1, bit2=GPIO5, bit3=GPIO6
    const uint16_t maskArr[4] = { (1u<<0), (1u<<1), (1u<<2), (1u<<3) };
    uint16_t i = 0;
    for (i = 0; i < 4; i++)
    {
        uint16_t want = (raw & maskArr[i]) ? 1u : 0u;           // 当前读到的状态
        uint16_t have = (oldStable & maskArr[i]) ? 1u : 0u;     // 当前稳定状态

        if (want != have) {
            if (++gKD.cnt[i] >= KEYS_DEBOUNCE_TICKS) {
                // 达到去抖阈值，更新稳定状态位
                gKD.cnt[i] = 0;
                if (want) newStable |=  maskArr[i];
                else      newStable &= ~maskArr[i];
            }
        } else {
            gKD.cnt[i] = 0;  // 一致就清零计数器
        }
    }

    // 3) 如果稳定状态发生变化，回调通知（含组合键判定）
    if (newStable != oldStable)
    {
        gKD.stableMask = newStable;
        Keys_onMaskChange(newStable, oldStable);
        Keys_onCombo(newStable);
    }

    // 4) 记录上一拍原始值（可用于需要原始边沿的扩展）
    gKD.lastRawMask = raw;
}

// 稳定状态变化时的回调（可在此做单键按下/松开事件）
__attribute__((weak)) void Keys_onMaskChange(uint16_t newMask, uint16_t oldMask)
{
    // 示例：单键按下/松开事件
    uint16_t changed = newMask ^ oldMask;
    if (changed & (1u<<0)) { if (newMask & (1u<<0)) {/*k1按下*/}
        else {/*k1松开*/k1++;
                UI_OFF_cursor(selected_param,selected_digit);//更新光标
                if((selected_param)==(param_num-1)) (selected_param=0); else(selected_param++);//参数选择
                UI_show_cursor(selected_param,selected_digit);//更新光标
        } }
    if (changed & (1u<<1)) { if (newMask & (1u<<1)) {/*k2按下*/}
        else {/*k2松开*/k2++;
                UI_OFF_cursor(selected_param,selected_digit);//更新光标
                if((selected_digit)==2) (selected_digit=0); else(selected_digit++);//位选择
                UI_show_cursor(selected_param,selected_digit);//更新光标
        } }
    if (changed & (1u<<2)) { if (newMask & (1u<<2)) {/*k3按下*/}
        else {/*k3松开*/k3++;
                switch(selected_param) {
                    case 0://切换单机/并机模式
                        Operation_MODE_Change();
                        break;
                    case 1://修改Uin_set
                        MySys.UI_SET = Update_parameter_Value_Ret(MySys.UI_SET,1);
                        Lcd_Update_Uset(&MySys);
                        break;
                    case 2://修改Uo_set
                        MySys.UO_SET = Update_parameter_Value_Ret(MySys.UO_SET,1);
                        Lcd_Update_Uset(&MySys);
                        break;
                }
    } }
    if (changed & (1u<<3)) { if (newMask & (1u<<3)) {/*k4按下*/}
        else {/*k4松开*/k4++;
                switch(selected_param) {
                    case 0://切换单机/并机模式
                        Operation_MODE_Change();
                        break;
                    case 1://修改Uin_set
                        MySys.UI_SET = Update_parameter_Value_Ret(MySys.UI_SET,0);
                        Lcd_Update_Uset(&MySys);
                        break;
                    case 2://修改Uo_set
                        MySys.UO_SET = Update_parameter_Value_Ret(MySys.UO_SET,0);
                        Lcd_Update_Uset(&MySys);
                        break;
                }
    } }
}

// 在稳定状态上检查组合键（示例：两键同时按）
__attribute__((weak)) void Keys_onCombo(uint16_t stableMask)
{
    // 示例1：只关心固定的两键组合
    if ( (stableMask & ((1u<<0)|(1u<<1))) == ((1u<<0)|(1u<<1)) )
    {
        // k1、k2 同时按下
        k1_2++;
    }
    if ( (stableMask & ((1u<<2)|(1u<<3))) == ((1u<<2)|(1u<<3)) )
    {
        // k3、k4 同时按下
        k3_4++;
        MySys.LOCK = true;
    }

    // 示例2：任意“两键同时按”
    if (bitcount4(stableMask) == 2)
    {
        // 有任意两键被稳定按下
    }

    // 示例3：更多组合自己扩展
}
