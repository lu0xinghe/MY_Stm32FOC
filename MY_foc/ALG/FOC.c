#include <math.h>
#include <stdio.h>
#include "MY_sys.h"

// 常量定义
#define T_pwm 1
#define U_dc 12.6f

// 全局变量定义（只在这里定义一次）
float X = 1.732f * T_pwm / U_dc;
float angle = 0, angle_act = 0;
float U_dq[2] = {0,0}; // Ud, Uq
float U_ab[2], T_vector[3];
int judge = 0;
int* j = &judge;

// 归一化角度到 [0,2PI]
float _normalizeAngle(float angle) {
  float a = fmod(angle, 2 * PI);  //取余运算可以用于归一化，列出特殊值例子算便知
  return a >= 0 ? a : (a + 2 * PI);
  //三目运算符。格式：condition ? expr1 : expr2
  //其中，condition 是要求值的条件表达式，如果条件成立，则返回 expr1 的值，否则返回 expr2 的值。可以将三目运算符视为 if-else 语句的简化形式。
  //fmod 函数的余数的符号与除数相同。因此，当 angle 的值为负数时，余数的符号将与 _2PI 的符号相反。也就是说，如果 angle 的值小于 0 且 _2PI 的值为正数，则 fmod(angle, _2PI) 的余数将为负数。
  //例如，当 angle 的值为 -PI/2，_2PI 的值为 2PI 时，fmod(angle, _2PI) 将返回一个负数。在这种情况下，可以通过将负数的余数加上 _2PI 来将角度归一化到 [0, 2PI] 的范围内，以确保角度的值始终为正数。
}

void FOC_calibration_Eangle()
{
  FOC_act( 6, 0, 0);
  setPwm(T_vector[0],T_vector[1],T_vector[2]);
  HAL_Delay(1000);
  zero_electric_angle = _electricalAngle();
  FOC_act( 0, 0, 0);
  setPwm(T_vector[0],T_vector[1],T_vector[2]);
  printf("0电角度：");
  printf("%f\r\n",zero_electric_angle);
  HAL_Delay(1000);
}

static void angle_update(float T_update)
{
//	angle += angle_act;
	angle_act = T_update;
}

static void RevPAKE(float* U_in, float* U_out)
{
	U_out[0] = U_in[0] * cos(angle_act) - U_in[1] * sin(angle_act);
	U_out[1] = U_in[0] * sin(angle_act) + U_in[1] * cos(angle_act);
}

static void sectors(float* U_in, int* judge)//Uab������
{
	int A = 0, B = 0, C = 0;

	if (U_in[1] > 0)A = 1;
	if (1.732f * U_in[0] - U_in[1] > 0)B = 1;
	if (-1.732f * U_in[0] - U_in[1] > 0)C = 1;

	*judge = 4 * C + 2 * B + A;
}

static void Svpwm(int* judge, float* U_in,float *T_out)//Uad
{
	float T_xyz[3];
	switch (*judge)
	{
		case 3:T_xyz[0] = X*(1.732f*U_in[0]/2-U_in[1]/2); T_xyz[1] = X*U_in[1];break;
		case 1:T_xyz[0] = X*(1.732f*U_in[0]/2+U_in[1]/2); T_xyz[1] = -X*(1.732f*U_in[0]/2-U_in[1]/2);break;
		case 5:T_xyz[0] = X*U_in[1];                     T_xyz[1] = -X*(1.732f*U_in[0]/2+U_in[1]/2);break;
		case 4:T_xyz[0] = -X*(1.732f*U_in[0]/2-U_in[1]/2);T_xyz[1] = -X*U_in[1];break;
		case 6:T_xyz[0] = -X*(1.732f*U_in[0]/2+U_in[1]/2);T_xyz[1] = X*(1.732f*U_in[0]/2-U_in[1]/2);break;
		case 2:T_xyz[0] = -X*U_in[1];                    T_xyz[1] = X*(1.732f*U_in[0]/2+U_in[1]/2);break;
	}
  T_xyz[2] = (1-T_xyz[0]-T_xyz[1])/2;
  switch (*judge)
	{
		case 3:T_out[0] = T_xyz[0]+T_xyz[1]+T_xyz[2];T_out[1] = T_xyz[1]+T_xyz[2];         T_out[2] = T_xyz[2];break;
		case 1:T_out[0] = T_xyz[0]+T_xyz[2];         T_out[1] = T_xyz[0]+T_xyz[1]+T_xyz[2];T_out[2] = T_xyz[2];break;
		case 5:T_out[0] = T_xyz[2];                  T_out[1] = T_xyz[0]+T_xyz[1]+T_xyz[2];T_out[2] = T_xyz[1]+T_xyz[2];break;
		case 4:T_out[0] = T_xyz[2];                  T_out[1] = T_xyz[0]+T_xyz[2];         T_out[2] = T_xyz[0]+T_xyz[1]+T_xyz[2];break;
		case 6:T_out[0] = T_xyz[1]+T_xyz[2];         T_out[1] = T_xyz[2];                  T_out[2] = T_xyz[0]+T_xyz[1]+T_xyz[2];break;
		case 2:T_out[0] = T_xyz[0]+T_xyz[1]+T_xyz[2];T_out[1] = T_xyz[2];                  T_out[2] = T_xyz[0]+T_xyz[2];break;
	}
}

void FOC_act(float Ud,float Uq,float T_update)//T_update,�ⲿ����,�Ƕȵĸ���������STM32��ʱ��������һʱ���뵱ǰʱ�����Ŀ���ٶ���˵õ�
{
    U_dq[0] = Ud;
    U_dq[1] = Uq;
    angle_update(T_update);
	RevPAKE(U_dq, U_ab);
	sectors(U_ab ,j);
	Svpwm(j, U_ab, T_vector);
    setPwm(T_vector[0],T_vector[1],T_vector[2]);
}
