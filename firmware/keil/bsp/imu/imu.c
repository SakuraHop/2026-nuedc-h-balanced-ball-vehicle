#include "imu.h"
#include "uart_tx.h"
#include "wit_frame.h"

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
volatile uint8_t pid_imu_angle_reset = 0,pid_imu_speed_reset = 0;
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
static UartTx tx3;

static volatile uint8_t angle_age = IMU_EXPIRY_TICKS;
static volatile uint8_t rate_age = IMU_EXPIRY_TICKS;
static bool yaw_initialized;

void yaw_init(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    yaw_last = yaw_real_angle;
    yaw_initialized = angle_age < IMU_EXPIRY_TICKS;
    yaw_angle = 0;
    __set_PRIMASK(mask);
}

void yaw_tick(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    wit_age(&angle_age);
    wit_age(&rate_age);
    __set_PRIMASK(mask);
}

bool yaw_valid(void)
{
    return angle_age < IMU_EXPIRY_TICKS && rate_age < IMU_EXPIRY_TICKS;
}

static void receive_yaw(uint8_t byte)
{
    static WitFrame frame;
    if (!wit_push(&frame, byte)) return;
    if (frame.data[1] == 0x53) {
        yaw_real_angle = wit_axis(&frame, 6, 180.0f);
        if (yaw_initialized) {
            float delta = yaw_real_angle - yaw_last;
            if (delta >  180.0f) delta -= 360.0f;
            if (delta < -180.0f) delta += 360.0f;
            yaw_angle += delta;
        }
        yaw_last = yaw_real_angle;
        yaw_initialized = true;
        angle_age = 0;
    } else if (frame.data[1] == 0x52) {
        yaw_omega = wit_axis(&frame, 6, 2000.0f);
        rate_age = 0;
    }
}

bool UART_3_SendCmd(const uint8_t *cmd, uint8_t len)
{
    return uart_start(UART_3_INST, &tx3, cmd, len);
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
    switch (DL_UART_getPendingInterrupt(UART_3_INST))
    {
        case DL_UART_IIDX_RX:
            receive_yaw(DL_UART_Main_receiveData(UART_3_INST));
            break;
        case DL_UART_IIDX_TX:
            uart_continue(UART_3_INST, &tx3);
            break;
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
    float previous = integral;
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
        integral = previous;
    }
    /******************** 5. 输出限幅 ********************/
    if (output >  IMU_SPEED_OUT_MAX) output =  IMU_SPEED_OUT_MAX;
    if (output < -IMU_SPEED_OUT_MAX) output = -IMU_SPEED_OUT_MAX;
    /******************** 6. 输出整形 ********************/
    return (int)output;
}
