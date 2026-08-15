#include "uart0.h"

float parameter=0;

#define RE_0_BUFF_LEN_MAX	128

#if !defined(__MICROLIB)
//不使用微库的话就需要添加下面的函数
#if (__ARMCLIB_VERSION <= 6000000)
//如果编译器是AC5  就定义下面这个结构体
struct __FILE
{
	int handle;
};
#endif

FILE __stdout;

//定义_sys_exit()以避免使用半主机模式
void _sys_exit(int x)
{
	x = x;
}
#endif

//printf函数重定义
int fputc(int ch, FILE *stream)
{
	//当串口0忙的时候等待，不忙的时候再发送传进来的字符
	while( DL_UART_isBusy(UART_0_INST) == true );
	DL_UART_Main_transmitData(UART_0_INST, ch);
	return ch;
}

void UART_0_INST_IRQHandler(void)
{
    static uint8_t i = 0;
    static uint8_t data_buf[7];

    switch (DL_UART_getPendingInterrupt(UART_0_INST))
    {
        case DL_UART_IIDX_RX:
        {
            uint8_t byte = DL_UART_Main_receiveData(UART_0_INST);
            if (i == 0 && byte != 0xA3) return;
            if (i == 1 && byte != 0xB3) { i = 0; return; }
            data_buf[i++] = byte;
            if (i >= 7)
            {
                if (data_buf[6] == 0xC3)
                {
                    memcpy(&parameter, &data_buf[2], sizeof(float));
                }
                i = 0;
            }
            break;
        }
        default:
            break;
    }
}
