#include "moto.h"

/********************* MOYO_A位置环PD参数 **********************************/
#define MOTO_A_DISTANCE_KP                           18.08f    // 比例参数
#define MOTO_A_DISTANCE_KD                           0.8f      // 微分参数
#define MOTO_A_DISTANCE_OUT_MAX                      200.0f    // 输出限幅
#define MOTO_A_DISTANCE_DEADBAND                     0.1f      // 死区生效范围
/********************* MOYO_A位置环微小积分I参数 ***************************/
#define MOTO_A_DISTANCE_TINY_INTEGRAL_KI             0.12f     // 微小积分参数
#define MOTO_A_DISTANCE_TINY_INTEGRAL_MAX            50.0f     // 微小积分限幅
#define MOTO_A_DISTANCE_TINY_INTEGRAL_TH             1.0f      // 仅补0.1°-1.0°的误差，超过1.0°不积分
#define MOTO_A_DISTANCE_TINY_INTEGRAL_DECAY          0.01f     // 动态过程积分衰减系数
#define MOTO_A_DISTANCE_TINY_INTEGRAL_DEADBAND_DECAY 0.001f    // 死区积分衰减系数

/********************* MOYO_B位置环PD参数 **********************************/
#define MOTO_B_DISTANCE_KP                           18.08f    // 比例参数
#define MOTO_B_DISTANCE_KD                           0.8f      // 微分参数
#define MOTO_B_DISTANCE_OUT_MAX                      200.0f    // 输出限幅
#define MOTO_B_DISTANCE_DEADBAND                     0.1f      // 死区生效范围 
/********************* MOYO_B位置环微小积分I参数 ***************************/
#define MOTO_B_DISTANCE_TINY_INTEGRAL_KI             0.12f     // 微小积分参数
#define MOTO_B_DISTANCE_TINY_INTEGRAL_MAX            50.0f     // 微小积分限幅
#define MOTO_B_DISTANCE_TINY_INTEGRAL_TH             1.0f      // 仅补0.1°-1.0°的误差，超过1.0°不积分
#define MOTO_B_DISTANCE_TINY_INTEGRAL_DECAY          0.01f     // 动态过程积分衰减系数
#define MOTO_B_DISTANCE_TINY_INTEGRAL_DEADBAND_DECAY 0.001f    // 死区积分衰减系数

/********************* MOYO_A速度环参数 ************************************/
#define MOTO_A_SPEED_KP                              2.985f    // 比例
#define MOTO_A_SPEED_KI                              0.218f    // 积分
#define MOTO_A_SPEED_KFF                             1.400f    // 前馈
#define MOTO_A_SPEED_I_MAX                           450.0f    // 积分限幅
#define MOTO_A_SPEED_OUT_MAX                         450.0f    // PWM限幅
/********************* MOYO_B速度环参数 ************************************/
#define MOTO_B_SPEED_KP                              2.985f    // 比例
#define MOTO_B_SPEED_KI                              0.218f    // 积分
#define MOTO_B_SPEED_KFF                             1.400f    // 前馈
#define MOTO_B_SPEED_I_MAX                           450.0f    // 积分限幅
#define MOTO_B_SPEED_OUT_MAX                         450.0f    // PWM限幅

volatile float Velocity_A=0,Velocity_B=0;                            //电机实际速度
volatile float Total_Distance_A=0,Total_Distance_B=0;                //电机实际位置
volatile float distance_key=0;                                       //电机实际位置计数开关
volatile uint8_t pid_moto_A_distance_reset=0,pid_moto_A_speed_reset=0;//电机A位置和速度PID复位
volatile uint8_t pid_moto_B_distance_reset=0,pid_moto_B_speed_reset=0;//电机B位置和速度PID复位

/************************************************************************************
直流电机PWM赋值绝对值函数
************************************************************************************/
#define MOTOR_PWM_MAX 1599  /* 1600 timer counts per PWM period. */

static int moto_abs(int32_t value)
{
    if (value > MOTOR_PWM_MAX || value < -MOTOR_PWM_MAX) return MOTOR_PWM_MAX;
    return value < 0 ? -value : value;
}

