#ifndef BALL_UART_TX_H
#define BALL_UART_TX_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    uint8_t data[32];
    volatile uint8_t next;
    volatile uint8_t length;
} UartTx;

/* Queue one complete command. Never truncate a frame or send the first byte twice. */
static inline bool uart_start(UART_Regs *port, UartTx *tx, const uint8_t *cmd, uint8_t len)
{
    if (!cmd || !len || len > sizeof(tx->data)) return false;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    if (tx->length || DL_UART_Main_isTXFIFOFull(port)) {
        __set_PRIMASK(mask);
        return false;
    }
    DL_UART_Main_disableInterrupt(port, DL_UART_MAIN_INTERRUPT_TX);
    memcpy(tx->data, cmd, len);
    tx->next = 1;
    tx->length = len;
    DL_UART_Main_transmitData(port, tx->data[0]);
    if (len > 1) DL_UART_Main_enableInterrupt(port, DL_UART_MAIN_INTERRUPT_TX);
    else tx->length = 0;
    __set_PRIMASK(mask);
    return true;
}

static inline void uart_continue(UART_Regs *port, UartTx *tx)
{
    if (tx->next < tx->length && !DL_UART_Main_isTXFIFOFull(port))
        DL_UART_Main_transmitData(port, tx->data[tx->next++]);
    if (tx->next >= tx->length) {
        DL_UART_Main_disableInterrupt(port, DL_UART_MAIN_INTERRUPT_TX);
        tx->length = 0;
    }
}

#endif
