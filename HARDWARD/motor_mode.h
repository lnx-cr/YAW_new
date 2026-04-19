#ifndef _MOTOR_MODE_H
#define _MOTOR_MODE_H

#include "main.h"
#include "moto.h"
typedef struct
{
	fp32 Speed_goal;
	fp32 Pos_goal;
	fp32 Kp;
	fp32 Kd;
	fp32 t_ff;
}input_mit;
int16_t motor_mit(input_mit* mit ,motor_measure_t *motor);
void mit_INIT(input_mit *mit,fp32 pos_goal ,fp32 speed_goal,fp32 kp,fp32 kd,fp32 t_f);
void mit_goal(input_mit *mit,fp32 pos_goal ,fp32 speed_goal,fp32 t_f);
input_mit *get_6020_mit_measure_point(uint8_t i);//获取6020的mit结构体的地址，使用const可以提高运行效率

#endif
