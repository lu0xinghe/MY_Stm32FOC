#ifndef MY_SYS_H
#define MY_SYS_H

#include <string.h>
#include <stdio.h>

#include "i2c.h"
#include "AS5600.h"
#include "adc.h"
#include "FOC.h"
#include "current.h" 
#include "tim.h"
#include "PID_control.h"
#include "Lowpass_Filter.h"

#define _constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))
#define _3PI_2 4.71238898038f
#define PI       3.14159265359f
#define _2PI       6.28318530718f

//FOC
extern float T_vector[3];
extern float COS_real,SIN_real;

//angle
extern float zero_electric_angle;//电角度校准值
extern int PP , DIR ;//磁极对数，方向

//ADC
extern uint16_t ADCbuf[3];
extern float ADC_value[3];

#endif
