#include "imu.h"

/********************* 偏航角度环PD参数 **********************************/
#define YAW_ANGLE_KP                     15.25f         // 比例参数
#define YAW_ANGLE_KD                     0.94f          // 微分参数
#define YAW_ANGLE_OUT_MAX                100.0f          // 输出限幅
#define YAW_ANGLE_DEADBAND               0.08f          // 死区生效范围 0-0.08
/********************* 偏航角度环微小积分I参数 ***************************/
#define YAW_TINY_INTEGRAL_KI             0.4f           // 微小积分参数
#define YAW_TINY_INTEGRAL_MAX            25.0f          // 微小积分限幅
#define YAW_TINY_INTEGRAL_TH             1.6f           // 仅补0.08°-1.6°的误差，超过1.0°不积分
#define YAW_TINY_INTEGRAL_DECAY          0.01f          // 动态过程积分衰减系数
#define YAW_TINY_INTEGRAL_DEADBAND_DECAY 0.001f         // 死区积分衰减系数
/********************* 偏航角速度环参数PI ********************************/
#define IMU_SPEED_KP                     0.985f         // 比例参数
#define IMU_SPEED_KI                     0.106f         // 积分参数
#define IMU_SPEED_KFF                    1.470f         // 前馈参数
#define IMU_SPEED_I_MAX                  450.0f         // 积分限幅
#define IMU_SPEED_OUT_MAX                450.0f         // 输出限幅

/************************************************************************************
YAW相关数据
************************************************************************************/
volatile float yaw_angle=0,yaw_omega=0;//偏航角度、角速度
volatile float yaw_real_angle = 0;
volatile float yaw_last = 0;
/************************************************************************************
YAW角度、角速度PID复位标志位
************************************************************************************/
uint8_t pid_imu_angle_reset = 0,pid_imu_speed_reset = 0;
/************************************************************************************
HWT101复位校准指令
************************************************************************************/
uint8_t unlock_register[]  = {0xFF, 0xAA, 0x69, 0x88, 0xB5, 0x0D, 0x0A};//HWT101解锁
uint8_t reset_z_axis   []  = {0xFF, 0xAA, 0x76, 0x00, 0x00, 0x0D, 0x0A};//HWT101复位
uint8_t align_z_axis   []  = {0xFF, 0xAA, 0x48, 0x01, 0x00, 0x0D, 0x0A};//HWT101校准
uint8_t save_settings  []  = {0xFF, 0xAA, 0x00, 0x00, 0x00, 0x0D, 0x0A};//HWT101保存
/************************************************************************************
uart3发送端相关变量
************************************************************************************/
static const uint8_t *tx_ptr3 = NULL;
static uint8_t tx_idx3 = 0;
static uint8_t tx_len3 = 0;
static uint8_t tx_buf3[32];

