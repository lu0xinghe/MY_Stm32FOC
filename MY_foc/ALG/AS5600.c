#include "i2c.h"
#include "usart.h"
#include "MY_sys.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

uint8_t Raw_num[2];
float zero_electric_angle = 4.7;
uint32_t tickstart=0;


mid_avg_filter_t filter={0};
float dataSrc;  //  采样数据
float dataDest; //
//dataSrc=...//更新采样数据
//获取滤波数据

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
    Angle = Angle * 3.1415926f / 180.0f;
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
	D_Angle = Angle - Last_Angle;
	
	if( fabs(D_Angle) > (0.8f*2*PI) )
	{
		full_rotations = full_rotations + ((D_Angle > 0) ? -1 :1);
	}
	
	Last_Angle = Angle;
	
	return (full_rotations * 2 * PI + Last_Angle);
}

float Vel_Last_Angle = 0.0,Vel_Angle,dv;
float GetVelocity(float dt,float now_angle)
{
	Vel_Angle = now_angle;
	
	dv = Vel_Angle - Vel_Last_Angle;

	float velocity = dv/dt;
    dataDest = moving_average_filter(velocity);
    dataSrc = dataDest;
    dataDest=Mid_avg_filter(&filter,dataSrc);

    Vel_Last_Angle = Vel_Angle;
	
  return dataDest;
}

/*******************************************************************************
 * @fn Mid_avg_filter
 * @brief 实现中值滤波
 * @param filter 滤波器
 * @param data 最新数据
 * @return 滤波后的结果
 ******************************************************************************/
float Mid_avg_filter(mid_avg_filter_t * const filter, const float data)
{
    float tem;
    uint16_t i, j;
    static mid_avg_filter_t f_tmp;  //临时副本，用于排序
    //采用循环队列形式将最新数据入队
    filter->dataBuf[filter->index] = data;
    filter->index = (filter->index + 1) % MID_AVG_SIZE;

    //采用冒泡法将滤波器内数据升序排序
    f_tmp=*filter;
    for (i = 0; i < MID_AVG_SIZE - 1; i ++) //MID_AVG_FILTER_SIZE-1不用与自己比较
    {
        uint16_t count = 0;

        for (j = 0; j < MID_AVG_SIZE - 1 - i; j++)
        {
            if (f_tmp.dataBuf[j] > f_tmp.dataBuf[j + 1])
            {
                tem = f_tmp.dataBuf[j];
                f_tmp.dataBuf[j] = f_tmp.dataBuf[j + 1];
                f_tmp.dataBuf[j + 1] = tem;
                count = 1;

            }
        }

        if (count == 0)			//如果某一趟没有交换位置，则说明已经排好序，直接退出循环
            break;
    }

    //取中值
    if(MID_AVG_SIZE%2==0)//判断奇偶
    {
      return (f_tmp.dataBuf[MID_AVG_SIZE/2]+f_tmp.dataBuf[(MID_AVG_SIZE/2)-1])/2;
    }
    return f_tmp.dataBuf[(MID_AVG_SIZE-1)/2];
    
}
