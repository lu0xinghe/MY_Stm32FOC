#include <math.h>
#include "current.h" 
#include "MY_sys.h"

#define _ADC_VOLTAGE 3.3f            //ADC 电压
#define _ADC_RESOLUTION 4095.0f      //ADC 分辨率

// ADC 计数到电压转换比率求解
#define _ADC_CONV ( (_ADC_VOLTAGE) / (_ADC_RESOLUTION) )

//extern int pinA;
//extern int pinB;

float I_abc[3],I_offset[3]={0};
float I_a, I_b;
float Iq_Ref, Id_Ref;
float _shunt_resistor = 0.01;
float amp_gain = 50;

float COS_real,SIN_real;

float volts_to_amps_ratio;
float gain_a, gain_b, gain_c;

void getPhaseCurrents(){
        ADC_value[0] = (float)ADCbuf[0] * _ADC_CONV;
        ADC_value[1] = (float)ADCbuf[1] * _ADC_CONV;
        ADC_value[2] = (float)ADCbuf[2] * _ADC_CONV;
    //两电流采样
}

void sampling(float *I_in)
{
	I_abc[0] = I_in[0];
	I_abc[1] = I_in[1];
    I_abc[2] = I_in[2];
}

void offset(float* I_in)
{
    setPwm(0.5,0.5,0.5);
    
    volts_to_amps_ratio = 1.0f /_shunt_resistor / amp_gain;

    gain_a = 1.0f /_shunt_resistor / amp_gain;
    gain_b = 1.0f /_shunt_resistor / amp_gain;
    gain_c = 1.0f /_shunt_resistor / amp_gain;
    
	for (int i = 0; i < 1000; i++)
	{
        getPhaseCurrents();
		sampling(I_in);
		I_offset[0] += I_abc[0];
		I_offset[1] += I_abc[1];
        I_offset[2] += I_abc[2];
	}
	I_offset[0] = I_offset[0]/1000;
	I_offset[1] = I_offset[1]/1000;
    I_offset[2] = I_offset[2]/1000;
  printf("%f,%f,%f\r\n",I_offset[0],I_offset[1],I_offset[2]);
  HAL_Delay(1000);
}

void CLARKE(float* I_in)
{
	sampling(I_in);
	I_abc[0] = (I_abc[0]-I_offset[0])*gain_a;
	I_abc[1] = (I_abc[1]-I_offset[1])*gain_b;

	I_a = I_abc[0];
	I_b = (I_abc[0] + 2 * I_abc[1]) / 1.732f;
}

void PARK(float angle)
{
    COS_real=cos(angle);
    SIN_real=sin(angle);
	Id_Ref = I_a * COS_real + I_b * SIN_real;
	Iq_Ref = -I_a * SIN_real + I_b * COS_real;
}


void current( float* I_out, float angle)
{
    getPhaseCurrents();
	CLARKE(ADC_value);
	PARK(angle);
	I_out[0] = Id_Ref;
	I_out[1] = Iq_Ref;
}
