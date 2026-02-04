#include "Lcd_Driver.h"


//管理LCD重要参数
//默认为竖屏
_lcd_dev lcddev;

//画笔颜色,背景颜色
uint16_t POINT_COLOR = 0x0000,BACK_COLOR = 0xFFFF;
uint16_t DeviceCode;


//***************************模拟SPI函数*********************************/

//模拟SPI写一个字节数据底层函数
void  SPIv_WriteData(uint8_t Data)
{
    unsigned char i=0;
    for(i=8;i>0;i--)
    {
        if(Data&0x80)
      LCD_SDA_SET; //输出数据
      else LCD_SDA_CLR;

      LCD_SCL_CLR;
      LCD_SCL_SET;
      Data<<=1;
    }
}
//***************************模拟SPI函数*********************************/


//******************************************************************
//函数名：  LCD_WR_REG
//功能：    向液晶屏总线写入写16位指令
//输入参数：Reg:待写入的指令值
//返回值：  无
//修改记录：无
//******************************************************************
void LCD_WR_REG(uint16_t data)
{
   //LCD_CS_CLR;
   LCD_RS_CLR;
#if USE_HARDWARE_SPI
   SPI_transmitByte(mySPI0_BASE, data);
#else
   SPIv_WriteData(data);
#endif
   //LCD_CS_SET;
}

//******************************************************************
//函数名：  LCD_WR_DATA
//功能：    向液晶屏总线写入写8位数据
//输入参数：Data:待写入的数据
//返回值：  无
//修改记录：无
//******************************************************************
void LCD_WR_DATA(uint8_t data)
{

   //LCD_CS_CLR;
   LCD_RS_SET;
#if USE_HARDWARE_SPI
   SPI_transmitByte(mySPI0_BASE, data);
#else
   SPIv_WriteData(data);
#endif
   //LCD_CS_SET;

}

//功能：    8位总线下如何写入一个16位数据
void LCD_WR_DATA_16Bit(uint16_t data)
{
   //LCD_CS_CLR;
   LCD_RS_SET;
#if USE_HARDWARE_SPI
   SPI_transmitByte(mySPI0_BASE, data>>8);
   SPI_transmitByte(mySPI0_BASE, data);
#else
   SPIv_WriteData(data>>8);
   SPIv_WriteData(data);
#endif
   //LCD_CS_SET;
}

//功能：    写寄存器数据
void Lcd_WriteReg(uint16_t LCD_Reg, uint16_t LCD_RegValue)
{
    LCD_WR_REG(LCD_Reg);
    LCD_WR_DATA(LCD_RegValue);
}

//******************************************************************
//函数名：  LCD_WriteRAM_Prepare
//作者：    xiao冯@全动电子
//日期：    2013-02-22
//功能：    开始写GRAM
//          在给液晶屏传送RGB数据前，应该发送写GRAM指令
//输入参数：无
//返回值：  无
//修改记录：无
//******************************************************************
void LCD_WriteRAM_Prepare(void)
{
    LCD_WR_REG(lcddev.wramcmd);
}

//******************************************************************
//函数名：  LCD_DrawPoint
//作者：    xiao冯@全动电子
//日期：    2013-02-22
//功能：    在指定位置写入一个像素点数据
//输入参数：(x,y):光标坐标
//返回值：  无
//修改记录：无
//******************************************************************
void LCD_DrawPoint(uint16_t x,uint16_t y)
{
    LCD_SetCursor(x,y);//设置光标位置
    LCD_WR_DATA_16Bit(POINT_COLOR);
}

void LCD_Fast_DrawPoint(uint16_t x,uint16_t y,uint16_t POINT_COLOR)
{
    LCD_SetCursor(x,y);//设置光标位置
    LCD_WR_DATA_16Bit(POINT_COLOR);
}

//******************************************************************
//函数名：  LCD_Reset
//作者：    xiao冯@全动电子
//日期：    2013-02-22
//功能：    LCD复位函数，液晶初始化前要调用此函数
//输入参数：无
//返回值：  无
//修改记录：无
//******************************************************************
void LCD_RESET(void)
{
    LCD_RST_CLR;
    DEVICE_DELAY_US(10000);
    LCD_RST_SET;
    DEVICE_DELAY_US(5000);
}

