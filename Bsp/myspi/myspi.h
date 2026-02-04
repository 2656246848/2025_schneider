#ifndef __MYSPI_H__
#define __MYSPI_H__

#ifdef __cplusplus
extern "C" {
#endif


#include "driverlib.h"
#include "device.h"

//*****************************************************************************
//
// PinMux Configurations
//
//*****************************************************************************

//
// SPIB -> mySPI0 Pinmux 主机硬件spi引脚 PICO/CLK,LCD的硬件SPI用两个脚即可：CLK和PICO
// SPIB_PICO - 已修改
//
#define GPIO_PIN_SPIB_PICO 7
#define mySPI0_SPIPICO_GPIO 7
#define mySPI0_SPIPICO_PIN_CONFIG GPIO_7_SPIB_SIMO
#define SPI_SIMO 7
//
// SPIB_CLK -已修改
//
#define GPIO_PIN_SPIB_CLK 4
#define mySPI0_SPICLK_GPIO 4
#define mySPI0_SPICLK_PIN_CONFIG GPIO_4_SPIB_CLK
#define SPI_CLK 4
//

//其它引脚 DC(GPIO16,原MISO引脚)、CS(GPIO33,原STE引脚)、VCC、GND、RES-复位   省略(BLK-背光)
#define ST7735S_DC 16
#define myGPIO16 16


#define ST7735S_RST 33
#define myGPIO33 33
//
//*****************************************************************************
//
// SPI Configurations
//
//*****************************************************************************
#define mySPI0_BASE SPIB_BASE
//#define mySPI0_BITRATE 18000000
#define mySPI0_BITRATE 8000000
#define mySPI0_DATAWIDTH 16
void mySPI0_init();

//*****************************************************************************
//
// Board Configurations
//
//*****************************************************************************
void    MySPI_init();
void    SPI_init();
void    SPI_PinMux_init();

//*****************************************************************************
//
// Mark the end of the C bindings section for C++ compilers.
//
//*****************************************************************************
#ifdef __cplusplus
}
#endif

#endif  // end of BOARD_H definition

