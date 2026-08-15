#ifndef    __VISION_H__
#define    __VISION_H__

#include "sys.h"
extern int vision_x,vision_y,vision_flag;
bool UART_1_SendCmd(const uint8_t *cmd, uint8_t len);
void Vision_SendCmd(uint8_t i);
#endif  
