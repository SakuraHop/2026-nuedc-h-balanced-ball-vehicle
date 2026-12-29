#ifndef    __GRAY_H__
#define    __GRAY_H__

#include "sys.h"

extern volatile float gray_feedback;
#define GRAY_LOST_TICKS 25U  /* 250 ms at 100 Hz */
extern volatile uint8_t pid_gray_reset;
extern volatile uint8_t gray_lost_flag;
extern volatile int huidu,gray_change;
int read_gray_val(void);
float calc_deviation(int gray_val);
void get_calc_deviation(void);
float PID_gray(float gray_feedback);

#endif  
