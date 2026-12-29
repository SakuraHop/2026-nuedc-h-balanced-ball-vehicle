#include "uart0.h"
#include "serial_frame.h"

volatile float parameter=0;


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
    (void)stream;
	//当串口0忙的时候等待，不忙的时候再发送传进来的字符
    uint32_t budget = CPUCLK_FREQ / 100U;
    while (DL_UART_Main_isTXFIFOFull(UART_0_INST)) {
        if (!--budget) return EOF;
    }
	DL_UART_Main_transmitData(UART_0_INST, ch);
	return ch;
}

void UART_0_INST_IRQHandler(void)
{
    static uint8_t used;
    static uint8_t data_buf[7];
    if (DL_UART_getPendingInterrupt(UART_0_INST) == DL_UART_IIDX_RX) {
        uint8_t byte = DL_UART_Main_receiveData(UART_0_INST);
        if (frame_push(data_buf, &used, sizeof(data_buf), byte)) {
            float value;
            memcpy(&value, &data_buf[2], sizeof(value));
            if (isfinite(value)) parameter = value;
        }
    }
}
