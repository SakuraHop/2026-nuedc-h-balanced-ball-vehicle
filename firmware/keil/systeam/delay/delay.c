#include "delay.h"

//搭配滴答定时器实现的精确us延时
void delay_us(unsigned long __us) 
{
    delay_cycles(80000000/1000/1000*__us);
}

//搭配滴答定时器实现的精确ms延时
void delay_ms(unsigned long ms) 
{
	delay_us( ms * 1000 );
}
