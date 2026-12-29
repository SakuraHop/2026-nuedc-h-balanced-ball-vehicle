#include "sys.h"

static uint32_t t;
volatile uint32_t system_ticks;
volatile int time_flag;
volatile float elapsed_time;
int ctrl1=0,ctrl2=0,ctrl3=0,ctrl4=0,ctrl5=0,ctrl6=0,ctrl7=0,ctrl8=0,ctrl9=0,ctrl10=0,ctrl11=0,ctrl12=0;
int MOTOA=0,MOTOB=0;
volatile int distance_speed_flag=0,yaw_angle_omega_flag=0,yaw_angle_omega_and_speed_flag=0,gray_yaw_omega_flag=0,yaw_angle_omega_and_distance_speed_flag=0;

volatile float target_distance_A=0,target_distance_B=0,target_speed_A=0,target_speed_B=0,target_yaw=0;

/********************* 灰度循迹软起动变量 *********************/
volatile float gray_ramp_speed_A = 0.0f;
volatile float gray_ramp_speed_B = 0.0f;

static uint8_t gray_ramp_cnt = 0;
#define GRAY_RAMP_STEP    10.0f    // 每100ms增加的量，调大加速快，调小更柔


/* Called while interrupts are masked when accepting a new task. */
void reset_drive(void)
{
    distance_speed_flag = yaw_angle_omega_flag = gray_yaw_omega_flag = 2;
    yaw_angle_omega_and_speed_flag = yaw_angle_omega_and_distance_speed_flag = 2;
    time_flag = 0;
    elapsed_time = 0;
    t = 0;
    distance_key = 0;
    Total_Distance_A = Total_Distance_B = 0;
    target_speed_A = target_speed_B = 0;
    gray_ramp_speed_A = gray_ramp_speed_B = 0;
    gray_ramp_cnt = 0;
    MOTOA = MOTOB = 0;
    pid_moto_A_speed_reset = pid_moto_B_speed_reset = 1;
    pid_moto_A_distance_reset = pid_moto_B_distance_reset = 1;
    pid_imu_angle_reset = pid_imu_speed_reset = pid_gray_reset = 1;
    moto_control(0, 0);
}

