/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "ins_task.h"
#include "drv_can.h"
#include "stdio.h"
#include "pid.h"
#include "string.h"
#include <stdlib.h>
#include <stdarg.h>
#include "moto.h"
#include "motor_can.h"
#include "motor_mode.h"
#include <math.h>
#include "arm_math.h"

#define middle_ecd  1038
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
pid_type_def motor_pid[7];//存储电机的pid值
int16_t yaw_now;
uint8_t CAN2_YAW[3];
int16_t aim_1;
input_mit *Pitch_mit;
//#include "bsp_system.h"
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for myTask02 */
osThreadId_t myTask02Handle;
const osThreadAttr_t myTask02_attributes = {
  .name = "myTask02",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myTask03 */
osThreadId_t myTask03Handle;
const osThreadAttr_t myTask03_attributes = {
  .name = "myTask03",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myQueue01 */
osMessageQueueId_t myQueue01Handle;
const osMessageQueueAttr_t myQueue01_attributes = {
  .name = "myQueue01"
};
/* Definitions for myQueue02 */
osMessageQueueId_t myQueue02Handle;
const osMessageQueueAttr_t myQueue02_attributes = {
  .name = "myQueue02"
};
/* Definitions for myQueue03 */
osMessageQueueId_t myQueue03Handle;
const osMessageQueueAttr_t myQueue03_attributes = {
  .name = "myQueue03"
};
/* Definitions for myQueue04 */
osMessageQueueId_t myQueue04Handle;
const osMessageQueueAttr_t myQueue04_attributes = {
  .name = "myQueue04"
};
/* Definitions for myQueue05 */
osMessageQueueId_t myQueue05Handle;
const osMessageQueueAttr_t myQueue05_attributes = {
  .name = "myQueue05"
};
/* Definitions for myQueue06 */
osMessageQueueId_t myQueue06Handle;
const osMessageQueueAttr_t myQueue06_attributes = {
  .name = "myQueue06"
};
/* Definitions for myQueue07 */
osMessageQueueId_t myQueue07Handle;
const osMessageQueueAttr_t myQueue07_attributes = {
  .name = "myQueue07"
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);
void StartTask03(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of myQueue01 */
  myQueue01Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue01_attributes);

  /* creation of myQueue02 */
  myQueue02Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue02_attributes);

  /* creation of myQueue03 */
  myQueue03Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue03_attributes);

  /* creation of myQueue04 */
  myQueue04Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue04_attributes);

  /* creation of myQueue05 */
  myQueue05Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue05_attributes);

  /* creation of myQueue06 */
  myQueue06Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue06_attributes);

  /* creation of myQueue07 */
  myQueue07Handle = osMessageQueueNew (16, sizeof(uint16_t), &myQueue07_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of myTask02 */
  myTask02Handle = osThreadNew(StartTask02, NULL, &myTask02_attributes);

  /* creation of myTask03 */
  myTask03Handle = osThreadNew(StartTask03, NULL, &myTask03_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
int16_t optput,speed,cur,nowtime_Feedforward=1200;
fp32 pitch_speed_ref,pitch_ecd_ref,pitch_speed_real,theta,theta_now,L_tanhuang,theta_large,L_tor,cp_pitch,theta_final;//pitch轴速度环的滤波后的反馈
float cp_tor;
float pos_pitch=0;
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	float aim_pitch;
	CAN_Init(&hcan1,CAN1_Motor_Call_Back);
	CAN_Init(&hcan2,CAN2_Motor_Call_Back);
//	pid_init(&motor_pid[0], 11.f, 0.02, 0, 3000, 30000); //init pid parameter,摩擦轮0 pid
//	pid_init(&motor_pid[1], 11.f, 0.02, 0, 3000, 30000);//摩擦轮1 pid
//	pid_init(&motor_pid[4], 11.f, 0.02, 0, 3000, 30000);
	
	pid_init(&motor_pid[0], 17.f, 0.005f, 0, 1000, 30000); //init pid parameter,摩擦轮0 pid
	pid_init(&motor_pid[1], 17.5f, 0.005f, 0, 1000, 30000);//摩擦轮1 pid
	pid_init(&motor_pid[4], 17.f, 0.005f, 0, 1000, 30000);
	pid_init(&motor_pid[2], 1250, 28, 0, 6000, 16384); //init pid parameter, kp=40, ki=3, kd=0, output limit = 30000   PITCH轴速度环pid
	
	pid_init(&motor_pid[3], 1.8f, 0, 0, 0, 10);//pitch轴位置环
	int16_t Pitch_Compensation,Spring_Compensation;
	
	
//	Pitch_mit=get_6020_mit_measure_point(0);
//	mit_INIT(Pitch_mit,0,50,0,0.01,0);
  /* Infinite loop */
  for(;;)
  {

//		aim_1=motor_mit(Pitch_mit,&motor_chassis[4]);
		pos_pitch+=(Pitch-1024)*0.0003f;
		if(pos_pitch<-16)
		{
			pos_pitch=-16;
		}
		else if(pos_pitch>18)
		{
			pos_pitch=18;
		}
		motor_pid[3].out=-PID_calc(&motor_pid[3],pos_pitch,INS.Roll);//位置环
//		motor_pid[3].out=-pos_pitch*0.019f;
		pitch_speed_ref=0.7*pitch_speed_ref+0.3*motor_chassis[5].speed_rpm;
		pitch_ecd_ref=motor_chassis[5].ecd;
//		motor_pid[3].out=(Pitch-341)*0.065f;
		speed=motor_pid[3].out;
//		speed=(Pitch-1024)*0.01f;
//		cur=motor_chassis[5].given_current;
		motor_pid[2].out=PID_calc(&motor_pid[2],motor_pid[3].out,pitch_speed_ref);//速度环
		
//		motor_pid[2].out=0;
		//以下是补偿
		if(motor_chassis[5].ecd>=523)
		{
			motor_pid[2].out+=((motor_chassis[5].ecd-523)*17.28f);
		}
		else if(motor_chassis[5].ecd<523)
		{
			motor_pid[2].out+=((motor_chassis[5].ecd-523)*30.59f);
		}
		else
		{
			
		}
//		motor_pid[2].out+=nowtime_Feedforward;
		//以下为阻力补偿
		if(motor_chassis[5].speed_rpm>5)
		{
			motor_pid[2].out+=nowtime_Feedforward;
		}
		else if (motor_chassis[5].speed_rpm<-5)
		{
			motor_pid[2].out-=nowtime_Feedforward;
		}
		else
		{
			motor_pid[2].out=motor_pid[2].out+motor_chassis[5].speed_rpm*nowtime_Feedforward/10;
		}
		
//		optput=motor_pid[2].out;
//		theta=acosf(((118.45f*118.45f+76.34f*76.34f)-91.2f*91.2f)/(2*118.45f*76.34f));
//		theta_now=0.878f-(pitch_ecd_ref-754)*3.14f/8192.f;	
//		L_tanhuang=sqrtf(14030.4025f+5827.7956f-18084.946f*arm_cos_f32(theta_now))-69.f;
//		L_tanhuang=sqrtf(14030.4025f+5827.7956f-18084.946f*arm_cos_f32(theta_now));
//		L_tor=0.8018f*(L_tanhuang-69.f);
//		cp_pitch=19.7f*arm_cos_f32(INS.Roll/57.2958f);
//		theta_large=acosf((L_tanhuang*L_tanhuang+5827.7956f-14030.4025f)/(2*L_tanhuang*76.34f));
//		theta_final=INS.Roll/57.2958f+0.793f+theta_large;
//		
//		cp_tor=(L_tanhuang-91.2f)*0.4f/3.6f;//该公式只是测试出的结果，不符合运动学公式，只为比赛使用
//		optput=motor_pid[2].out-5461.3f*cp_tor/0.741f;
//		optput=-8000;
//		optput=8000;
//		optput=0;
//		motor_pid[2].out=;
		LIMIT_MIN_MAX(motor_pid[2].out,-16000,16000);
		cp_tor=motor_pid[2].out;
//		theta=acosf (theta);
//		if(motor_pid[2].out>0)
//		{
//			motor_pid[2].out+=2000;
//		}
		set_motor_voltage(0,0,motor_pid[2].out,0,0);
//			set_motor_voltage(0,0,0,0,0);
    osDelay(5);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTask02 */
int16_t speed1,speed2,speed3,count=0;
char flag_shoot=0;//检测发射机构是否堵转
/**
* @brief Function implementing the myTask02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */
	fa_flag=0;
	fp32 ce_hou,ce_hou1;
	fp32 aim_speed;
	uint16_t count=0;
  /* Infinite loop */
  for(;;)
  {
		if(fa_flag==10)
		{
			aim_speed=4550;//设计系数
		}
		else
		{
			aim_speed=0;
		}
//		aim_speed=5800;
		motor_pid[0].out=PID_calc(&motor_pid[0],-aim_speed,motor_chassis[0].speed_rpm);
		motor_pid[1].out=PID_calc(&motor_pid[1],-aim_speed,motor_chassis[1].speed_rpm);
		motor_pid[4].out=PID_calc(&motor_pid[4],aim_speed,motor_chassis[2].speed_rpm);
		
		speed1=motor_chassis[0].speed_rpm;
		speed2=motor_chassis[1].speed_rpm;
		speed3=-motor_chassis[2].speed_rpm;
		
//		if(bodan_flag==2)
//		{
//			if((speed1<100)&&(speed1>-100))
//			{
//				flag_shoot=1;//发射机构堵转
//			}
//			else if(flag_moca==1)
//			{
//				count++;
//				if(count>100)
//				{
//					count=0;
//					flag_shoot=1;
//				}
//			}
//		}
//		else
//		{
//			count=0;
//			flag_shoot=0;
//		}
//		flag_shoot=0;
		CAN_cmd_chassis(motor_pid[0].out,motor_pid[1].out,motor_pid[4].out,0);
//		flag_moca=1;
    osDelay(5);
  }
  /* USER CODE END StartTask02 */
}

/* USER CODE BEGIN Header_StartTask03 */
/**
* @brief Function implementing the myTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask03 */
void StartTask03(void *argument)
{
  /* USER CODE BEGIN StartTask03 */
	
	INS_Init();
	
  /* Infinite loop */
  for(;;)
  {
		INS_Task();
		yaw_now=(int16_t)(INS.Yaw);
		CAN2_YAW[0]=yaw_now>>8;
		CAN2_YAW[1]=yaw_now;
		CAN2_YAW[2]=1;//YAW轴有值的标志位
//		CAN2_YAW[3]=0;
		CAN_Send_Data(&hcan1,0x115,CAN2_YAW,3);
    osDelay(1);
  }
  /* USER CODE END StartTask03 */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

