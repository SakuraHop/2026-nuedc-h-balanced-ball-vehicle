#ifndef    __SYS_H__
#define    __SYS_H__

#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"

#include "delay.h"
#include "oled.h"
#include "key.h"
#include "gray.h"
#include "moto.h"
#include "uart0.h"
#include "imu.h"
#include "jy61p.h"
#include "vision.h"
#include "bldc.h"
#include "math.h"
extern int a1,b1,c,b,d,d1,e,target_x;
extern int MOTOA,MOTOB;
extern int distance_speed_flag,yaw_angle_omega_flag,yaw_angle_omega_and_speed_flag,gray_yaw_omega_flag,yaw_angle_omega_and_distance_speed_flag;
extern int distance_reset,yaw_angle_rest;
extern float gray_ramp_speed_A,acc;
extern float gray_ramp_speed_B;
extern float target_distance_A,target_distance_B,target_speed_A,target_speed_B,target_yaw;
extern float time;
extern int time_flag;
void sys_init(void);
void oled_show(void);

#endif
