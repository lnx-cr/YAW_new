#include "motor_mode.h"
#include "pid.h"
#include "moto.h"
#include "arm_math.h"
#include <math.h>

#define SCALE_FACTOR 8 // Q8 格式
#define ANGLE_MAX    3
#define OUTPUT_MAX   16384
int32_t voltage_to_value_q8(int32_t angle_degrees) {  //该函数将电流从 -3A-3A转换为 -25000~25000
//		// 确保输入在 [0, 360)
//		angle_degrees = angle_degrees % ANGLE_MAX;
//		if (angle_degrees < 0) angle_degrees += ANGLE_MAX;

    // 计算映射值（Q16精度）
    int64_t temp = (int64_t)angle_degrees * OUTPUT_MAX * (1 << SCALE_FACTOR);
    temp = temp / ANGLE_MAX;

    // 四舍五入并返回整数部分
    return (temp + (1 << (SCALE_FACTOR - 1))) >> SCALE_FACTOR;
}

input_mit aim_6020_mit[7];
int32_t ce;

//初始化mit结构体
void mit_INIT(input_mit *mit,fp32 pos_goal ,fp32 speed_goal,fp32 kp,fp32 kd,fp32 t_f)
{
	mit->Kp=kp;
	mit->Kd=kd;
	mit->Pos_goal=pos_goal;
	mit->Speed_goal=speed_goal;
	mit->t_ff=t_f;
}

void mit_goal(input_mit *mit,fp32 pos_goal ,fp32 speed_goal,fp32 t_f)
{
	mit->Pos_goal=pos_goal;
	mit->Speed_goal=speed_goal;
	mit->t_ff=t_f;
}
//该模式为电机mit模式，标准情况下位置，速度的单位应该为rad和rad/s，但目前没必要
//该函数的角度可累积多圈
int16_t motor_mit(input_mit* mit ,motor_measure_t *motor)
{
	fp32 T_ref,iqref;
	const float KT_OUT=0.741;//该值为  电机扭矩常数*减速比  ，单位为  N*m/A
	static fp32 total_angle;//累积角度
	fp32 delta = motor->ecd - motor->last_ecd;
	// 处理过零（假设13位编码器，范围0-8192）
	if (delta > 4096) {        // 反向过零
			delta -= 8192;
	} else if (delta < -4096) { // 正向过零
			delta += 8192;
	}
	delta=delta*PI/4096.0; //单位为rad
	total_angle+=delta;
	ce=total_angle;
	T_ref=mit->Kp*(mit->Pos_goal-total_angle)+mit->Kd*(mit->Speed_goal-motor->speed_rpm)+mit->t_ff;
	iqref=T_ref/KT_OUT;
	return iqref*OUTPUT_MAX/ANGLE_MAX;
	
}

input_mit *get_6020_mit_measure_point(uint8_t i)
{
    return &aim_6020_mit[(i & 0x07)];
}
