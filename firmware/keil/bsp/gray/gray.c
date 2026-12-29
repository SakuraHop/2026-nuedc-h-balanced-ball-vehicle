#include "gray.h"


/********************* 循迹环PD参数 **********************************/
#define TRACE_KP1                           18.25f         // 比例参数
#define TRACE_KP2                           22.25f         // 比例参数
#define TRACE_KD                           1.14f          // 微分参数
#define TRACE_OUT_MAX                      150.0f         // 输出限幅
/********************* 循迹环微小积分I参数 ***************************/

#define SENSOR_COUNT 8
volatile int huidu=0;
volatile float gray_feedback=0;
volatile int gray_change=0;
volatile uint8_t pid_gray_reset = 0; 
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

    gray_val &= 0xff;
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
    static uint8_t missed;
    huidu = read_gray_val();
    if (huidu) missed = 0;
    else if (missed < GRAY_LOST_TICKS) ++missed;
    gray_lost_flag = missed >= GRAY_LOST_TICKS;
    gray_feedback = gray_lost_flag ? 0.0f : calc_deviation(huidu);
}

float PID_gray(float feedback)
{
    static float last_error;
    if (pid_gray_reset) {
        last_error = 0.0f;
        pid_gray_reset = 0;
        return 0.0f;
    }
    float derivative = feedback - last_error;
    last_error = feedback;
    float kp = gray_change ? TRACE_KP2 : TRACE_KP1;
    float output = kp * feedback - TRACE_KD * derivative;
    if (output > TRACE_OUT_MAX) output = TRACE_OUT_MAX;
    if (output < -TRACE_OUT_MAX) output = -TRACE_OUT_MAX;
    return output;
}
