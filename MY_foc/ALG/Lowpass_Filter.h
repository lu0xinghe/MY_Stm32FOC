#ifndef __LOWPASS_FILTER_H
#define __LOWPASS_FILTER_H


float Lowpassfilter(float Tf, float x,float dt);
float Lowpassfilter_sim(float x);

float moving_average_filter(float new_velocity);

#endif


