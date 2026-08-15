#include "jy61p.h"
float ball_angle=0;
int target=0;
float acc_car=0;

/********************* 偏航角度环PD参数 **********************************/
#define ROLL_ANGLE_KP                     1.0f         // 比例参数
#define ROLL_ANGLE_KD                     0.4f          // 微分参数
#define ROLL_ANGLE_OUT_MAX                3.5          // 输出限幅
#define ROLL_ANGLE_DEADBAND               0          // 死区生效范围 0-0.08
/********************* 偏航角度环微小积分I参数 ***************************/
#define ROLL_TINY_INTEGRAL_KI             0.0f           // 微小积分参数
#define ROLL_TINY_INTEGRAL_MAX            0.0f          // 微小积分限幅
#define ROLL_TINY_INTEGRAL_TH             0           // 仅补0.08°-1.6°的误差，超过1.0°不积分
#define ROLL_TINY_INTEGRAL_DECAY          0          // 动态过程积分衰减系数
#define ROLL_TINY_INTEGRAL_DEADBAND_DECAY 0         // 死区积分衰减系数
/********************* 偏航角度环PD参数 **********************************/
#define BALL_ANGLE_KP                     0.17f         // 比例参数
#define BALL_ANGLE_KD                     9.8f          // 微分参数
#define BALL_ANGLE_OUT_MAX                4.5          // 输出限幅
#define BALL_ANGLE_OUT_MIN               -6.5          // 输出限幅
#define BALL_ANGLE_DEADBAND               0          // 死区生效范围 0-0.08
/********************* 偏航角度环微小积分I参数 ***************************/
#define BALL_TINY_INTEGRAL_KI             0.0f           // 微小积分参数
#define BALL_TINY_INTEGRAL_MAX            0          // 微小积分限幅
#define BALL_TINY_INTEGRAL_TH             0           // 仅补0.08°-1.6°的误差，超过1.0°不积分
#define BALL_TINY_INTEGRAL_DECAY          0          // 动态过程积分衰减系数
#define BALL_TINY_INTEGRAL_DEADBAND_DECAY 0         // 死区积分衰减系数

