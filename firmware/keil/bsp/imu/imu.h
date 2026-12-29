#ifndef    __IMU_H__
#define    __IMU_H__

#include "sys.h"

extern volatile float yaw_real_angle,yaw_last;
extern volatile float yaw_angle,yaw_omega;
extern volatile uint8_t pid_imu_angle_reset,pid_imu_speed_reset;

void yaw_init(void);
bool UART_3_SendCmd(const uint8_t *cmd, uint8_t len);
void reset_HWT101(void);
void align_HWT101(void);
void yaw_tick(void);
bool yaw_valid(void);
float PID_imu_angle(float target,float imu_angle);
int PID_imu_speed(float target,float imu_speed);

#endif  