//LCD Init For 1.44Inch LCD Panel with ST7735S.
void LCD_Init(void)
{
    //LCD_RESET(); //Һ������λ//接到单片机XSRN复位信号后就不需要这一句

    //************* Start Initial Sequence **********//
    LCD_WR_REG(0x11);//Sleep exit
    DEVICE_DELAY_US(120000);
    //ST7735R Frame Rate
    LCD_WR_REG(0xB1);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x3C);

    LCD_WR_REG(0xB2);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x3C);

    LCD_WR_REG(0xB3);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x3C);
    LCD_WR_DATA(0x3C);

    LCD_WR_REG(0xB4); //Column inversion
    LCD_WR_DATA(0x03);

    //ST7735R Power Sequence
    LCD_WR_REG(0xC0);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x0E);
    LCD_WR_DATA(0x04);
    LCD_WR_REG(0xC1);
    LCD_WR_DATA(0xC0);

    LCD_WR_REG(0xC2);
    LCD_WR_DATA(0x0D);
    LCD_WR_DATA(0x00);

    LCD_WR_REG(0xC3);
    LCD_WR_DATA(0x8D);
    LCD_WR_DATA(0x2A);
    LCD_WR_REG(0xC4);
    LCD_WR_DATA(0x8D);
    LCD_WR_DATA(0xEE);

    LCD_WR_REG(0xC4); //VCOM
    LCD_WR_DATA(0x8D);
    LCD_WR_DATA(0xEE);
    LCD_WR_REG(0xC5); //VCOM
    LCD_WR_DATA(0x04);

    LCD_WR_REG(0x36); //MX, MY, RGB mode
    LCD_WR_DATA(0xC8);

    LCD_WR_REG(0x3a);
    LCD_WR_DATA(0x05);

    //ST7735R Gamma Sequence
    LCD_WR_REG(0xe0);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x1A);
    LCD_WR_DATA(0x0B);
    LCD_WR_DATA(0x15);
    LCD_WR_DATA(0x3D);
    LCD_WR_DATA(0x38);
    LCD_WR_DATA(0x2E);
    LCD_WR_DATA(0x30);
    LCD_WR_DATA(0x2D);
    LCD_WR_DATA(0x28);
    LCD_WR_DATA(0x30);
    LCD_WR_DATA(0x3B);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x01);
    LCD_WR_DATA(0x02);
    LCD_WR_DATA(0x10);

    LCD_WR_REG(0xe1);
    LCD_WR_DATA(0x05);
    LCD_WR_DATA(0x1A);
    LCD_WR_DATA(0x0B);
    LCD_WR_DATA(0x15);
    LCD_WR_DATA(0x36);
    LCD_WR_DATA(0x2E);
    LCD_WR_DATA(0x28);
    LCD_WR_DATA(0x2B);
    LCD_WR_DATA(0x2B);
    LCD_WR_DATA(0x28);
    LCD_WR_DATA(0x30);
    LCD_WR_DATA(0x3B);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x01);
    LCD_WR_DATA(0x02);
    LCD_WR_DATA(0x10);

    LCD_WR_REG(0x2a);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x18);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x67);

    LCD_WR_REG(0x2b);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x00);
    LCD_WR_DATA(0x9f);

    LCD_WR_REG(0x2c);
    LCD_WR_REG(0x29);//Display on

    LCD_SetParam();//����LCD����
//    LCD_LED_SET;//��������
    LCD_Clear(WHITE);
}

//******************************************************************
void LCD_Clear(uint16_t Color)
{
    uint16_t i,j;
    LCD_SetWindows(0,0,lcddev.width-1,lcddev.height-1);
    for(i=0;i<lcddev.width;i++)
    {
        for(j=0;j<lcddev.height;j++)
        LCD_WR_DATA_16Bit(Color);   //写入数据
    }
}

/*************************************************
函数名：LCD_SetWindows
功能：设置lcd显示窗口，在此区域写点数据自动换行
入口参数：xy起点和终点
返回值：无
*************************************************/
void LCD_SetWindows(uint16_t xStar, uint16_t yStar,uint16_t xEnd,uint16_t yEnd)
{

#if USE_HORIZONTAL==1   //使用横屏
    xStar += COL_OFFSET;
    xEnd  += COL_OFFSET;
    yStar += ROW_OFFSET;
    yEnd  += ROW_OFFSET;
    LCD_WR_REG(lcddev.setxcmd);
    LCD_WR_DATA(xStar>>8);
    LCD_WR_DATA(0x00FF&xStar);
    LCD_WR_DATA(xEnd>>8);
    LCD_WR_DATA(0x00FF&xEnd);

    LCD_WR_REG(lcddev.setycmd);
    LCD_WR_DATA(yStar>>8);
    LCD_WR_DATA(0x00FF&yStar);
    LCD_WR_DATA(yEnd>>8);
    LCD_WR_DATA(0x00FF&yEnd);

#else
    yStar += COL_OFFSET;
    yEnd  += COL_OFFSET;
    xStar += ROW_OFFSET;
    xEnd  += ROW_OFFSET;
    LCD_WR_REG(lcddev.setxcmd);
    LCD_WR_DATA(xStar>>8);
    LCD_WR_DATA(0x00FF&xStar);
    LCD_WR_DATA(xEnd>>8);
    LCD_WR_DATA(0x00FF&xEnd);

    LCD_WR_REG(lcddev.setycmd);
    LCD_WR_DATA(yStar>>8);
    LCD_WR_DATA(0x00FF&yStar);
    LCD_WR_DATA(yEnd>>8);
    LCD_WR_DATA(0x00FF&yEnd);
#endif
    LCD_WriteRAM_Prepare(); //开始写入GRAM
}

/*************************************************
函数名：LCD_SetCursor
功能：设置光标位置
入口参数：xy坐标
返回值：无
*************************************************/
void LCD_SetCursor(uint16_t Xpos, uint16_t Ypos)
{
    LCD_SetWindows(Xpos,Ypos,Xpos,Ypos);
}

//设置LCD参数
//方便进行横竖屏模式切换
void LCD_SetParam(void)
{
    lcddev.wramcmd=0x2C;//SPI内存写入命令
#ifdef LCD_096_size  //使用ILI3941
    lcddev.dir=1;//横屏
    lcddev.width=160;
    lcddev.height=80;
    lcddev.setxcmd=0x2A;//列地址设置
    lcddev.setycmd=0x2B;//行地址设置
    Lcd_WriteReg(0x36,0x68);//0xA8/0x68 沿y轴翻转


#else//使用ST7735S驱动
    lcddev.dir=0;//竖屏
    lcddev.width=80;
    lcddev.height=160;
    lcddev.setxcmd=0x2A;
    lcddev.setycmd=0x2B;
    Lcd_WriteReg(0x36,0xC8);
#endif
}
