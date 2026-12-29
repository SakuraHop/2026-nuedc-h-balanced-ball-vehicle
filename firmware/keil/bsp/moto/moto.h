#ifndef    __MOTO_H__
#define    __MOTO_H__

#include "sys.h"

#define PI 3.1415926f              // 圆周率
#define Diameter_68 68.8f          // 轮子直径（单位：mm）
#define Control_Frequency 100.0f   // 编码器读取频率（10ms = 100Hz）
#define EncoderMultiples 4.0f      // 编码器倍频数（4倍频）
#define Encoder_precision 500.0f   // 编码器精度（500线/转）
#define Reduction_Ratio 28.0f      // 减速比（28:1）

#define AIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(MOTO_A_PORT,MOTO_A_AIN1_PIN)) : (DL_GPIO_clearPins(MOTO_A_PORT,MOTO_A_AIN1_PIN)) )
#define AIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(MOTO_A_PORT,MOTO_A_AIN2_PIN)) : (DL_GPIO_clearPins(MOTO_A_PORT,MOTO_A_AIN2_PIN)) )
#define BIN1_OUT(X)  ( (X) ? (DL_GPIO_setPins(MOTO_B_PORT,MOTO_B_BIN1_PIN)) : (DL_GPIO_clearPins(MOTO_B_PORT,MOTO_B_BIN1_PIN)) )
#define BIN2_OUT(X)  ( (X) ? (DL_GPIO_setPins(MOTO_B_PORT,MOTO_B_BIN2_PIN)) : (DL_GPIO_clearPins(MOTO_B_PORT,MOTO_B_BIN2_PIN)) )

extern volatile float Velocity_A,Velocity_B;
extern volatile float Total_Distance_A,Total_Distance_B;
extern volatile float distance_key;

extern volatile uint8_t pid_moto_A_distance_reset,pid_moto_A_speed_reset;
extern volatile uint8_t pid_moto_B_distance_reset,pid_moto_B_speed_reset;

void moto_control(int32_t speed_A,int32_t speed_B);
void get_distance_velocity(void);
float PID_moto_A_distance(float target,float moto_A_distance);
float PID_moto_B_distance(float target,float moto_B_distance);
int PID_moto_A_speed(float target, float moto_A_speed);
int PID_moto_B_speed(float target, float moto_B_speed);

#endif
