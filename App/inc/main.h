#ifndef MAIN_H
#define MAIN_H

#define  DELAY_US my_delay_us
//BSP¹«ÓÃ¿â
#include "driverlib.h"
#include "device.h"
#include "f28002x_device.h"
#include "math.h"
#include "string.h"
#include "BUCK_BOOST_Fuction.h"
#include "task.h"

void my_delay_us(uint32_t time);
extern float32_t D_set;
extern float32_t SoftStart_D;
extern float32_t  d_D;
#endif
