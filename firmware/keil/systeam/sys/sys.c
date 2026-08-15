#include "sys.h"

int t=0,time_flag=0;
float time=0;
int ctrl1=0,ctrl2=0,ctrl3=0,ctrl4=0,ctrl5=0,ctrl6=0,ctrl7=0,ctrl8=0,ctrl9=0,ctrl10=0,ctrl11=0,ctrl12=0;
int MOTOA=0,MOTOB=0;
int distance_speed_flag=0,yaw_angle_omega_flag=0,yaw_angle_omega_and_speed_flag=0,gray_yaw_omega_flag=0,yaw_angle_omega_and_distance_speed_flag=0;
int distance_clear_output=0;

float target_distance_A=0,target_distance_B=0,target_speed_A=0,target_speed_B=0,target_yaw=0;

/********************* 灰度循迹软起动变量 *********************/
float gray_ramp_speed_A = 0.0f;
float gray_ramp_speed_B = 0.0f;

static uint8_t gray_ramp_cnt = 0;
#define GRAY_RAMP_STEP    10.0f    // 每10ms增加的量，调大加速快，调小更柔


void sys_init(void)
{
	SYSCFG_DL_init();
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
    /*********************任务序号状态*********************/
    OLED_ShowNum(0,0,task,3,8);
    /*********************任务启动状态（启动后复位）*********************/
    OLED_ShowNum(20,0,sure,2,8);
    /*********************加权平均灰度值*********************/
    
    /*********************调参参数（整数2位，小数2位）*********************/
    OLED_ShowFloat(0,1,parameter,5,2,8);
    /*********************YAW角度（整数4位，小数2位）*********************/
    OLED_ShowFloat(0,2,0,4,1,8);
    OLED_ShowFloat(0,3,time,8,2,8);
    /*********************YAW角度（整数4位，小数2位）*********************/
    OLED_ShowFloat(0,4,shuiping_angle, 8,2,8); 

    OLED_ShowNum(0,6,vision_y,5,8); 
}
/********************* feedback采样定时器 *********************/
void TIMG_12_INST_IRQHandler(void)
{
    switch( DL_TimerG_getPendingInterrupt(TIMG_12_INST) )
    {
        case DL_TIMER_IIDX_ZERO:
            if(time_flag==1)
            {
                t++;
                time=(float)t/100.0f;
            }
            if(time_flag==0)
            {
                t=2;
            }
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
            if(yaw_angle_omega_flag==1)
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
            if(gray_yaw_omega_flag==1)
            {
                // ---- 软起动：每10ms斜坡逼近目标速度 ----
                if(++gray_ramp_cnt >= 10)      // 假设TIMG_14是1kHz，10 = 10ms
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
                    if(fabsf(gray_ramp_speed_A - target_speed_A) < GRAY_RAMP_STEP * 0.5f)
                        gray_ramp_speed_A = target_speed_A;
                    if(fabsf(gray_ramp_speed_B - target_speed_B) < GRAY_RAMP_STEP * 0.5f)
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

