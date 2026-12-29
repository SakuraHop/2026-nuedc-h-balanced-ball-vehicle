#ifndef    __SYS_H__
#define    __SYS_H__

#include "ti_msp_dl_config.h"
#include "stdio.h"
#include "string.h"

typedef enum {
    TASK_IDLE, TASK_TRACK, TASK_SWING, TASK_STRAIGHT, TASK_LAP, TASK_CAPTURE
} TaskId;
extern volatile TaskId active_task;
extern volatile int target_x;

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
extern int MOTOA, MOTOB;
extern volatile int distance_speed_flag, yaw_angle_omega_flag, yaw_angle_omega_and_speed_flag;
extern volatile int gray_yaw_omega_flag, yaw_angle_omega_and_distance_speed_flag;
extern volatile float gray_ramp_speed_A, gray_ramp_speed_B;
extern volatile float target_distance_A, target_distance_B, target_speed_A, target_speed_B, target_yaw;
extern volatile float elapsed_time;
extern volatile int time_flag;
extern volatile uint32_t system_ticks;
void reset_drive(void);
void sys_init(void);
void oled_show(void);

#endif
