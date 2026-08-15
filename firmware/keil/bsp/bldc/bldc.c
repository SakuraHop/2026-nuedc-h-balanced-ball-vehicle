#include "bldc.h"
// ========== TX 状态机 ==========
static const uint8_t *tx_ptr4 = NULL;
static uint8_t tx_idx4 = 0;
static uint8_t tx_len4 = 0;
// 发送缓冲区（放在全局/静态区，不会被栈回收）
static uint8_t tx_buf4[32];
  
void Set_Speed(float speed_rpm)
{
    uint8_t cmd[8];
    int16_t speed_value;
    
    // 将速度值乘以100并转换为整数
    speed_value = (int16_t)(speed_rpm * 100.0f);

    // 构建指令
    cmd[0] = 0x01;           // 驱动器地址
    cmd[1] = 0x06;          // 写单个寄存器指令
    cmd[2] = 0x00;          // 寄存器高字节地址 (0x0027)
    cmd[3] = 0x27;          // 寄存器低字节地址
    cmd[4] = (speed_value >> 8) & 0xFF;  // 数据高字节
    cmd[5] = speed_value & 0xFF;         // 数据低字节
    
    // 计算CRC16校验
    uint16_t crc = CRC16_Calculate(cmd, 6);
    cmd[6] = crc & 0xFF;    // CRC低字节
    cmd[7] = (crc >> 8) & 0xFF;  // CRC高字节
    
    UART_4_SendCmd(cmd, 8);
}
void Set_ClosedLoop(void)
{
    uint8_t cmd[8];
    // 构建进入闭环指令
    cmd[0] = 0x01;       // 驱动器地址
    cmd[1] = 0x06;       // 写单个寄存器指令
    cmd[2] = 0x00;       // 寄存器地址高字节 (0x00A2)
    cmd[3] = 0xA2;       // 寄存器地址低字节
    cmd[4] = 0x00;       // 数据高字节 (写入0x0001)
    cmd[5] = 0x01;       // 数据低字节
    // 计算CRC16校验（前6个字节）
    uint16_t crc = CRC16_Calculate(cmd, 6);
    cmd[6] = crc & 0xFF;        // CRC低字节在前
    cmd[7] = (crc >> 8) & 0xFF; // CRC高字节在后
    UART_4_SendCmd(cmd, 8);
}// CRC16计算函数
uint16_t CRC16_Calculate(uint8_t *data, uint16_t length)
{
    uint8_t crc_hi = 0xFF;  // CRC高字节初始化
    uint8_t crc_lo = 0xFF;  // CRC低字节初始化
    uint16_t index;         // CRC查询表索引
    while(length--)
    {
        index = crc_lo ^ *data++;
        crc_lo = crc_hi ^ auchCRCHi[index];
        crc_hi = auchCRCLo[index];
    }
    return (crc_hi << 8) | crc_lo;
}
bool UART_4_SendCmd(const uint8_t *cmd, uint8_t len)
{
    // 如果正在发送，直接丢弃新命令（或者你可以用队列缓存）
    if (tx_ptr4 != NULL)
        return false;   // 返回失败，表示忙

    if (len > sizeof(tx_buf4)) len = sizeof(tx_buf4);
    memcpy(tx_buf4, cmd, len);
    
    tx_ptr4 = tx_buf4;
    tx_len4 = len;
    tx_idx4 = 0;

    DL_UART_Main_enableInterrupt(UART_4_INST, DL_UART_MAIN_INTERRUPT_TX);
    DL_UART_Main_transmitData(UART_4_INST, tx_ptr4[0]);
    tx_idx4 = 1;
    
    return true;
}
void UART_4_INST_IRQHandler(void)
{
    static uint8_t rx_buffer[11];
    static uint8_t rx_index = 0;
    static uint8_t state = 0;

    switch (DL_UART_getPendingInterrupt(UART_4_INST))
    {
          /* ---------- TX 空中断 ---------- */
        case DL_UART_IIDX_TX:
        {
            if (tx_ptr4 != NULL && tx_idx4 < tx_len4) {
                DL_UART_Main_transmitData(UART_4_INST, tx_ptr4[tx_idx4++]);
                if (tx_idx4 >= tx_len4) {
                    // 发完了，关 TX 中断，防一直进
                    tx_ptr4 = NULL;
                    DL_UART_Main_disableInterrupt(UART_4_INST,
                                                  DL_UART_MAIN_INTERRUPT_TX);
                }
            }
            break;
        }
        default:
            break;
    }
}