void yaw_init(void)
{
    yaw_last = yaw_real_angle;
    yaw_angle = 0;
}
/************************************************************************************
HWT101数据解算获取
************************************************************************************/
uint8_t CalculateChecksum(uint8_t *data, uint16_t length, uint8_t type) 
{
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < length; i++)
	{
        checksum += data[i];
    }
    return checksum;
}
void ParseAndPrintData(uint8_t *data, uint16_t length) 
{
    if (length == 11)
	{
        uint8_t checksum = CalculateChecksum(data, length - 1, data[1]);
        if (checksum != data[length - 1])
		{
            return;
        }
        if (data[0] == 0x55 && data[1] == 0x53)
		{
            uint8_t yaw_l = data[6];
            uint8_t yaw_h = data[7];
            int16_t yaw = (int16_t)((yaw_h << 8) | yaw_l);
            yaw_real_angle = ((float)yaw / 32768.0f) * 180.0f;
            float delta = yaw_real_angle - yaw_last;
            if (delta >  180.0f)  delta -= 360.0f;
            if (delta < -180.0f)  delta += 360.0f;
            yaw_angle += delta;
            yaw_last   = yaw_real_angle;
        }
		else if (data[0] == 0x55 && data[1] == 0x52)
		{
            uint8_t gyroz_l = data[6];
            uint8_t gyroz_h = data[7];
            int16_t gyroz = (int16_t)((gyroz_h << 8) | gyroz_l);
            float omega = ((float)gyroz / 32768.0f) * 2000.0f;
			if (omega > 2000.0f)
			{
				omega -= 4000.0f;
			}
			else if (omega < -2000.0f)
			{
				omega += 4000.0f;
			}
            yaw_omega = omega;
        }
    }
}
/************************************************************************************
串口3数据发送
************************************************************************************/
bool UART_3_SendCmd(const uint8_t *cmd, uint8_t len)
{
    if (tx_ptr3 != NULL)
    {
        return false;
    }
    if (len > sizeof(tx_buf3)) len = sizeof(tx_buf3);
    memcpy(tx_buf3, cmd, len);
    tx_ptr3 = tx_buf3;
    tx_len3 = len;
    tx_idx3 = 0;
    DL_UART_Main_enableInterrupt(UART_3_INST, DL_UART_MAIN_INTERRUPT_TX);
    DL_UART_Main_transmitData(UART_3_INST, tx_ptr3[0]);
    tx_idx3 = 1;
    return true;
}
/************************************************************************************
复位HWT101
************************************************************************************/
void reset_HWT101(void)
{
    UART_3_SendCmd(unlock_register, 7);
    delay_ms(200);
    UART_3_SendCmd(reset_z_axis, 7);
    delay_ms(200);
    UART_3_SendCmd(save_settings, 7);
    delay_ms(200);
}
/************************************************************************************
校准HWT101
************************************************************************************/
void align_HWT101(void)
{
    UART_3_SendCmd(unlock_register, 7);
    delay_ms(200);
    UART_3_SendCmd(align_z_axis, 7);
    delay_ms(500);
    UART_3_SendCmd(save_settings, 7);
    delay_ms(20000);
}
/************************************************************************************
串口3中断函数
************************************************************************************/
void UART_3_INST_IRQHandler(void)
{
    static uint8_t rx_buffer[11];
    static uint8_t rx_index = 0;
    static uint8_t state = 0;
    switch (DL_UART_getPendingInterrupt(UART_3_INST))
    {
        case DL_UART_IIDX_RX:
        {
            uint8_t data = DL_UART_Main_receiveData(UART_3_INST);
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
                    ParseAndPrintData(rx_buffer, 11);
                    rx_index = 0;
                    state = 0;
                }
            }
            break;
        }
        case DL_UART_IIDX_TX:
        {
            if (tx_ptr3 != NULL && tx_idx3 < tx_len3)
            {
                DL_UART_Main_transmitData(UART_3_INST, tx_ptr3[tx_idx3++]);
                if (tx_idx3 >= tx_len3)
                {
                    tx_ptr3 = NULL;
                    DL_UART_Main_disableInterrupt(UART_3_INST,DL_UART_MAIN_INTERRUPT_TX);
                }
            }
            break;
        }
        default:
            break;
    }
}
/************************************************************************************
YAW角度环
************************************************************************************/
float PID_imu_angle(float target, float imu_angle)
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
    float error = target - imu_angle;
    /******************** 微小积分项计算 ********************/
    if (fabs(error) < YAW_ANGLE_DEADBAND)
    {
        tiny_integral *= YAW_TINY_INTEGRAL_DEADBAND_DECAY;
    }
    else if (fabs(error) < YAW_TINY_INTEGRAL_TH)
    {
        tiny_integral += YAW_TINY_INTEGRAL_KI * error;
        if (tiny_integral >  YAW_TINY_INTEGRAL_MAX)  tiny_integral =  YAW_TINY_INTEGRAL_MAX;
        if (tiny_integral < -YAW_TINY_INTEGRAL_MAX)  tiny_integral = -YAW_TINY_INTEGRAL_MAX;
    }
    else
    {
        tiny_integral *= YAW_TINY_INTEGRAL_DECAY;
    }
    /******************** 死区处理 ********************/
    if (fabs(error) < YAW_ANGLE_DEADBAND)
    {
        last_error = error;
        return tiny_integral;
    }
    /******************** D项计算 ********************/
    float derivative = error - last_error;
    filtered_derivative = 0.9f * filtered_derivative + 0.1f * derivative;
    last_error = error;
    /******************** PD+微小积分输出 ********************/
    float output = YAW_ANGLE_KP * error - YAW_ANGLE_KD * filtered_derivative + tiny_integral;
    /******************** 输出限幅 ********************/
    if (output > YAW_ANGLE_OUT_MAX)  output = YAW_ANGLE_OUT_MAX;
    if (output < -YAW_ANGLE_OUT_MAX) output = -YAW_ANGLE_OUT_MAX;
    /******************** 输出浮点 ********************/
    return output;
}
/************************************************************************************
YAW角速度环
************************************************************************************/
int PID_imu_speed(float target, float imu_speed)
{
    static float integral = 0.0f;
    /******************** 复位处理 ********************/
    if(pid_imu_speed_reset)
    {
        integral = 0.0f;
        pid_imu_speed_reset = 0;
        return 0;
    }
    float output = 0.0f;
    float error = 0.0f;
    /******************** 1. P ********************/
    error = target - imu_speed;
    /******************** 2. I ********************/
    integral += error;
    if (integral >  IMU_SPEED_I_MAX) integral =  IMU_SPEED_I_MAX;
    if (integral < -IMU_SPEED_I_MAX) integral = -IMU_SPEED_I_MAX;
    /******************** 3. PI + 前馈 ********************/
    output = IMU_SPEED_KP  * error
           + IMU_SPEED_KI  * integral
           + IMU_SPEED_KFF * target;
    /******************** 4. 抗积分饱和 ********************/
    bool overlimit_pos = (output >  IMU_SPEED_OUT_MAX) && (error > 0);
    bool overlimit_neg = (output < -IMU_SPEED_OUT_MAX) && (error < 0);
    if (overlimit_pos || overlimit_neg)
    {
        integral -= error;
    }
    /******************** 5. 输出限幅 ********************/
    if (output >  IMU_SPEED_OUT_MAX) output =  IMU_SPEED_OUT_MAX;
    if (output < -IMU_SPEED_OUT_MAX) output = -IMU_SPEED_OUT_MAX;
    /******************** 6. 输出整形 ********************/
    return (int)output;
}
