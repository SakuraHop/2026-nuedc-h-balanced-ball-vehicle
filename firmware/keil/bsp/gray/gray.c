#include "gray.h"


/********************* 循迹环PD参数 **********************************/
#define TRACE_KP1                           18.25f         // 比例参数
#define TRACE_KP2                           22.25f         // 比例参数
#define TRACE_KD                           1.14f          // 微分参数
#define TRACE_OUT_MAX                      150.0f         // 输出限幅
#define TRACE_DEADBAND                     0           // 死区生效范围 0-0.08
/********************* 循迹环微小积分I参数 ***************************/
#define TRACE_TINY_INTEGRAL_KI             0.00f          // 微小积分参数
#define TRACE_TINY_INTEGRAL_MAX            0          // 微小积分限幅
#define TRACE_TINY_INTEGRAL_TH             0           // 仅补0.08°-1.6°的误差，超过1.0°不积分
#define TRACE_TINY_INTEGRAL_DECAY          0          // 动态过程积分衰减系数
#define TRACE_TINY_INTEGRAL_DEADBAND_DECAY 0         // 死区积分衰减系数

#define SENSOR_COUNT 8
int huidu=0;
volatile float gray_feedback=0;
int gray_change=0;
uint8_t pid_gray_reset = 0; 
volatile uint8_t gray_lost_flag = 0;
static const float sensor_weight[SENSOR_COUNT] = {4.0f, 3.2f, 2.4f, 0.8f, -0.8f,  -2.4f,  -3.2f,  -4.0f};

int read_gray_val(void)
{
    int val = 0;
    val |= ((DL_GPIO_readPins(GRAY_A_PORT, GRAY_A_L1_PIN) ? 1 : 0) << 0);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_L2_PIN) ? 1 : 0) << 1);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_L3_PIN) ? 1 : 0) << 2);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_L4_PIN) ? 1 : 0) << 3);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_R4_PIN) ? 1 : 0) << 4);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_R3_PIN) ? 1 : 0) << 5);
    val |= ((DL_GPIO_readPins(GRAY_B_PORT, GRAY_B_R2_PIN) ? 1 : 0) << 6);
    val |= ((DL_GPIO_readPins(GRAY_A_PORT, GRAY_A_R1_PIN) ? 1 : 0) << 7);
    return (~val) & 0xFF;
}
float calc_deviation(int gray_val)
{
    static float last_deviation = 0.0f;

    if (gray_val == 0)
    {
        return last_deviation;  // 丢线→返回上次值
    }

    float sum_weighted = 0.0f;
    float sum_active   = 0.0f;
    for (int i = 0; i < SENSOR_COUNT; i++)
    {
        if (gray_val & (1 << i))
        {
            sum_weighted += sensor_weight[i];
            sum_active   += 1.0f;
        }
    }

    last_deviation = sum_weighted / sum_active;  // 正常时更新记忆
    return last_deviation;
}
void get_calc_deviation(void)
{
    huidu=read_gray_val();
    gray_feedback=calc_deviation(huidu);
}

float PID_gray(float gray_feedback)
{
    /******************** 静态状态变量 ********************/
    static float last_error = 0.0f;
    static float filtered_derivative = 0.0f;
    static float tiny_integral = 0.0f;
    float output=0;
     /******************** 复位处理 ********************/
    if(pid_gray_reset)
    {
        last_error = 0.0f;

        pid_gray_reset = 0;
        return 0.0f;
    }
    /******************** 误差项计算 ****************/
    float error = gray_feedback;
    /******************** 微小积分项计算 ********************/

    /******************** D项计算 ********************/
    float derivative = error - last_error;
    last_error = error;
    /******************** PD+微小积分输出 ********************/
    if(gray_change==0)
    {
        output = TRACE_KP1 * error - TRACE_KD * derivative;
    }
    if(gray_change==1)
    {
        output = TRACE_KP2 * error - TRACE_KD * derivative;
    }
    /******************** 输出限幅 ********************/
    if (output > TRACE_OUT_MAX)  output = TRACE_OUT_MAX;
    if (output < -TRACE_OUT_MAX) output = -TRACE_OUT_MAX;
    /******************** 输出浮点 ********************/
    return output;
}
