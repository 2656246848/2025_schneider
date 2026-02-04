#include "mygpio.h"
//#include "timer.h"
//
//int16_t gpio39_read=0;
//int16_t gpio23_set=0;
//
//void Gpio_PinMux_init()
//{
//    // GPIO23_VSW -> LED4 Pinmux
//    GPIO_setPinConfig(GPIO_23_GPIO23);
//    // GPIO34 -> LED5 Pinmux
//    GPIO_setPinConfig(GPIO_34_GPIO34);
//    // GPIO39 -> myGPIO39 Pinmux
//    GPIO_setPinConfig(GPIO_39_GPIO39);
//
//}
//
//
void GPIO_init(){

    GPIO_setDirectionMode(13, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(13, GPIO_PIN_TYPE_PULLUP);//GPIO_PIN_TYPE_STD
    GPIO_setQualificationMode(13, GPIO_QUAL_SYNC);
    GPIO_writePin(13, 1);

    //LED5 initialization
    GPIO_setDirectionMode(12, GPIO_DIR_MODE_OUT);
    GPIO_setPadConfig(12, GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(12, GPIO_QUAL_SYNC);
    GPIO_writePin(12, 1);
}


