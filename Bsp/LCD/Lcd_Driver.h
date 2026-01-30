////  功能描述   : 1.44寸LCD 驱动ST7735S
/******************************************************************************
//本程序适用与STM32F103C8
//              GND   电源地
//              VCC   接5V或3.3v电源
//              SCL   接SPI_CLK
//              SDA   接SPI_MOSI(PICO)
//              DC    接GPIO16
//              CS    接SPI_STE
//              RES   未接
//              BLK   未接
*******************************************************************************/
//==================================如何精简到只需要3个IO=======================================//
//1.CS信号可以精简，不作SPI复用片选可将CS接地常低，节省1个IO
//2.LED背光控制信号可以接高电平3.3V背光常亮，节省1个IO
//3.RST复位信号可以接到单片机的复位端，利用系统上电复位，节省1个IO

#ifndef __LCD_DRIVER_H__
#define __LCD_DRIVER_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "myspi.h"

//LCD重要参数集
typedef struct
{
    uint16_t width;         //LCD 宽度
    uint16_t height;            //LCD 高度
    uint16_t id;                //LCD ID
    uint8_t  dir;           //横屏还是竖屏控制：0，竖屏；1，横屏。
    uint16_t     wramcmd;       //开始写gram指令
    uint16_t  setxcmd;      //设置x坐标指令
    uint16_t  setycmd;      //设置y坐标指令
}_lcd_dev;

//LCD参数
extern _lcd_dev lcddev; //管理LCD重要参数
/////////////////////////////////////用户配置区///////////////////////////////////
//支持横竖屏快速定义切换，支持8/16位模式切换
#define USE_HORIZONTAL      1   //定义是否使用横屏      0,不使用.1,使用.
#define COL_OFFSET 0
#define ROW_OFFSET 24
//使用硬件SPI 还是模拟SPI作为测试
#define USE_HARDWARE_SPI    1  //1:Enable Hardware SPI;0:USE Soft SPI

#define LCD_096_size //小屏


//画笔颜色
#define WHITE       0xFFFF
#define BLACK       0x0000
#define BLUE        0x001F
#define BRED        0XF81F
#define GRED                0XFFE0
#define GBLUE               0X07FF
#define RED         0xF800
#define MAGENTA     0xF81F
#define GREEN       0x07E0
#define CYAN        0x7FFF
#define YELLOW      0xFFE0
#define BROWN           0XBC40 //棕色
#define BRRED           0XFC07 //棕红色
#define GRAY            0X8430 //灰色
//GUI颜色
#define DARKBLUE         0X01CF //深蓝色
#define LIGHTBLUE        0X7D7C //浅蓝色
#define GRAYBLUE         0X5458 //灰蓝色

////液晶控制口置1操作语句宏定义
#define LCD_SCL_SET     GPIO_writePin(SPI_CLK, 1)
#define LCD_SDA_SET     GPIO_writePin(SPI_SIMO, 1)
//#define LCD_CS_SET      GPIO_writePin(SPI_SET, 1)
#define LCD_RS_SET      GPIO_writePin(ST7735S_DC,1)
#define LCD_RST_SET     GPIO_writePin(ST7735S_RST,1)
//#define LCD_LED_SET     __asm__("Nope");

//////液晶控制口置0操作语句宏定义
#define LCD_SCL_CLR     GPIO_writePin(SPI_CLK, 0)
#define LCD_SDA_CLR     GPIO_writePin(SPI_SIMO, 0)
//#define LCD_CS_CLR      GPIO_writePin(SPI_SET, 0)
#define LCD_RS_CLR      GPIO_writePin(ST7735S_DC,0)
#define LCD_RST_CLR     GPIO_writePin(ST7735S_RST,0)
//#define LCD_LED_CLR     __asm__("Nope");
//无背光控制


extern uint16_t BACK_COLOR, POINT_COLOR ;

void LCD_Init(void);
void LCD_DisplayOn(void);
void LCD_DisplayOff(void);
void LCD_Clear(uint16_t Color);
void LCD_SetCursor(uint16_t Xpos, uint16_t Ypos);
void LCD_DrawPoint(uint16_t x,uint16_t y);//画点
uint16_t  LCD_ReadPoint(uint16_t x,uint16_t y); //读点
void LCD_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_DrawRectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void LCD_SetWindows(uint16_t xStar, uint16_t yStar,uint16_t xEnd,uint16_t yEnd);
void LCD_DrawPoint_16Bit(uint16_t color);
uint16_t LCD_RD_DATA(void);//读取LCD数据
void Lcd_WriteReg(uint16_t LCD_Reg, uint16_t LCD_RegValue);
void LCD_WR_DATA(uint8_t data);
void LCD_WR_DATA_16Bit(uint16_t data);
uint16_t LCD_ReadReg(uint8_t LCD_Reg);
void LCD_WriteRAM_Prepare(void);
void LCD_WriteRAM(uint16_t RGB_Code);
uint16_t LCD_ReadRAM(void);
uint16_t LCD_BGR2RGB(uint16_t c);
void LCD_SetParam(void);
void LCD_Fast_DrawPoint(uint16_t x,uint16_t y,uint16_t POINT_COLOR);

#ifdef __cplusplus
}
#endif
#endif /*__ GPIO_H__ */
