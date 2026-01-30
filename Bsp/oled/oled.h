#ifndef OLED_H_
#define OLED_H_

#include "main.h"
#include "Oled_font.h"


//--------------------硬件IIC需要
//#define HardWare_IIC
// I2C 基地址，使用I2CA
#define OLED_IIC_BASE      I2CA_BASE
// SSD1306 默认 I2C 地址（0x3C 或 0x3D）
#define OLED_IIC_ADDR      0x3C
//--------------------硬件IIC需要

#define OLED_MODE 0
#define SIZE 8
#define XLevelL     0x00
#define XLevelH     0x10
#define Max_Column  128
#define Max_Row     64
#define Brightness  0xFF
#define X_WIDTH     128
#define Y_WIDTH     64
#define u32 Uint32
//-----------------OLED IIC端口定义----------------

#define OLED_SCLK_Clr() GpioDataRegs.GPACLEAR.bit.GPIO1=1;
#define OLED_SCLK_Set() GpioDataRegs.GPASET.bit.GPIO1=1;

#define OLED_SDIN_Clr() GpioDataRegs.GPACLEAR.bit.GPIO0=1;
#define OLED_SDIN_Set() GpioDataRegs.GPASET.bit.GPIO0=1;


#define OLED_CMD  0 //写命令
#define OLED_DATA 1 //写数据


//OLED控制用函数
//void OLED_WR_Byte(unsigned dat,unsigned cmd);
//void OLED_Display_On(void);
//void OLED_Display_Off(void);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_Fill(uint8_t x1,uint8_t y1,uint8_t x2,uint8_t y2,uint8_t dot);
void OLED_On(void);
void OLED_ShowChar(uint8_t x,uint8_t y,uint8_t chr,uint8_t Char_Size);
////void OLED_ShowNum(Uint8 x,Uint8 y,u32 num,Uint8 len,Uint8 size);
void OLED_ShowNum(uint8_t x,uint8_t y,float num,uint8_t len,uint8_t lot,uint8_t size2);
void OLED_ShowString(uint8_t x,uint8_t y, uint8_t *p,uint8_t Char_Size);
void OLED_Set_Pos(unsigned char x, unsigned char y);
void OLED_DisShowCHinese(uint8_t x,uint8_t y,uint8_t no);
////void OLED_DrawBMP(unsigned char x0, unsigned char y0,unsigned char x1, unsigned char y1,unsigned char BMP[]);
////void fill_picture(unsigned char fill_Data);
//void IIC_Start();
//void IIC_Stop();
//void Write_IIC_Command(unsigned char IIC_Command);
//void Write_IIC_Data(unsigned char IIC_Data);
//void Write_IIC_Byte(unsigned char IIC_Byte);
//
//void IIC_Wait_Ack();

#endif /* OLED_H_ */
