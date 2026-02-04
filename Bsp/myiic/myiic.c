#include "myiic.h"
//#include "oled.h"

void myIIC_init()
{
    EALLOW;
    // 启用I2C外设时钟
    SysCtl_enablePeripheral(SYSCTL_PERIPH_CLK_I2CA);
    IIC_PinMux_init();
    I2C_init();

    EDIS;
}

//*****************************************************************************
//
// PINMUX Configurations
//
//*****************************************************************************
void IIC_PinMux_init()
{
    //
    // I2CA -> myI2C0 Pinmux
    //
    // 配置GPIO引脚复用为I2C功能
    GPIO_setPinConfig(myI2C0_I2CSDA_PIN_CONFIG);
    GPIO_setPadConfig(myI2C0_I2CSDA_GPIO,GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(myI2C0_I2CSDA_GPIO, GPIO_QUAL_ASYNC);
    //GPIO_setDirectionMode(myI2C0_I2CSDA_GPIO, GPIO_DIR_MODE_IN);

    GPIO_setPinConfig(myI2C0_I2CSCL_PIN_CONFIG);
    GPIO_setPadConfig(myI2C0_I2CSCL_GPIO,GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(myI2C0_I2CSCL_GPIO, GPIO_QUAL_ASYNC);
    //GPIO_setDirectionMode(myI2C0_I2CSCL_GPIO, GPIO_DIR_MODE_IN);


}

//*****************************************************************************
//
// I2C Configurations
//
//*****************************************************************************
void I2C_init(){
    myI2C0_init();
}

void myI2C0_init(){
    I2C_disableModule(myI2C0_BASE);
    I2C_initController(myI2C0_BASE, DEVICE_SYSCLK_FREQ, 400000, I2C_DUTYCYCLE_50);
    // 配置为主机发送模式
    I2C_setConfig(myI2C0_BASE, I2C_MASTER_SEND_MODE|I2C_REPEAT_MODE);//设置为主机发送模式，发送数据直到设置停止位
    I2C_setTargetAddress(myI2C0_BASE, 0x3C);
    I2C_disableLoopback(myI2C0_BASE);
    I2C_setBitCount(myI2C0_BASE, I2C_BITCOUNT_8);
    I2C_setDataCount(myI2C0_BASE, 1);
    I2C_setAddressMode(myI2C0_BASE, I2C_ADDR_MODE_7BITS);
    // 禁用FIFO以使用传统模式（单字节写入更简单）
    I2C_disableFIFO(myI2C0_BASE);
    //I2C_enableFIFO(myI2C0_BASE);
    I2C_setEmulationMode(myI2C0_BASE, I2C_EMULATION_FREE_RUN);
    I2C_enableModule(myI2C0_BASE);
}



