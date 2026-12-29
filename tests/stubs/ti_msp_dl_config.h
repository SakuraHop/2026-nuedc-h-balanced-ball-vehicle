/* Host-only DriverLib substitutes. Only tests add this folder to the include path. */
#ifndef TEST_MSP_CONFIG_H
#define TEST_MSP_CONFIG_H

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#define CPUCLK_FREQ 80000000U
#define SYSCFG_DL_init() ((void)0)
#define NVIC_ClearPendingIRQ(irq) ((void)0)
#define NVIC_EnableIRQ(irq) ((void)0)
static uint32_t irq_mask;
#define __disable_irq() (irq_mask = 1U)
#define __get_PRIMASK() irq_mask
#define __set_PRIMASK(value) (irq_mask = (value))

typedef struct {
    int interrupt;
    bool full, enabled;
    uint8_t rx, sent[64];
    unsigned count;
} UART_Regs;
static UART_Regs ports[8];
#define UART_0_INST (&ports[0])
#define UART_1_INST (&ports[1])
#define UART_3_INST (&ports[3])
#define UART_4_INST (&ports[4])
#define UART_5_INST (&ports[5])
#define UART_7_INST (&ports[7])
enum { DL_UART_IIDX_RX, DL_UART_IIDX_TX };
#define DL_UART_Main_isTXFIFOFull(port) ((port)->full)
#define DL_UART_Main_enableInterrupt(port, flag) ((port)->enabled = true)
#define DL_UART_Main_disableInterrupt(port, flag) ((port)->enabled = false)
#define DL_UART_getPendingInterrupt(port) ((port)->interrupt)
#define DL_UART_Main_receiveData(port) ((port)->rx)
static void DL_UART_Main_transmitData(UART_Regs *port, uint8_t data)
{
    assert(!port->full && port->count < sizeof(port->sent));
    port->sent[port->count++] = data;
}

static uint16_t encoders[2], pwm[2];
#define DL_TIMER_IIDX_ZERO 1
#define DL_TimerG_getPendingInterrupt(timer) DL_TIMER_IIDX_ZERO
#define DL_Timer_getTimerCount(timer) encoders[timer]
#define DL_TimerG_setCaptureCompareValue(timer, value, index) (pwm[index] = (value))
enum { QEI_A_INST, QEI_B_INST };
enum { GPIO_MOTO_C0_IDX, GPIO_MOTO_C1_IDX };

static uint32_t keys = UINT32_MAX, sensors = UINT32_MAX, direction;
#define KEY_A_PORT keys
#define KEY_B_PORT keys
#define GRAY_A_PORT sensors
#define GRAY_B_PORT sensors
#define DL_GPIO_readPins(port, pin) ((port) & (pin))
#define DL_GPIO_setPins(port, pin) (direction |= (pin))
#define DL_GPIO_clearPins(port, pin) (direction &= ~(pin))
enum {
    KEY_B_PLUS_PIN = 1, KEY_B_MINUS_PIN = 2, KEY_A_SURE_PIN = 4, KEY_A_ANGLE_PIN = 8,
    MOTO_A_AIN1_PIN = 1, MOTO_A_AIN2_PIN = 2, MOTO_B_BIN1_PIN = 4, MOTO_B_BIN2_PIN = 8,
    GRAY_A_L1_PIN = 1, GRAY_B_L2_PIN = 2, GRAY_B_L3_PIN = 4, GRAY_B_L4_PIN = 8,
    GRAY_B_R4_PIN = 16, GRAY_B_R3_PIN = 32, GRAY_B_R2_PIN = 64, GRAY_A_R1_PIN = 128
};

enum {
    DL_I2C_CONTROLLER_STATUS_IDLE = 1, DL_I2C_CONTROLLER_STATUS_BUSY_BUS,
    DL_I2C_IIDX_CONTROLLER_TX_DONE, DL_I2C_IIDX_CONTROLLER_ARBITRATION_LOST,
    DL_I2C_IIDX_CONTROLLER_NACK, DL_I2C_IIDX_CONTROLLER_RXFIFO_TRIGGER
};
static int i2c_status = DL_I2C_CONTROLLER_STATUS_IDLE;
static int i2c_event = DL_I2C_IIDX_CONTROLLER_TX_DONE;
static unsigned i2c_count, i2c_reset;
void I2C_OLED_INST_IRQHandler(void);
#define DL_I2C_getControllerStatus(port) i2c_status
#define DL_I2C_getPendingInterrupt(port) i2c_event
#define DL_I2C_fillControllerTXFIFO(port, packet, size) (size)
#define DL_I2C_resetControllerTransfer(port) (++i2c_reset)
#define DL_I2C_isControllerRXFIFOEmpty(port) true
#define DL_I2C_receiveControllerData(port) 0
#define DL_I2C_startControllerTransfer(port, addr, dir, size) do { \
    ++i2c_count; if (i2c_event) I2C_OLED_INST_IRQHandler(); \
} while (0)

#endif
