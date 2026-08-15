#include "vision.h"
// ========== TX 状态机 ==========
static const uint8_t *tx_ptr1 = NULL;
static uint8_t tx_idx1 = 0;
static uint8_t tx_len1 = 0;
// 发送缓冲区（放在全局/静态区，不会被栈回收）
static uint8_t tx_buf1[32]; 
int vision_x=0,vision_y=0,vision_flag=0;
bool UART_1_SendCmd(const uint8_t *cmd, uint8_t len)
{
    if (tx_ptr1 != NULL) {
        return false;   // 上一包还没发完
    }
    
    // ★ 关键：把数据拷贝到静态缓冲区，而不是只存指针
    if (len > sizeof(tx_buf1)) len = sizeof(tx_buf1);
    memcpy(tx_buf1, cmd, len);
    
    tx_ptr1 = tx_buf1;  // 指向静态缓冲区，永远有效
    tx_len1 = len;
    tx_idx1 = 0;

    DL_UART_Main_enableInterrupt(UART_1_INST, DL_UART_MAIN_INTERRUPT_TX);
    DL_UART_Main_transmitData(UART_1_INST, tx_ptr1[0]);
    tx_idx1 = 1;

    return true;
}
void Vision_SendCmd(uint8_t i)
{
    uint8_t cmd[4] = {0xA3, 0xB3, i, 0xC3};
    
    // 如果上一包还没发完，这次就丢掉（或者你可以用 while 等待，但不推荐在中断里）
    UART_1_SendCmd(cmd, sizeof(cmd));
}
void UART_1_INST_IRQHandler(void)
{
    static uint8_t i=0; 
    static uint8_t data_buf[12];
    switch (DL_UART_getPendingInterrupt(UART_1_INST))
    {
        case DL_UART_IIDX_RX:
        {
            uint8_t byte = DL_UART_Main_receiveData(UART_1_INST);
            if(i == 0 && byte != 0xA3) return;
            if(i == 1 && byte != 0xB3) { i=0; return; }
            data_buf[i++] = byte;
            if(i >= 12)
            {
                if(data_buf[11] == 0xC3)
                {
                    vision_x = data_buf[2]| (data_buf[3] << 8);
                    vision_y = data_buf[4]| (data_buf[5] << 8);
                    vision_flag = data_buf[6];
                }
                i = 0;
            }
            break;
        }
          /* ---------- TX 空中断 ---------- */
        case DL_UART_IIDX_TX:
        {
            if (tx_ptr1 != NULL && tx_idx1 < tx_len1) {
                DL_UART_Main_transmitData(UART_1_INST, tx_ptr1[tx_idx1++]);
                if (tx_idx1 >= tx_len1) {
                    // 发完了，关 TX 中断，防一直进
                    tx_ptr1 = NULL;
                    DL_UART_Main_disableInterrupt(UART_1_INST,
                                                  DL_UART_MAIN_INTERRUPT_TX);
                }
            }
            break;
        }
        default:
            break;
    }
}