void sys_init(void)
{
    SYSCFG_DL_init();
    /* SysConfig enables TX interrupts at reset, before any bytes are queued. */
    DL_UART_Main_disableInterrupt(UART_1_INST, DL_UART_MAIN_INTERRUPT_TX);
    DL_UART_Main_disableInterrupt(UART_3_INST, DL_UART_MAIN_INTERRUPT_TX);
    DL_UART_Main_disableInterrupt(UART_4_INST, DL_UART_MAIN_INTERRUPT_TX);
    NVIC_ClearPendingIRQ(TIMG_12_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(TIMG_14_INST_INT_IRQN);
    
    NVIC_ClearPendingIRQ(UART_0_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(UART_1_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(UART_7_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(UART_3_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(UART_5_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(UART_4_INST_INT_IRQN);
    NVIC_ClearPendingIRQ(TIMG_7_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMG_12_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMG_14_INST_INT_IRQN);
    
    NVIC_EnableIRQ(UART_0_INST_INT_IRQN);               //使能无线调试串口
    NVIC_EnableIRQ(UART_1_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_7_INST_INT_IRQN); 
    NVIC_EnableIRQ(UART_3_INST_INT_IRQN);               //z轴陀螺仪
    NVIC_EnableIRQ(UART_4_INST_INT_IRQN);
    NVIC_EnableIRQ(UART_5_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMG_7_INST_INT_IRQN);
}
void oled_show(void)
{
    /* Refresh one row per call so the foreground can continue handling tasks. */
    static unsigned row;
    switch (row) {
    case 0:
        OLED_ShowNum(0, 0, task, 3, 8);
        OLED_ShowNum(20, 0, active_task, 2, 8);
        break;
    case 1: OLED_ShowFloat(0, 1, parameter, 6, 2, 8); break;
    case 2: OLED_ShowFloat(0, 2, yaw_angle, 7, 1, 8); break;
    case 3: OLED_ShowFloat(0, 3, elapsed_time, 8, 2, 8); break;
    case 4: OLED_ShowFloat(0, 4, shuiping_angle, 8, 2, 8); break;
    case 5:
        OLED_ShowNum(0, 6, vision_y, 5, 8);
        OLED_ShowNum(32, 6, vision_flag, 2, 8);
        break;
    }
    row = (row + 1) % 6;
}
/********************* feedback采样定时器 *********************/
void TIMG_12_INST_IRQHandler(void)
{
    switch( DL_TimerG_getPendingInterrupt(TIMG_12_INST) )
    {
        case DL_TIMER_IIDX_ZERO:
            ++system_ticks;
            key_tick();
            yaw_tick();
            if (time_flag) elapsed_time = (float)(++t) / Control_Frequency;
            get_distance_velocity();
            get_calc_deviation();
            break;
        default:
            break;
    }
}
/********************* feedback闭环定时器 *********************/
void TIMG_14_INST_IRQHandler(void)
{
    switch( DL_TimerG_getPendingInterrupt(TIMG_14_INST) )
    {
        case DL_TIMER_IIDX_ZERO:
            /********************* 位置串速度闭环输出控制(双环，定距定速位移) *********************/
            if(distance_speed_flag==1)
            {
                ctrl1 = PID_moto_A_speed(PID_moto_A_distance(target_distance_A,Total_Distance_A),Velocity_A);
                ctrl2 = PID_moto_B_speed(PID_moto_B_distance(target_distance_B,Total_Distance_B),Velocity_B);
                MOTOA=ctrl1;
                MOTOB=ctrl2;
            }
            else if(distance_speed_flag==0)
            {
                MOTOA=0;
                MOTOB=0;
                pid_moto_A_distance_reset=1;
                pid_moto_A_speed_reset=1;
                pid_moto_B_distance_reset=1;
                pid_moto_B_speed_reset=1;
                PID_moto_A_speed(PID_moto_A_distance(target_distance_A, Total_Distance_A), Velocity_A);
                PID_moto_B_speed(PID_moto_B_distance(target_distance_B, Total_Distance_B), Velocity_B);
                distance_speed_flag=2;
            }
            /********************* 偏航角度串偏航角速度闭环输出控制(双环，定向定速自转) *********************/
            if (yaw_angle_omega_flag == 1 && !yaw_valid())
            {
                MOTOA = MOTOB = 0;
                pid_imu_angle_reset = pid_imu_speed_reset = 1;
            }
            else if(yaw_angle_omega_flag==1)
            {
                ctrl3 = PID_imu_speed(PID_imu_angle(target_yaw, yaw_angle),yaw_omega);
                MOTOA=-ctrl3;
                MOTOB= ctrl3;
            }
            else if(yaw_angle_omega_flag==0)
            {
                MOTOA=0;
                MOTOB=0;
                pid_imu_angle_reset=1;
                pid_imu_speed_reset=1;
                PID_imu_speed(PID_imu_angle(target_yaw,yaw_angle),yaw_omega);
                yaw_angle_omega_flag=2;
            }
            /********************* 灰度值串偏航角速度并速度闭环输出控制(三环，定线定速循迹) *********************/
            if (gray_yaw_omega_flag == 1 && (gray_lost_flag || !yaw_valid())) {
                MOTOA = MOTOB = 0;
                gray_ramp_speed_A = gray_ramp_speed_B = 0;
                gray_ramp_cnt = 0;
                pid_gray_reset = pid_imu_speed_reset = 1;
                pid_moto_A_speed_reset = pid_moto_B_speed_reset = 1;
            }
            else if(gray_yaw_omega_flag==1)
            {
                // ---- 软起动：每10ms斜坡逼近目标速度 ----
                if(++gray_ramp_cnt >= 10)      // TIMG14 为 100 Hz，10 次为 100 ms
                {
                    gray_ramp_cnt = 0;
                    
                    // A轮斜坡
                    if(gray_ramp_speed_A < target_speed_A)
                        gray_ramp_speed_A += GRAY_RAMP_STEP;
                    else if(gray_ramp_speed_A > target_speed_A)
                        gray_ramp_speed_A -= GRAY_RAMP_STEP;  // 目标降速时也跟着减
                    
                    // B轮斜坡
                    if(gray_ramp_speed_B < target_speed_B)
                        gray_ramp_speed_B += GRAY_RAMP_STEP;
                    else if(gray_ramp_speed_B > target_speed_B)
                        gray_ramp_speed_B -= GRAY_RAMP_STEP;
                    
                    // 钳位，防止浮点误差导致永远差一点点
                    if(fabsf(gray_ramp_speed_A - target_speed_A) < GRAY_RAMP_STEP)
                        gray_ramp_speed_A = target_speed_A;
                    if(fabsf(gray_ramp_speed_B - target_speed_B) < GRAY_RAMP_STEP)
                        gray_ramp_speed_B = target_speed_B;
                }
                
                // ---- 用斜坡速度送进速度环 ----
                ctrl4 = PID_imu_speed(PID_gray(gray_feedback), yaw_omega);
                ctrl5 = PID_moto_A_speed(gray_ramp_speed_A, Velocity_A);
                ctrl6 = PID_moto_B_speed(gray_ramp_speed_B, Velocity_B);
                MOTOA = -ctrl4 + ctrl5;
                MOTOB =  ctrl4 + ctrl6;
            }
            else if(gray_yaw_omega_flag==0)
            {
                MOTOA = 0;
                MOTOB = 0;
                pid_gray_reset = 1;
                pid_imu_speed_reset = 1;
                PID_imu_speed(PID_gray(gray_feedback), yaw_omega);
                gray_yaw_omega_flag = 2;
                
                // ★ 关模式时重置斜坡，下次开从0开始
                gray_ramp_speed_A = 0.0f;
                gray_ramp_speed_B = 0.0f;
                gray_ramp_cnt = 0;
            }
            /********************* 偏航角度串角速度并速度闭环输出控制(三环，定向定速直行，定向差速转弯) *********************/
            if(yaw_angle_omega_and_speed_flag==1)
            {
                ctrl7 = PID_imu_speed(PID_imu_angle(target_yaw,yaw_angle),yaw_omega);
                ctrl8 = PID_moto_A_speed(target_speed_A,Velocity_A);
                ctrl9 = PID_moto_B_speed(target_speed_B,Velocity_B);
                MOTOA=-ctrl7+ctrl8;
                MOTOB= ctrl7+ctrl9;
            }
            else if(yaw_angle_omega_and_speed_flag==0)
            {
                MOTOA=0;
                MOTOB=0;
                pid_imu_angle_reset=1;
                pid_imu_speed_reset=1;
                pid_moto_A_speed_reset=1;
                pid_moto_B_speed_reset=1;
                PID_imu_speed(PID_imu_angle(target_yaw,yaw_angle),yaw_omega);
                PID_moto_A_speed(target_speed_A,Velocity_A);
                PID_moto_B_speed(target_speed_B,Velocity_B);
                yaw_angle_omega_and_speed_flag=2;
            }
            /********************* 位置串速度并偏航角度串角速度闭环输出控制(四环，高精直行) *********************/
            if(yaw_angle_omega_and_distance_speed_flag==1)
            {
                ctrl10 = PID_imu_speed(PID_imu_angle(target_yaw,yaw_angle),yaw_omega);
                ctrl11 = PID_moto_A_speed(PID_moto_A_distance(target_distance_A, Total_Distance_A), Velocity_A);
                ctrl12 = PID_moto_B_speed(PID_moto_B_distance(target_distance_B, Total_Distance_B), Velocity_B);
                MOTOA=-ctrl10+ctrl11;
                MOTOB= ctrl10+ctrl12;
            }
            else if(yaw_angle_omega_and_distance_speed_flag==0)
            {
                MOTOA=0;
                MOTOB=0;
                pid_imu_angle_reset=1;
                pid_imu_speed_reset=1;
                pid_moto_A_speed_reset=1;
                pid_moto_A_distance_reset=1;
                pid_moto_B_speed_reset=1;
                pid_moto_B_distance_reset=1;
                PID_imu_speed(PID_imu_angle(target_yaw,yaw_angle),yaw_omega);
                PID_moto_A_speed(PID_moto_A_distance(target_distance_A, Total_Distance_A), Velocity_A);
                PID_moto_B_speed(PID_moto_B_distance(target_distance_B, Total_Distance_B), Velocity_B);
                yaw_angle_omega_and_distance_speed_flag=2;
            }
            moto_control(MOTOA,MOTOB);
            break;
        default:
            break;
    }
}

