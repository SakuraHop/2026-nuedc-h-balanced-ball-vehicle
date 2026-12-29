#include "jy61p.h"
#include "wit_frame.h"

#define ROLL_ANGLE_KP       1.0f
#define ROLL_ANGLE_KD       0.4f
#define ROLL_ANGLE_OUT_MAX  3.5f
#define BALL_ANGLE_KP       0.17f
#define BALL_ANGLE_KD       9.8f
#define BALL_ANGLE_OUT_MAX  4.5f
#define BALL_ANGLE_OUT_MIN -6.5f

volatile float pitch_angle, pitch_omega, acc_car;
static volatile uint8_t pitch_age = IMU_EXPIRY_TICKS;
static volatile uint8_t acc_age = IMU_EXPIRY_TICKS;
static bool swing_return, roll_primed, ball_primed;
static float last_roll_error, last_ball_error;
static float ball_angle;

void UART_7_INST_IRQHandler(void)
{
    static WitFrame frame;
    if (DL_UART_getPendingInterrupt(UART_7_INST) != DL_UART_IIDX_RX) return;
    if (!wit_push(&frame, DL_UART_Main_receiveData(UART_7_INST))) return;
    if (frame.data[1] == 0x53) {
        pitch_angle = wit_axis(&frame, 4, 180.0f);
        pitch_age = 0;
    } else if (frame.data[1] == 0x52) {
        pitch_omega = wit_axis(&frame, 4, 2000.0f);
    }
}

void UART_5_INST_IRQHandler(void)
{
    static WitFrame frame;
    if (DL_UART_getPendingInterrupt(UART_5_INST) != DL_UART_IIDX_RX) return;
    if (wit_push(&frame, DL_UART_Main_receiveData(UART_5_INST)) && frame.data[1] == 0x51) {
        acc_car = wit_axis(&frame, 4, 16.0f);
        acc_age = 0;
    }
}

void reset_ball_controller(void)
{
    swing_return = false;
    roll_primed = ball_primed = false;
    ball_angle = 0.0f;
}

static float PID_roll_angle(float target, float angle)
{
    float error = angle - target;
    float derivative = roll_primed ? error - last_roll_error : 0.0f;
    last_roll_error = error;
    roll_primed = true;
    float output = ROLL_ANGLE_KP * error - ROLL_ANGLE_KD * derivative;
    if (output > ROLL_ANGLE_OUT_MAX) output = ROLL_ANGLE_OUT_MAX;
    if (output < -ROLL_ANGLE_OUT_MAX) output = -ROLL_ANGLE_OUT_MAX;
    return output;
}

static float PID_ball_x(float target, float x)
{
    float error = x - target;
    float derivative = ball_primed ? error - last_ball_error : 0.0f;
    last_ball_error = error;
    ball_primed = true;

    float kp = BALL_ANGLE_KP;
    float kd = BALL_ANGLE_KD;
    if (fabsf(error) < 35.0f) {
        kp *= 0.5f;
        kd *= 4.0f;
    }
    float output = kp * error + kd * derivative;
    if (output > BALL_ANGLE_OUT_MAX) output = BALL_ANGLE_OUT_MAX;
    if (output < BALL_ANGLE_OUT_MIN) output = BALL_ANGLE_OUT_MIN;
    return output;
}

static float ball_correction(void)
{
    int x;
    if (Vision_Read(&x)) {
        switch (active_task) {
        case TASK_SWING:
            if (x >= 410) swing_return = true;
            return PID_ball_x(swing_return ? 170 : 410, x);
        case TASK_STRAIGHT:
        case TASK_LAP:
            return PID_ball_x(293, x);
        case TASK_CAPTURE:
            return PID_ball_x(target_x, x);
        default:
            break;
        }
    }
    /* Reacquire without differentiating across a gap or treating lost X as zero. */
    ball_primed = false;
    return 0.0f;
}

void TIMG_7_INST_IRQHandler(void)
{
    if (DL_TimerG_getPendingInterrupt(TIMG_7_INST) != DL_TIMER_IIDX_ZERO) return;
    Vision_Tick();
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    wit_age(&pitch_age);
    wit_age(&acc_age);
    bool valid_pitch = pitch_age < IMU_EXPIRY_TICKS;
    float pitch = pitch_angle;
    float acceleration = acc_age < IMU_EXPIRY_TICKS ? acc_car : 0.0f;
    __set_PRIMASK(mask);

    if (!valid_pitch) {
        ball_angle = 0.0f;
        roll_primed = ball_primed = false;
        Set_Speed(0.0f);
        return;
    }
    ball_angle = ball_correction();
    float target = 13.6f + shuiping_angle + ball_angle;
    Set_Speed(PID_roll_angle(target, pitch) - acceleration * 70.0f);
}