volatile float pitch_angle=0,pitch_omega=0,bldc_speed=0;//俯仰角度、角速度
/************************************************************************************
JY61p数据解算获取
************************************************************************************/
uint8_t CalculateChecksum2(uint8_t *data, uint16_t length, uint8_t type) 
{
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < length; i++)
	{
        checksum += data[i];
    }
    return checksum;
}
void ParseAndPrintData2(uint8_t *data, uint16_t length) 
{
    if (length == 11)
	{
        uint8_t checksum = CalculateChecksum2(data, length - 1, data[1]);
        if (checksum != data[length - 1])
		{
            return;
        }
        if (data[0] == 0x55 && data[1] == 0x53)
		{
            uint8_t pitch_l = data[4];
            uint8_t pitch_h = data[5];
            int16_t pitch = (int16_t)((pitch_h << 8) | pitch_l);
            pitch_angle = ((float)pitch / 32768.0f) * 180.0f;
        }
		else if (data[0] == 0x55 && data[1] == 0x52)
		{
            uint8_t gyroy_l = data[4];
            uint8_t gyroy_h = data[5];
            int16_t gyroy = (int16_t)((gyroy_h << 8) | gyroy_l);
            float omega = ((float)gyroy / 32768.0f) * 2000.0f;
			if (omega > 2000.0f)
			{
				omega -= 4000.0f;
			}
			else if (omega < -2000.0f)
			{
				omega += 4000.0f;
			}
            pitch_omega = omega;
        }
    }
}
/************************************************************************************
串口7中断函数
************************************************************************************/
void UART_7_INST_IRQHandler(void)
{
    static uint8_t rx_buffer[11];
    static uint8_t rx_index = 0;
    static uint8_t state = 0;
    switch (DL_UART_getPendingInterrupt(UART_7_INST))
    {
        case DL_UART_IIDX_RX:
        {
            uint8_t data = DL_UART_Main_receiveData(UART_7_INST);
            if (state == 0)
            {
                if (data == 0x55)
                {
                    rx_buffer[0] = data;
                    rx_index = 1;
                    state = 1;
                }
            }
            else if (state == 1)
            {
                rx_buffer[rx_index++] = data;
                if (rx_index == 2 && rx_buffer[1] != 0x53 && rx_buffer[1] != 0x52)
                {
                    if (rx_buffer[1] == 0x55)
                    {
                        rx_index = 1;
                    }
                    else
                    {
                        state = 0;
                        rx_index = 0;
                    }
                }
                else if (rx_index == 11)
                {
                    ParseAndPrintData2(rx_buffer, 11);
                    rx_index = 0;
                    state = 0;
                }
            }
            break;
        }
        default:
            break;
    }
}
uint8_t CalculateChecksum3(uint8_t *data, uint16_t length, uint8_t type) 
{
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < length; i++)
	{
        checksum += data[i];
    }
    return checksum;
}
void ParseAndPrintData3(uint8_t *data, uint16_t length) 
{
    if (length == 11)
	{
        uint8_t checksum = CalculateChecksum3(data, length - 1, data[1]);
        if (checksum != data[length - 1])
		{
            return;
        }
        if (data[0] == 0x55 && data[1] == 0x51)
		{
            uint8_t acc_l = data[4];
            uint8_t acc_h = data[5];
            int16_t acc = (int16_t)((acc_h << 8) | acc_l);
            acc_car = ((float)acc / 32768.0f) * 16.0f;
        }
    }
}
/************************************************************************************
串口7中断函数
************************************************************************************/
void UART_5_INST_IRQHandler(void)
{
    static uint8_t rx_buffer[11];
    static uint8_t rx_index = 0;
    static uint8_t state = 0;
    switch (DL_UART_getPendingInterrupt(UART_5_INST))
    {
        case DL_UART_IIDX_RX:
        {
            uint8_t data = DL_UART_Main_receiveData(UART_5_INST);
            if (state == 0)
            {
                if (data == 0x55)
                {
                    rx_buffer[0] = data;
                    rx_index = 1;
                    state = 1;
                }
            }
            else if (state == 1)
            {
                rx_buffer[rx_index++] = data;
                if (rx_index == 2 && rx_buffer[1] != 0x51)
                {
                    if (rx_buffer[1] == 0x55)
                    {
                        rx_index = 1;
                    }
                    else
                    {
                        state = 0;
                        rx_index = 0;
                    }
                }
                else if (rx_index == 11)
                {
                    ParseAndPrintData3(rx_buffer, 11);
                    rx_index = 0;
                    state = 0;
                }
            }
            break;
        }
        default:
            break;
    }
}
/************************************************************************************
roll角度环
************************************************************************************/
float PID_roll_angle(float target, float roll_angle)
{
    /******************** 静态状态变量 ********************/
    static float last_error = 0.0f;
    static float filtered_derivative = 0.0f;
    static float tiny_integral = 0.0f;
    /******************** 复位处理 ********************/
    if(pid_imu_angle_reset)
    {
        last_error = 0.0f;
        filtered_derivative = 0.0f;
        tiny_integral = 0.0f;
        pid_imu_angle_reset = 0;
        return 0.0f;
    }
    /******************** 误差项计算 ****************/
    float error = roll_angle  - target;
    /******************** 微小积分项计算 ********************/
    /******************** 死区处理 ********************/
    /******************** D项计算 ********************/
    float derivative = error - last_error;
    filtered_derivative = derivative;
    last_error = error;
    /******************** PD+微小积分输出 ********************/
    float output = ROLL_ANGLE_KP * error - ROLL_ANGLE_KD * filtered_derivative;
    /******************** 输出限幅 ********************/
    if (output > ROLL_ANGLE_OUT_MAX)  output = ROLL_ANGLE_OUT_MAX;
    if (output < -ROLL_ANGLE_OUT_MAX) output = -ROLL_ANGLE_OUT_MAX;
    /******************** 输出浮点 ********************/
    return output;
}
float PID_ball_x(float target, float ball_x)
{
    static float last_error = 0.0f;
    if(pid_imu_angle_reset) { last_error = 0; pid_imu_angle_reset = 0; return 0; }

    float error = ball_x - target;
    float derivative = error - last_error;
    last_error = error;

    float kp_use = BALL_ANGLE_KP;
    float kd_use = BALL_ANGLE_KD;

    /* ★ 快到目标时提前刹车：进入25像素制动区 */
    if (fabsf(error) < 35 .0f)
    {
        kp_use = BALL_ANGLE_KP * 0.5f;      // 推力降到20%，不让球继续加速
        kd_use = BALL_ANGLE_KD * 4.0f;      // 阻尼×3，强力刹车
    }

    float output = kp_use * error + kd_use * derivative;

    if (output > BALL_ANGLE_OUT_MAX) output = BALL_ANGLE_OUT_MAX;
    if (output < BALL_ANGLE_OUT_MIN) output = BALL_ANGLE_OUT_MIN;
    return output;
}
void TIMG_7_INST_IRQHandler(void) 
{
    switch( DL_TimerG_getPendingInterrupt(TIMG_7_INST) )
    {
        case DL_TIMER_IIDX_ZERO:
            if(b==1)
            {
                if(b1==1)
                {
                    ball_angle=PID_ball_x(410,vision_x);
                }
                if(vision_x>=410)
                {
                    b1=2;
                }
                if(b1==2)
                {
                    ball_angle=PID_ball_x(170,vision_x);
                }
            }
            if(c==1)
            {
                ball_angle=PID_ball_x(293,vision_x);
            }
            if(d==1)
            {
                ball_angle=PID_ball_x(293,vision_x);
            }
            if(e==1)
            {
                ball_angle=PID_ball_x(target_x,vision_x);
            }
            bldc_speed=PID_roll_angle(13.6+shuiping_angle+ball_angle,pitch_angle)-(acc_car)*70.0f;
            Set_Speed(bldc_speed);
            break;
        default: 
            break;
    }
}