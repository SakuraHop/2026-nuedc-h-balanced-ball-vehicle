#ifndef    __BLDC_H__
#define    __BLDC_H__

#include "sys.h"

uint16_t CRC16_Calculate(uint8_t *data, uint16_t length);
bool UART_4_SendCmd(const uint8_t *cmd, uint8_t len);
void Set_ClosedLoop(void);
void Set_Speed(float speed_rpm);

#endif
