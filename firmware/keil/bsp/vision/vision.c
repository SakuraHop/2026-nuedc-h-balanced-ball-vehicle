#include "vision.h"
#include "serial_frame.h"
#include "uart_tx.h"

static UartTx tx;
static uint8_t data_buf[12];
static volatile uint8_t used;
static volatile uint8_t vision_age = VISION_EXPIRY_TICKS;
static volatile uint8_t wait_ticks;
static volatile int locked_target;
static volatile CaptureStatus capture;
volatile int vision_x, vision_y, vision_flag;

bool UART_1_SendCmd(const uint8_t *cmd, uint8_t len)
{
    return uart_start(UART_1_INST, &tx, cmd, len);
}

bool Vision_RequestTarget(void)
{
    static const uint8_t cmd[4] = {0xA3, 0xB3, 0x01, 0xC3};
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    bool queued = UART_1_SendCmd(cmd, sizeof(cmd));
    capture = queued ? CAPTURE_WAITING : CAPTURE_EXPIRED;
    wait_ticks = 0;
    used = 0;  // Do not complete a pre-request packet as the reply.
    __set_PRIMASK(mask);
    return queued;
}

void Vision_CancelTarget(void)
{
    capture = CAPTURE_IDLE;
}

CaptureStatus Vision_TakeTarget(int *target)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    CaptureStatus status = capture;
    if (status == CAPTURE_READY) {
        if (vision_flag && target) *target = locked_target;
        else status = CAPTURE_EXPIRED;
        capture = CAPTURE_IDLE;
    }
    __set_PRIMASK(mask);
    return status;
}

void Vision_Tick(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (vision_age < VISION_EXPIRY_TICKS && ++vision_age == VISION_EXPIRY_TICKS) {
        vision_flag = 0;
        if (capture == CAPTURE_READY) capture = CAPTURE_EXPIRED;
    }
    if (capture == CAPTURE_WAITING && ++wait_ticks >= CAPTURE_TIMEOUT_TICKS)
        capture = CAPTURE_EXPIRED;
    __set_PRIMASK(mask);
}

bool Vision_Read(int *x)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    bool valid = vision_flag != 0 && x != NULL;
    if (valid) *x = vision_x;
    __set_PRIMASK(mask);
    return valid;
}

static void receive_byte(uint8_t byte)
{
    uint8_t count = used;
    bool complete = frame_push(data_buf, &count, sizeof(data_buf), byte);
    used = count;
    if (!complete) return;
    int current = data_buf[2] | (data_buf[3] << 8);
    int update = data_buf[4] | (data_buf[5] << 8);
    if (current >= 640 || update >= 640 || data_buf[6] > 1 ||
        data_buf[7] || data_buf[8] || data_buf[9] || data_buf[10]) {
        vision_flag = 0;
        if (capture == CAPTURE_READY) capture = CAPTURE_EXPIRED;
        return;
    }

    vision_flag = data_buf[6];
    if (!vision_flag) {
        if (capture == CAPTURE_READY) capture = CAPTURE_EXPIRED;
        return;
    }
    vision_x = current;
    vision_y = update;
    vision_age = 0;
    /* The camera copies CURRENT_X into UPDATE_X on the capture frame.
       Do not use a previous, persistent UPDATE_X to start the vehicle. */
    if (capture == CAPTURE_WAITING && !tx.length && current == update) {
        locked_target = update;
        capture = CAPTURE_READY;
    }
}

void UART_1_INST_IRQHandler(void)
{
    switch (DL_UART_getPendingInterrupt(UART_1_INST)) {
    case DL_UART_IIDX_RX:
        receive_byte(DL_UART_Main_receiveData(UART_1_INST));
        break;
    case DL_UART_IIDX_TX:
        uart_continue(UART_1_INST, &tx);
        break;
    default:
        break;
    }
}
