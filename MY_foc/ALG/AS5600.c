#include "i2c.h"
#include "usart.h"
#include "MY_sys.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

uint8_t Raw_num[2];
float zero_electric_angle = 0;
uint32_t tickstart=0;

HAL_StatusTypeDef I2C_WaitUntilDeviceReady(I2C_HandleTypeDef *hi2c,uint16_t DevAddress,uint32_t Timeout){
    tickstart = HAL_GetTick();                 //获取当前时间
    while(HAL_GetTick()-tickstart <= Timeout){          //如果没有超时就一直尝试
        if(HAL_I2C_IsDeviceReady(&hi2c1, DevAddress,1, Timeout) == HAL_OK){   //如果准备好了就return
            return HAL_OK;
        }
    }
    return HAL_TIMEOUT;                                 //否则return一个错误
}

void AS5600_init()
{
    printf("Scanning I2C bus:\r\n");
	HAL_StatusTypeDef result;
 	uint8_t i;
 	for (i=1; i<128; i++)
 	{
 	  /*
 	   * the HAL wants a left aligned i2c address
 	   * &hi2c1 is the handle
 	   * (uint16_t)(i<<1) is the i2c address left aligned
 	   * retries 2
 	   * timeout 2
		AS5600 i2c address:（0x6c = 0x36 << 1）
 	   */
 	  result = HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(i<<1), 2, 2);
 	  if (result != HAL_OK) // HAL_ERROR or HAL_BUSY or HAL_TIMEOUT
 	  {
 		  printf("."); // No ACK received at that address
 	  }
 	  if (result == HAL_OK)
 	  {
 		  printf("0x%X", i); // Received an ACK at that address
 	  }
 	}
 	printf("\r\n");
}    
  
float Angle = 0.0;
float GetAngle_NoTrack(void)
{
    if(I2C_WaitUntilDeviceReady(&hi2c1,AS5600_SLAVE_ADDRESS, 5)==HAL_OK)
	HAL_I2C_Mem_Read(&hi2c1, AS5600_SLAVE_ADDRESS, addr_in, I2C_MEMADD_SIZE_8BIT, Raw_num, 2,100);
	uint16_t value = (uint16_t)(Raw_num[0]<<8)|Raw_num[1];
	Angle = (value * 360.0f)/4096.0f;//换算成角度
    Angle = Angle * 3.14f / 180;
	return Angle;
}

int PP = 7, DIR = -1;
float _electricalAngle() 
    {
  return _normalizeAngle((float)(DIR * PP) * GetAngle_NoTrack()-zero_electric_angle);
}

float full_rotations = 0.0;
float Last_Angle = 0.0;
float GetAngle(void)
{
	float D_Angle = 0.0;
	float Angle = GetAngle_NoTrack();
	D_Angle = Angle - Last_Angle;
	
	if( fabs(D_Angle) > (0.8f*2*PI) )
	{
		full_rotations = full_rotations + ((D_Angle > 0) ? -1 :1);
	}
	
	Last_Angle = Angle;
	
	return (full_rotations * 2 * PI + Last_Angle);
}

float Last_Vel_ts = 0.0;
float Vel_Last_Angle = 0.0;
float GetVelocity(void)
{
	float dt = 0.0;
	float Vel_ts = SysTick -> VAL;
	if(Vel_ts < Last_Vel_ts) dt = (Last_Vel_ts - Vel_ts)/9*1e-6f;
	else dt = (0xFFFFFF - Vel_ts + Last_Vel_ts)/9*1e-6f;
	
	if(dt < 0.0001f) dt = 10000;
	
	float Vel_Angle = GetAngle();
	
	float dv = Vel_Angle - Vel_Last_Angle;

	float velocity = (Vel_Angle - Vel_Last_Angle)/dt;

	Last_Vel_ts = Vel_ts;
    Vel_Last_Angle = Vel_Angle;
  
	
  return velocity;
}
