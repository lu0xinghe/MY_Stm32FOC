#ifndef AS5600_H
#define AS5600_H

#include <stdbool.h>
#include "stdio.h"

#define AS5600_SLAVE_ADDRESS 	(0x36<<1)
#define addr_in 0x0c

void AS5600_init(void);
float GetAngle_NoTrack(void);
float GetAngle(void);
float GetVelocity(float dt,float now_angle);
float _electricalAngle(void); 


#define MID_AVG_SIZE (11U)  //定义滤波窗口大小通常位奇数
typedef struct
{
    float dataBuf[MID_AVG_SIZE];  //采样数据区
    uint16_t index;  //实现循环队列的队尾下标
} mid_avg_filter_t;

float Mid_avg_filter(mid_avg_filter_t* const filter, const float data);

#endif
