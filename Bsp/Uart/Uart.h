#ifndef UART_H
#define UART_H



//
// Included Files
//

#include "main.h"

//*****************************************************************************
//
// PinMux Configurations
//
//*****************************************************************************

//
// SCIA -> mySCI0 Pinmux
//
//
// SCIA_RX - GPIO Settings
//
#define GPIO_PIN_SCIA_RX 35
#define mySCI0_SCIRX_GPIO 35
#define mySCI0_SCIRX_PIN_CONFIG GPIO_35_SCIA_RX
//
// SCIA_TX - GPIO Settings
//
#define GPIO_PIN_SCIA_TX 37
#define mySCI0_SCITX_GPIO 37
#define mySCI0_SCITX_PIN_CONFIG GPIO_37_SCIA_TX


//*****************************************************************************
//
// SCI Configurations
//
//*****************************************************************************
#define mySCI0_BASE SCIA_BASE
#define mySCI0_BAUDRATE 115200
#define mySCI0_CONFIG_WLEN SCI_CONFIG_WLEN_8
#define mySCI0_CONFIG_STOP SCI_CONFIG_STOP_ONE
#define mySCI0_CONFIG_PAR SCI_CONFIG_PAR_NONE

void mySCI0_init();

//*****************************************************************************
//
// Board Configurations
//
//*****************************************************************************
void    mySCI_init();
void    SCI_init();
void    SCI_PinMux_init();



#endif  // end of BOARD_H definition
