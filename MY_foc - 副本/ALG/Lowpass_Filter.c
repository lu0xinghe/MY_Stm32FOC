#include "stm32f4xx_hal.h"

float y = 0;
float Lowpassfilter_sim(float x)
{
	float out = 0.9f*x + 0.1f*y;
	y = x;
	return out;
}

uint32_t Last_Timesamp = 0.0;
float Last_y = 0.0;
float Lowpassfilter(float Tf, float x,float dt)
{
	float alpha = Tf / (Tf + dt);
	float y = alpha * Last_y + (1.0f - alpha) * x;
	
	Last_y = y;

	return y;
}

#define MOVING_AVERAGE_WINDOW 100  // 10ms窗口

float angle_velocity_buffer[MOVING_AVERAGE_WINDOW] = {0};
uint8_t buffer_index = 0;
uint8_t buffer_count = 0;
float sum = 0;

float moving_average_filter(float new_velocity) {
    // 更新总和：减去旧值，加上新值
    if(buffer_count >= MOVING_AVERAGE_WINDOW) {
        sum -= angle_velocity_buffer[buffer_index];
    } else {
        buffer_count++;
    }
    
    sum += new_velocity;
    angle_velocity_buffer[buffer_index] = new_velocity;
    buffer_index = (buffer_index + 1) % MOVING_AVERAGE_WINDOW;
    
    return sum / buffer_count;  // 返回平均值
}

