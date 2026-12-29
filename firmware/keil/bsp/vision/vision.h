#ifndef BALL_VISION_H
#define BALL_VISION_H

#include "sys.h"

/* TIMG7 ticks every 10 ms. The peer's capture window is one second. */
#define VISION_EXPIRY_TICKS 10U
#define CAPTURE_TIMEOUT_TICKS 100U

typedef enum {
    CAPTURE_IDLE, CAPTURE_WAITING, CAPTURE_READY, CAPTURE_EXPIRED
} CaptureStatus;

extern volatile int vision_x, vision_y, vision_flag;
bool UART_1_SendCmd(const uint8_t *cmd, uint8_t len);
bool Vision_RequestTarget(void);
void Vision_CancelTarget(void);
CaptureStatus Vision_TakeTarget(int *target);
void Vision_Tick(void);
bool Vision_Read(int *x);
#endif
