#include "Uart.h"
void mySCI_init()
{
    EALLOW;

    SCI_PinMux_init();
    SCI_init();

    EDIS;
}

//*****************************************************************************
//
// PINMUX Configurations
//
//*****************************************************************************
void SCI_PinMux_init()
{
    //
    // PinMux for modules assigned to CPU1
    //

    //
    // SCIA -> mySCI0 Pinmux
    //
    GPIO_setPinConfig(mySCI0_SCIRX_PIN_CONFIG);
    GPIO_setPadConfig(mySCI0_SCIRX_GPIO, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(mySCI0_SCIRX_GPIO, GPIO_QUAL_ASYNC);

    GPIO_setPinConfig(mySCI0_SCITX_PIN_CONFIG);
    GPIO_setPadConfig(mySCI0_SCITX_GPIO, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(mySCI0_SCITX_GPIO, GPIO_QUAL_ASYNC);


}


//*****************************************************************************
//
// SCI Configurations
//
//*****************************************************************************
void SCI_init(){
    mySCI0_init();
}

void mySCI0_init(){
    //mySCI0 initialization
    SCI_clearInterruptStatus(mySCI0_BASE, SCI_INT_RXFF | SCI_INT_TXFF | SCI_INT_FE | SCI_INT_OE | SCI_INT_PE | SCI_INT_RXERR | SCI_INT_RXRDY_BRKDT | SCI_INT_TXRDY);
    SCI_clearOverflowStatus(mySCI0_BASE);

    SCI_resetTxFIFO(mySCI0_BASE);
    SCI_resetRxFIFO(mySCI0_BASE);
    SCI_resetChannels(mySCI0_BASE);

    SCI_setConfig(mySCI0_BASE, DEVICE_LSPCLK_FREQ, mySCI0_BAUDRATE, (SCI_CONFIG_WLEN_8|SCI_CONFIG_STOP_ONE|SCI_CONFIG_PAR_NONE));
    SCI_disableLoopback(mySCI0_BASE);
    SCI_performSoftwareReset(mySCI0_BASE);
    SCI_enableFIFO(mySCI0_BASE);
    SCI_enableModule(mySCI0_BASE);

}


