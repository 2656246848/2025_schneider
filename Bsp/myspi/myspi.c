#include "myspi.h"
#include "Lcd_Driver.h"

void MySPI_init()
{
    EALLOW;
    SPI_PinMux_init();
#if USE_HARDWARE_SPI
    SPI_init();
#endif
    EDIS;
}

//*****************************************************************************
//
// PINMUX Configurations
//
//*****************************************************************************
void SPI_PinMux_init()
{
    //
    // PinMux for modules assigned to CPU1
    //

#if USE_HARDWARE_SPI
    //
    // SPIB -> mySPI0 Pinmux
    //
    GPIO_setPinConfig(mySPI0_SPIPICO_PIN_CONFIG);
    GPIO_setPadConfig(mySPI0_SPIPICO_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(mySPI0_SPIPICO_GPIO, GPIO_QUAL_ASYNC);

    GPIO_setPinConfig(mySPI0_SPICLK_PIN_CONFIG);
    GPIO_setPadConfig(mySPI0_SPICLK_GPIO, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(mySPI0_SPICLK_GPIO, GPIO_QUAL_ASYNC);


#else
    //PICO引脚
    GPIO_setDirectionMode(SPI_SIMO, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(SPI_SIMO, GPIO_PIN_TYPE_STD);//推挽输出
    GPIO_setQualificationMode(SPI_SIMO, GPIO_QUAL_SYNC);
    GPIO_writePin(SPI_SIMO, 1);// 默认拉高（数据模式）
    //CLK引脚
    GPIO_setDirectionMode(SPI_CLK, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(SPI_CLK, GPIO_PIN_TYPE_STD);//推挽输出
    GPIO_setQualificationMode(SPI_CLK, GPIO_QUAL_SYNC);
    GPIO_writePin(SPI_CLK, 1);// 默认拉高（数据模式）
#endif

    GPIO_setPinConfig(GPIO_16_GPIO16);
    GPIO_setPinConfig(GPIO_33_GPIO33);

    GPIO_setPadConfig(ST7735S_DC, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(ST7735S_DC, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(ST7735S_DC, GPIO_DIR_MODE_OUT);

    GPIO_setPadConfig(ST7735S_RST, GPIO_PIN_TYPE_STD);
    GPIO_setQualificationMode(ST7735S_RST, GPIO_QUAL_SYNC);
    GPIO_setDirectionMode(ST7735S_RST, GPIO_DIR_MODE_OUT);

//    //DC引脚
//    GPIO_setDirectionMode(ST7735S_DC, GPIO_DIR_MODE_OUT);
//    GPIO_setPadConfig(ST7735S_DC, GPIO_PIN_TYPE_STD);//推挽输出
//    GPIO_setQualificationMode(ST7735S_DC, GPIO_QUAL_SYNC);
//    GPIO_writePin(ST7735S_DC, 1);// 默认拉高（数据模式）
//
//    //RES引脚
//    GPIO_setDirectionMode(ST7735S_RST, GPIO_DIR_MODE_OUT);
//    GPIO_setPadConfig(ST7735S_RST, GPIO_PIN_TYPE_STD);
//    GPIO_setQualificationMode(ST7735S_RST, GPIO_QUAL_SYNC);
//    GPIO_writePin(ST7735S_RST, 1);
}

//*****************************************************************************
//
// SPI Configurations
//
//*****************************************************************************
void SPI_init(){
    mySPI0_init();
}

void mySPI0_init(){
    SPI_disableModule(mySPI0_BASE);
    SPI_setConfig(mySPI0_BASE, DEVICE_LSPCLK_FREQ, SPI_PROT_POL0PHA1,
                  SPI_MODE_CONTROLLER, mySPI0_BITRATE, mySPI0_DATAWIDTH);
    SPI_setPTESignalPolarity(mySPI0_BASE, SPI_PTE_ACTIVE_LOW);
    SPI_disableFIFO(mySPI0_BASE);
    SPI_disableLoopback(mySPI0_BASE);
    SPI_setEmulationMode(mySPI0_BASE, SPI_EMULATION_STOP_MIDWAY);
    SPI_enableModule(mySPI0_BASE);
}