void moto_control(int32_t speed_A,int32_t speed_B)
{
      if(speed_A>0)
      {
            AIN1_OUT(1);
            AIN2_OUT(0);
      }
      else
      {
            AIN1_OUT(0);
            AIN2_OUT(1);
      }
      DL_TimerG_setCaptureCompareValue(MOTO_INST,moto_abs(speed_A),GPIO_MOTO_C0_IDX);
      
      if(speed_B>0)
      {
            BIN1_OUT(1);
            BIN2_OUT(0);
      }
      else
      {
            BIN1_OUT(0);
            BIN2_OUT(1);
      }
      DL_TimerG_setCaptureCompareValue(MOTO_INST,moto_abs(speed_B),GPIO_MOTO_C1_IDX);
}
/************************************************************************************
直流电机速度和路程解算
************************************************************************************/
void get_distance_velocity(void)
{
    /* Read free-running 16-bit counters. Clearing after a read lost intervening edges. */
    static uint16_t last_a, last_b;
    uint16_t raw_a = (uint16_t)DL_Timer_getTimerCount(QEI_A_INST);
    uint16_t raw_b = (uint16_t)DL_Timer_getTimerCount(QEI_B_INST);
    int16_t qei_A_speed = (int16_t)(uint16_t)(raw_a - last_a);
    int16_t qei_B_speed = (int16_t)(uint16_t)(raw_b - last_b);
    last_a = raw_a;
    last_b = raw_b;

    float Rotation_Speed_A = ((float)qei_A_speed * Control_Frequency) / (EncoderMultiples * Reduction_Ratio * Encoder_precision);
    float Rotation_Speed_B = ((float)qei_B_speed * Control_Frequency) / (EncoderMultiples * Reduction_Ratio * Encoder_precision);
    
    Velocity_A = Rotation_Speed_A * PI * Diameter_68;
    Velocity_B = Rotation_Speed_B * PI * Diameter_68;
    
    Total_Distance_A += Velocity_A * distance_key;
    Total_Distance_B += Velocity_B * distance_key;
}
/************************************************************************************
直流电机A位置环PD+微小积分（浮点输出）
************************************************************************************/
float PID_moto_A_distance(float target,float moto_A_distance)
{
    /******************** 静态状态变量 ********************/
    static float last_error = 0.0f;
    static float filtered_derivative = 0.0f;
    static float tiny_integral = 0.0f;
    /******************** 复位处理（加在这里，函数最开头） ********************/
    if(pid_moto_A_distance_reset)
    {
        last_error = 0.0f;
        filtered_derivative = 0.0f;
        tiny_integral = 0.0f;
        pid_moto_A_distance_reset = 0;
        return 0.0f;
    }
    /******************** 误差项计算 ****************/
    float error = target - moto_A_distance;
    /******************** 微小积分项计算 ********************/
    if (fabs(error) < MOTO_A_DISTANCE_DEADBAND)
    {
        tiny_integral *= MOTO_A_DISTANCE_TINY_INTEGRAL_DEADBAND_DECAY;
    }
    else if (fabs(error) < MOTO_A_DISTANCE_TINY_INTEGRAL_TH)
    {
        tiny_integral += MOTO_A_DISTANCE_TINY_INTEGRAL_KI * error;
        if (tiny_integral >  MOTO_A_DISTANCE_TINY_INTEGRAL_MAX)  tiny_integral =  MOTO_A_DISTANCE_TINY_INTEGRAL_MAX;
        if (tiny_integral < -MOTO_A_DISTANCE_TINY_INTEGRAL_MAX)  tiny_integral = -MOTO_A_DISTANCE_TINY_INTEGRAL_MAX;
    }
    else
    {
        tiny_integral *= MOTO_A_DISTANCE_TINY_INTEGRAL_DECAY;
    }
    /******************** 死区处理 ********************/
    if (fabs(error) < MOTO_A_DISTANCE_DEADBAND)
    {
        last_error = error;
        return tiny_integral;
    }
    /******************** D项计算 ********************/
    float derivative = error - last_error;
    filtered_derivative = 0.9f * filtered_derivative + 0.1f * derivative;
    last_error = error;
    /******************** PD+微小积分输出 ********************/
    float output = MOTO_A_DISTANCE_KP * error - MOTO_A_DISTANCE_KD * filtered_derivative + tiny_integral;
    /******************** 输出限幅 ********************/
    if (output >  MOTO_A_DISTANCE_OUT_MAX)  output =  MOTO_A_DISTANCE_OUT_MAX;
    if (output < -MOTO_A_DISTANCE_OUT_MAX)  output = -MOTO_A_DISTANCE_OUT_MAX;
    /******************** 输出浮点 ********************/
    return output;
}
/************************************************************************************
直流电机B路程PD+微小积分（浮点输出）
************************************************************************************/
float PID_moto_B_distance(float target,float moto_B_distance)
{
    /******************** 静态状态变量 ********************/
    static float last_error = 0.0f;
    static float filtered_derivative = 0.0f;
    static float tiny_integral = 0.0f;
    /******************** 复位处理（加在这里，函数最开头） ********************/
    if(pid_moto_B_distance_reset)
    {
        last_error = 0.0f;
        filtered_derivative = 0.0f;
        tiny_integral = 0.0f;
        pid_moto_B_distance_reset = 0;
        return 0.0f;
    }
    /******************** 误差项计算 ****************/
    float error = target - moto_B_distance;
    /******************** 微小积分项计算 ********************/
    if (fabs(error) < MOTO_B_DISTANCE_DEADBAND)
    {
        tiny_integral *= MOTO_B_DISTANCE_TINY_INTEGRAL_DEADBAND_DECAY;
    }
    else if (fabs(error) < MOTO_B_DISTANCE_TINY_INTEGRAL_TH)
    {
        tiny_integral += MOTO_B_DISTANCE_TINY_INTEGRAL_KI * error;
        if (tiny_integral >  MOTO_B_DISTANCE_TINY_INTEGRAL_MAX)  tiny_integral =  MOTO_B_DISTANCE_TINY_INTEGRAL_MAX;
        if (tiny_integral < -MOTO_B_DISTANCE_TINY_INTEGRAL_MAX)  tiny_integral = -MOTO_B_DISTANCE_TINY_INTEGRAL_MAX;
    }
    else
    {
        tiny_integral *= MOTO_B_DISTANCE_TINY_INTEGRAL_DECAY;
    }
    /******************** 死区处理 ********************/
    if (fabs(error) < MOTO_B_DISTANCE_DEADBAND)
    {
        last_error = error;
        return tiny_integral;
    }
    /******************** D项计算 ********************/
    float derivative = error - last_error;
    filtered_derivative = 0.9f * filtered_derivative + 0.1f * derivative;
    last_error = error;
    /******************** PD+微小积分输出 ********************/
    float output = MOTO_B_DISTANCE_KP * error - MOTO_B_DISTANCE_KD * filtered_derivative + tiny_integral;
    /******************** 输出限幅 ********************/
    if (output >  MOTO_B_DISTANCE_OUT_MAX)  output = MOTO_B_DISTANCE_OUT_MAX;
    if (output < -MOTO_B_DISTANCE_OUT_MAX) output = -MOTO_B_DISTANCE_OUT_MAX;
    /******************** 输出浮点 ********************/
    return output;
}
/************************************************************************************
直流电机A速度PI+前馈（整形输出）
************************************************************************************/
int PID_moto_A_speed(float target, float moto_A_speed)
{
    static float integral = 0.0f;
    /******************** 复位处理（加在这里） ********************/
    if(pid_moto_A_speed_reset)
    {
        integral = 0.0f;
        pid_moto_A_speed_reset = 0;
        return 0;
    }
    float output = 0.0f;
    float error = 0.0f;
    /******************** 1. P ********************/
    error = target - moto_A_speed;
    /******************** 2. I ********************/
    float previous = integral;
    integral += error;
    if (integral >  MOTO_A_SPEED_I_MAX) integral =  MOTO_A_SPEED_I_MAX;
    if (integral < -MOTO_A_SPEED_I_MAX) integral = -MOTO_A_SPEED_I_MAX;
    /******************** 3. PI + 前馈 ********************/
    output = MOTO_A_SPEED_KP  * error
           + MOTO_A_SPEED_KI  * integral
           + MOTO_A_SPEED_KFF * target;
    /******************** 4. 抗积分饱和 ********************/
    bool overlimit_pos = (output >  MOTO_A_SPEED_OUT_MAX) && (error > 0);
    bool overlimit_neg = (output < -MOTO_A_SPEED_OUT_MAX) && (error < 0);
    if (overlimit_pos || overlimit_neg)
    {
        integral = previous;
    }
    /******************** 5. 输出限幅 ********************/
    if (output >  MOTO_A_SPEED_OUT_MAX) output =  MOTO_A_SPEED_OUT_MAX;
    if (output < -MOTO_A_SPEED_OUT_MAX) output = -MOTO_A_SPEED_OUT_MAX;
    /******************** 6. 整形输出 ********************/
    return (int)output;
}
/************************************************************************************
直流电机B速度PI+前馈（整形输出）
************************************************************************************/
int PID_moto_B_speed(float target, float moto_B_speed)
{
    static float integral = 0.0f;
    /******************** 复位处理（加在这里） ********************/
    if(pid_moto_B_speed_reset)
    {
        integral = 0.0f;
        pid_moto_B_speed_reset = 0;
        return 0;
    }
    float output = 0.0f;
    float error = 0.0f;
    /******************** 1. P ********************/
    error = target - moto_B_speed;
    /******************** 2. I ********************/
    float previous = integral;
    integral += error;
    if (integral >  MOTO_B_SPEED_I_MAX) integral =  MOTO_B_SPEED_I_MAX;
    if (integral < -MOTO_B_SPEED_I_MAX) integral = -MOTO_B_SPEED_I_MAX;
    /******************** 3. PI + 前馈 ********************/
    output = MOTO_B_SPEED_KP  * error
           + MOTO_B_SPEED_KI  * integral
           + MOTO_B_SPEED_KFF * target;
    /******************** 4. 抗积分饱和 ********************/
    bool overlimit_pos = (output >  MOTO_B_SPEED_OUT_MAX) && (error > 0);
    bool overlimit_neg = (output < -MOTO_B_SPEED_OUT_MAX) && (error < 0);
    if (overlimit_pos || overlimit_neg)
    {
        integral = previous;
    }
    /******************** 5. 输出限幅 ********************/
    if (output >  MOTO_B_SPEED_OUT_MAX) output =  MOTO_B_SPEED_OUT_MAX;
    if (output < -MOTO_B_SPEED_OUT_MAX) output = -MOTO_B_SPEED_OUT_MAX;
    /******************** 6. 整形输出 ********************/
    return (int)output;
}
