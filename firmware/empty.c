#include "sys.h"

volatile TaskId active_task = TASK_IDLE;
volatile int target_x;
static bool waiting_capture;

typedef enum { RUNNING, BRAKING, WAITING_FOR_STOP, TURNING, FINISHED } Phase;
static Phase phase = FINISHED;

static void start_tracking(float initial, float speed)
{
    gray_ramp_speed_A = gray_ramp_speed_B = initial;
    target_speed_A = target_speed_B = speed;
    time_flag = 1;
    gray_yaw_omega_flag = 1;
    phase = RUNNING;
}

static void select_task(int selected)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    active_task = TASK_IDLE;
    phase = FINISHED;
    waiting_capture = false;
    Vision_CancelTarget();
    reset_drive();
    reset_ball_controller();
    target_x = 0;
    gray_change = 0;
    yaw_init();

    switch (selected) {
    case TASK_TRACK:
        gray_change = 1;
        start_tracking(200, 400);
        break;
    case TASK_SWING:
        break;
    case TASK_STRAIGHT:
        distance_key = 1.0f / Control_Frequency;
        start_tracking(0, 250);
        break;
    case TASK_LAP:
        start_tracking(0, 250);
        break;
    case TASK_CAPTURE:
        /* Keep the chassis stopped until a new capture frame arrives. */
        waiting_capture = Vision_RequestTarget();
        __set_PRIMASK(mask);
        return;
    default:
        __set_PRIMASK(mask);
        return;
    }
    active_task = (TaskId)selected;
    __set_PRIMASK(mask);
}

static bool finish_line(int bits)
{
    switch (bits) {
    case 224: case 240: case 248: case 120: case 124: case 60:
    case 62: case 30: case 31: case 15: case 7:
        return true;
    default:
        return false;
    }
}

static void update_task(void)
{
    if (waiting_capture) {
        int captured;
        CaptureStatus status = Vision_TakeTarget(&captured);
        if (status == CAPTURE_WAITING) return;
        waiting_capture = false;
        if (status != CAPTURE_READY) return;
        uint32_t mask = __get_PRIMASK();
        __disable_irq();
        target_x = captured;
        active_task = TASK_CAPTURE;
        start_tracking(0, 250);
        __set_PRIMASK(mask);
    }

    if (active_task == TASK_TRACK) {
        if (phase == RUNNING && yaw_angle <= -280) {
            target_speed_A = target_speed_B = 0;
            phase = BRAKING;
        }
        if (phase == BRAKING && finish_line(huidu)) {
            gray_yaw_omega_flag = 0;
            phase = WAITING_FOR_STOP;
        }
        if (phase == WAITING_FOR_STOP && gray_yaw_omega_flag == 2) {
            target_yaw = -360;
            yaw_angle_omega_flag = 1;
            time_flag = 0;
            phase = TURNING;
        }
        if (phase == TURNING && fabsf(yaw_angle + 360.0f) <= 0.5f) {
            yaw_angle_omega_flag = 0;
            phase = FINISHED;
        }
    } else if (active_task == TASK_STRAIGHT) {
        float distance = (Total_Distance_A + Total_Distance_B) / 2;
        if (phase == RUNNING && distance >= 1500) {
            time_flag = 0;
            phase = BRAKING;
        }
        if (phase == BRAKING && distance >= 1600) {
            target_speed_A = target_speed_B = 0;
            phase = WAITING_FOR_STOP;
        }
        if (phase == WAITING_FOR_STOP && gray_ramp_speed_A == 0 && gray_ramp_speed_B == 0 &&
            fabsf(Velocity_A) < 5 && fabsf(Velocity_B) < 5) {
            gray_yaw_omega_flag = 0;
            distance_key = 0;
            phase = FINISHED;
        }
    } else if (active_task == TASK_LAP || active_task == TASK_CAPTURE) {
        if (phase == RUNNING && yaw_angle <= -360) {
            time_flag = 0;
            target_speed_A = target_speed_B = 0;
            phase = BRAKING;
        }
        if (phase == BRAKING && gray_ramp_speed_A == 0 && gray_ramp_speed_B == 0) {
            gray_yaw_omega_flag = 0;
            phase = FINISHED;
        }
    }
}

int main(void)
{
    sys_init();
    oled_init();
    yaw_init();
    delay_ms(1000);
    Set_ClosedLoop();
    delay_ms(1000);
    uint32_t last_display = system_ticks;
    while (1) {
        key_detection();
        if (sure) {
            sure = 0;
            select_task(task);
        }
        update_task();
        if (system_ticks != last_display) {
            last_display = system_ticks;
            oled_show();
            printf("%.2f\n", pitch_angle);
        }
    }
}
