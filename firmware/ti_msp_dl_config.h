/*
 * Copyright (c) 2023, Texas Instruments Incorporated - http://www.ti.com
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
 *  ============ ti_msp_dl_config.h =============
 *  Configured MSPM0 DriverLib module declarations
 *
 *  DO NOT EDIT - This file is generated for the MSPM0G351X
 *  by the SysConfig tool.
 */
#ifndef ti_msp_dl_config_h
#define ti_msp_dl_config_h

#define CONFIG_MSPM0G351X
#define CONFIG_MSPM0G3519

#if defined(__ti_version__) || defined(__TI_COMPILER_VERSION__)
#define SYSCONFIG_WEAK __attribute__((weak))
#elif defined(__IAR_SYSTEMS_ICC__)
#define SYSCONFIG_WEAK __weak
#elif defined(__GNUC__)
#define SYSCONFIG_WEAK __attribute__((weak))
#endif

#include <ti/devices/msp/msp.h>
#include <ti/driverlib/driverlib.h>
#include <ti/driverlib/m0p/dl_core.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 *  ======== SYSCFG_DL_init ========
 *  Perform all required MSP DL initialization
 *
 *  This function should be called once at a point before any use of
 *  MSP DL.
 */


/* clang-format off */

#define POWER_STARTUP_DELAY                                                (16)



#define CPUCLK_FREQ                                                     80000000
/* Defines for SYSPLL_ERR_01 Workaround */
/* Represent 1.000 as 1000 */
#define FLOAT_TO_INT_SCALE                                               (1000U)
#define FCC_EXPECTED_RATIO                                                  2500
#define FCC_UPPER_BOUND                       (FCC_EXPECTED_RATIO * (1 + 0.003))
#define FCC_LOWER_BOUND                       (FCC_EXPECTED_RATIO * (1 - 0.003))

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);


/* Defines for MOTO */
#define MOTO_INST                                                          TIMG6
#define MOTO_INST_IRQHandler                                    TIMG6_IRQHandler
#define MOTO_INST_INT_IRQN                                      (TIMG6_INT_IRQn)
#define MOTO_INST_CLK_FREQ                                              20000000
/* GPIO defines for channel 0 */
#define GPIO_MOTO_C0_PORT                                                  GPIOA
#define GPIO_MOTO_C0_PIN                                          DL_GPIO_PIN_29
#define GPIO_MOTO_C0_IOMUX                                        (IOMUX_PINCM4)
#define GPIO_MOTO_C0_IOMUX_FUNC                       IOMUX_PINCM4_PF_TIMG6_CCP0
#define GPIO_MOTO_C0_IDX                                     DL_TIMER_CC_0_INDEX
/* GPIO defines for channel 1 */
#define GPIO_MOTO_C1_PORT                                                  GPIOA
#define GPIO_MOTO_C1_PIN                                          DL_GPIO_PIN_30
#define GPIO_MOTO_C1_IOMUX                                        (IOMUX_PINCM5)
#define GPIO_MOTO_C1_IOMUX_FUNC                       IOMUX_PINCM5_PF_TIMG6_CCP1
#define GPIO_MOTO_C1_IDX                                     DL_TIMER_CC_1_INDEX




/* Defines for QEI_A */
#define QEI_A_INST                                                         TIMG8
#define QEI_A_INST_IRQHandler                                   TIMG8_IRQHandler
#define QEI_A_INST_INT_IRQN                                     (TIMG8_INT_IRQn)
/* Pin configuration defines for QEI_A PHA Pin */
#define GPIO_QEI_A_PHA_PORT                                                GPIOA
#define GPIO_QEI_A_PHA_PIN                                        DL_GPIO_PIN_26
#define GPIO_QEI_A_PHA_IOMUX                                     (IOMUX_PINCM59)
#define GPIO_QEI_A_PHA_IOMUX_FUNC                    IOMUX_PINCM59_PF_TIMG8_CCP0
/* Pin configuration defines for QEI_A PHB Pin */
#define GPIO_QEI_A_PHB_PORT                                                GPIOA
#define GPIO_QEI_A_PHB_PIN                                        DL_GPIO_PIN_27
#define GPIO_QEI_A_PHB_IOMUX                                     (IOMUX_PINCM60)
#define GPIO_QEI_A_PHB_IOMUX_FUNC                    IOMUX_PINCM60_PF_TIMG8_CCP1

/* Defines for QEI_B */
#define QEI_B_INST                                                         TIMG9
#define QEI_B_INST_IRQHandler                                   TIMG9_IRQHandler
#define QEI_B_INST_INT_IRQN                                     (TIMG9_INT_IRQn)
/* Pin configuration defines for QEI_B PHA Pin */
#define GPIO_QEI_B_PHA_PORT                                                GPIOB
#define GPIO_QEI_B_PHA_PIN                                         DL_GPIO_PIN_7
#define GPIO_QEI_B_PHA_IOMUX                                     (IOMUX_PINCM24)
#define GPIO_QEI_B_PHA_IOMUX_FUNC                    IOMUX_PINCM24_PF_TIMG9_CCP0
/* Pin configuration defines for QEI_B PHB Pin */
#define GPIO_QEI_B_PHB_PORT                                                GPIOB
#define GPIO_QEI_B_PHB_PIN                                         DL_GPIO_PIN_9
#define GPIO_QEI_B_PHB_IOMUX                                     (IOMUX_PINCM26)
#define GPIO_QEI_B_PHB_IOMUX_FUNC                    IOMUX_PINCM26_PF_TIMG9_CCP1


/* Defines for TIMG_12 */
#define TIMG_12_INST                                                    (TIMG12)
#define TIMG_12_INST_IRQHandler                                TIMG12_IRQHandler
#define TIMG_12_INST_INT_IRQN                                  (TIMG12_INT_IRQn)
#define TIMG_12_INST_LOAD_VALUE                                         (99999U)
/* Defines for TIMG_14 */
#define TIMG_14_INST                                                    (TIMG14)
#define TIMG_14_INST_IRQHandler                                TIMG14_IRQHandler
#define TIMG_14_INST_INT_IRQN                                  (TIMG14_INT_IRQn)
#define TIMG_14_INST_LOAD_VALUE                                         (49999U)
/* Defines for TIMG_7 */
#define TIMG_7_INST                                                      (TIMG7)
#define TIMG_7_INST_IRQHandler                                  TIMG7_IRQHandler
#define TIMG_7_INST_INT_IRQN                                    (TIMG7_INT_IRQn)
#define TIMG_7_INST_LOAD_VALUE                                           (9999U)




/* Defines for I2C_OLED */
#define I2C_OLED_INST                                                       I2C1
#define I2C_OLED_INST_IRQHandler                                 I2C1_IRQHandler
#define I2C_OLED_INST_INT_IRQN                                     I2C1_INT_IRQn
#define I2C_OLED_BUS_SPEED_HZ                                             100000
#define GPIO_I2C_OLED_SDA_PORT                                             GPIOA
#define GPIO_I2C_OLED_SDA_PIN                                     DL_GPIO_PIN_16
#define GPIO_I2C_OLED_IOMUX_SDA                                  (IOMUX_PINCM38)
#define GPIO_I2C_OLED_IOMUX_SDA_FUNC                   IOMUX_PINCM38_PF_I2C1_SDA
#define GPIO_I2C_OLED_SCL_PORT                                             GPIOA
#define GPIO_I2C_OLED_SCL_PIN                                     DL_GPIO_PIN_15
#define GPIO_I2C_OLED_IOMUX_SCL                                  (IOMUX_PINCM37)
#define GPIO_I2C_OLED_IOMUX_SCL_FUNC                   IOMUX_PINCM37_PF_I2C1_SCL


/* Defines for UART_0 */
#define UART_0_INST                                                        UART0
#define UART_0_INST_FREQUENCY                                            4000000
#define UART_0_INST_IRQHandler                                  UART0_IRQHandler
#define UART_0_INST_INT_IRQN                                      UART0_INT_IRQn
#define GPIO_UART_0_RX_PORT                                                GPIOA
#define GPIO_UART_0_TX_PORT                                                GPIOA
#define GPIO_UART_0_RX_PIN                                        DL_GPIO_PIN_11
#define GPIO_UART_0_TX_PIN                                        DL_GPIO_PIN_10
#define GPIO_UART_0_IOMUX_RX                                     (IOMUX_PINCM22)
#define GPIO_UART_0_IOMUX_TX                                     (IOMUX_PINCM21)
#define GPIO_UART_0_IOMUX_RX_FUNC                      IOMUX_PINCM22_PF_UART0_RX
#define GPIO_UART_0_IOMUX_TX_FUNC                      IOMUX_PINCM21_PF_UART0_TX
#define UART_0_BAUD_RATE                                                (115200)
#define UART_0_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_0_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for UART_3 */
#define UART_3_INST                                                        UART3
#define UART_3_INST_FREQUENCY                                            4000000
#define UART_3_INST_IRQHandler                                  UART3_IRQHandler
#define UART_3_INST_INT_IRQN                                      UART3_INT_IRQn
#define GPIO_UART_3_RX_PORT                                                GPIOB
#define GPIO_UART_3_TX_PORT                                                GPIOB
#define GPIO_UART_3_RX_PIN                                         DL_GPIO_PIN_3
#define GPIO_UART_3_TX_PIN                                         DL_GPIO_PIN_2
#define GPIO_UART_3_IOMUX_RX                                     (IOMUX_PINCM16)
#define GPIO_UART_3_IOMUX_TX                                     (IOMUX_PINCM15)
#define GPIO_UART_3_IOMUX_RX_FUNC                      IOMUX_PINCM16_PF_UART3_RX
#define GPIO_UART_3_IOMUX_TX_FUNC                      IOMUX_PINCM15_PF_UART3_TX
#define UART_3_BAUD_RATE                                                (115200)
#define UART_3_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_3_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for UART_4 */
#define UART_4_INST                                                        UART4
#define UART_4_INST_FREQUENCY                                            4000000
#define UART_4_INST_IRQHandler                                  UART4_IRQHandler
#define UART_4_INST_INT_IRQN                                      UART4_INT_IRQn
#define GPIO_UART_4_RX_PORT                                                GPIOB
#define GPIO_UART_4_TX_PORT                                                GPIOB
#define GPIO_UART_4_RX_PIN                                        DL_GPIO_PIN_18
#define GPIO_UART_4_TX_PIN                                        DL_GPIO_PIN_17
#define GPIO_UART_4_IOMUX_RX                                     (IOMUX_PINCM44)
#define GPIO_UART_4_IOMUX_TX                                     (IOMUX_PINCM43)
#define GPIO_UART_4_IOMUX_RX_FUNC                      IOMUX_PINCM44_PF_UART4_RX
#define GPIO_UART_4_IOMUX_TX_FUNC                      IOMUX_PINCM43_PF_UART4_TX
#define UART_4_BAUD_RATE                                                (115200)
#define UART_4_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_4_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for UART_1 */
#define UART_1_INST                                                        UART1
#define UART_1_INST_FREQUENCY                                            4000000
#define UART_1_INST_IRQHandler                                  UART1_IRQHandler
#define UART_1_INST_INT_IRQN                                      UART1_INT_IRQn
#define GPIO_UART_1_RX_PORT                                                GPIOA
#define GPIO_UART_1_TX_PORT                                                GPIOA
#define GPIO_UART_1_RX_PIN                                         DL_GPIO_PIN_9
#define GPIO_UART_1_TX_PIN                                         DL_GPIO_PIN_8
#define GPIO_UART_1_IOMUX_RX                                     (IOMUX_PINCM20)
#define GPIO_UART_1_IOMUX_TX                                     (IOMUX_PINCM19)
#define GPIO_UART_1_IOMUX_RX_FUNC                      IOMUX_PINCM20_PF_UART1_RX
#define GPIO_UART_1_IOMUX_TX_FUNC                      IOMUX_PINCM19_PF_UART1_TX
#define UART_1_BAUD_RATE                                                (115200)
#define UART_1_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_1_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for UART_7 */
#define UART_7_INST                                                        UART7
#define UART_7_INST_FREQUENCY                                            4000000
#define UART_7_INST_IRQHandler                                  UART7_IRQHandler
#define UART_7_INST_INT_IRQN                                      UART7_INT_IRQn
#define GPIO_UART_7_RX_PORT                                                GPIOA
#define GPIO_UART_7_TX_PORT                                                GPIOA
#define GPIO_UART_7_RX_PIN                                        DL_GPIO_PIN_24
#define GPIO_UART_7_TX_PIN                                        DL_GPIO_PIN_23
#define GPIO_UART_7_IOMUX_RX                                     (IOMUX_PINCM54)
#define GPIO_UART_7_IOMUX_TX                                     (IOMUX_PINCM53)
#define GPIO_UART_7_IOMUX_RX_FUNC                      IOMUX_PINCM54_PF_UART7_RX
#define GPIO_UART_7_IOMUX_TX_FUNC                      IOMUX_PINCM53_PF_UART7_TX
#define UART_7_BAUD_RATE                                                (115200)
#define UART_7_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_7_FBRD_4_MHZ_115200_BAUD                                       (11)
/* Defines for UART_5 */
#define UART_5_INST                                                        UART5
#define UART_5_INST_FREQUENCY                                            4000000
#define UART_5_INST_IRQHandler                                  UART5_IRQHandler
#define UART_5_INST_INT_IRQN                                      UART5_INT_IRQn
#define GPIO_UART_5_RX_PORT                                                GPIOA
#define GPIO_UART_5_TX_PORT                                                GPIOA
#define GPIO_UART_5_RX_PIN                                         DL_GPIO_PIN_0
#define GPIO_UART_5_TX_PIN                                         DL_GPIO_PIN_1
#define GPIO_UART_5_IOMUX_RX                                      (IOMUX_PINCM1)
#define GPIO_UART_5_IOMUX_TX                                      (IOMUX_PINCM2)
#define GPIO_UART_5_IOMUX_RX_FUNC                       IOMUX_PINCM1_PF_UART5_RX
#define GPIO_UART_5_IOMUX_TX_FUNC                       IOMUX_PINCM2_PF_UART5_TX
#define UART_5_BAUD_RATE                                                (115200)
#define UART_5_IBRD_4_MHZ_115200_BAUD                                        (2)
#define UART_5_FBRD_4_MHZ_115200_BAUD                                       (11)





/* Port definition for Pin Group BUZZER */
#define BUZZER_PORT                                                      (GPIOB)

/* Defines for PB8: GPIOB.8 with pinCMx 25 on package pin 42 */
#define BUZZER_PB8_PIN                                           (DL_GPIO_PIN_8)
#define BUZZER_PB8_IOMUX                                         (IOMUX_PINCM25)
/* Port definition for Pin Group LED */
#define LED_PORT                                                         (GPIOB)

/* Defines for PB6: GPIOB.6 with pinCMx 23 on package pin 40 */
#define LED_PB6_PIN                                              (DL_GPIO_PIN_6)
#define LED_PB6_IOMUX                                            (IOMUX_PINCM23)
/* Port definition for Pin Group KEY_B */
#define KEY_B_PORT                                                       (GPIOB)

/* Defines for PLUS: GPIOB.20 with pinCMx 48 on package pin 82 */
#define KEY_B_PLUS_PIN                                          (DL_GPIO_PIN_20)
#define KEY_B_PLUS_IOMUX                                         (IOMUX_PINCM48)
/* Defines for MINUS: GPIOB.19 with pinCMx 45 on package pin 75 */
#define KEY_B_MINUS_PIN                                         (DL_GPIO_PIN_19)
#define KEY_B_MINUS_IOMUX                                        (IOMUX_PINCM45)
/* Port definition for Pin Group KEY_A */
#define KEY_A_PORT                                                       (GPIOA)

/* Defines for SURE: GPIOA.21 with pinCMx 46 on package pin 76 */
#define KEY_A_SURE_PIN                                          (DL_GPIO_PIN_21)
#define KEY_A_SURE_IOMUX                                         (IOMUX_PINCM46)
/* Defines for ANGLE: GPIOA.22 with pinCMx 47 on package pin 77 */
#define KEY_A_ANGLE_PIN                                         (DL_GPIO_PIN_22)
#define KEY_A_ANGLE_IOMUX                                        (IOMUX_PINCM47)
/* Port definition for Pin Group MOTO_A */
#define MOTO_A_PORT                                                      (GPIOB)

/* Defines for AIN1: GPIOB.12 with pinCMx 29 on package pin 46 */
#define MOTO_A_AIN1_PIN                                         (DL_GPIO_PIN_12)
#define MOTO_A_AIN1_IOMUX                                        (IOMUX_PINCM29)
/* Defines for AIN2: GPIOB.13 with pinCMx 30 on package pin 47 */
#define MOTO_A_AIN2_PIN                                         (DL_GPIO_PIN_13)
#define MOTO_A_AIN2_IOMUX                                        (IOMUX_PINCM30)
/* Port definition for Pin Group MOTO_B */
#define MOTO_B_PORT                                                      (GPIOB)

/* Defines for BIN1: GPIOB.11 with pinCMx 28 on package pin 45 */
#define MOTO_B_BIN1_PIN                                         (DL_GPIO_PIN_11)
#define MOTO_B_BIN1_IOMUX                                        (IOMUX_PINCM28)
/* Defines for BIN2: GPIOB.10 with pinCMx 27 on package pin 44 */
#define MOTO_B_BIN2_PIN                                         (DL_GPIO_PIN_10)
#define MOTO_B_BIN2_IOMUX                                        (IOMUX_PINCM27)
/* Port definition for Pin Group GRAY_A */
#define GRAY_A_PORT                                                      (GPIOA)

/* Defines for R1: GPIOA.12 with pinCMx 34 on package pin 51 */
#define GRAY_A_R1_PIN                                           (DL_GPIO_PIN_12)
#define GRAY_A_R1_IOMUX                                          (IOMUX_PINCM34)
/* Defines for L1: GPIOA.25 with pinCMx 55 on package pin 94 */
#define GRAY_A_L1_PIN                                           (DL_GPIO_PIN_25)
#define GRAY_A_L1_IOMUX                                          (IOMUX_PINCM55)
/* Port definition for Pin Group GRAY_B */
#define GRAY_B_PORT                                                      (GPIOB)

/* Defines for L2: GPIOB.25 with pinCMx 56 on package pin 95 */
#define GRAY_B_L2_PIN                                           (DL_GPIO_PIN_25)
#define GRAY_B_L2_IOMUX                                          (IOMUX_PINCM56)
/* Defines for L3: GPIOB.26 with pinCMx 57 on package pin 96 */
#define GRAY_B_L3_PIN                                           (DL_GPIO_PIN_26)
#define GRAY_B_L3_IOMUX                                          (IOMUX_PINCM57)
/* Defines for L4: GPIOB.27 with pinCMx 58 on package pin 97 */
#define GRAY_B_L4_PIN                                           (DL_GPIO_PIN_27)
#define GRAY_B_L4_IOMUX                                          (IOMUX_PINCM58)
/* Defines for R4: GPIOB.14 with pinCMx 31 on package pin 48 */
#define GRAY_B_R4_PIN                                           (DL_GPIO_PIN_14)
#define GRAY_B_R4_IOMUX                                          (IOMUX_PINCM31)
/* Defines for R3: GPIOB.15 with pinCMx 32 on package pin 49 */
#define GRAY_B_R3_PIN                                           (DL_GPIO_PIN_15)
#define GRAY_B_R3_IOMUX                                          (IOMUX_PINCM32)
/* Defines for R2: GPIOB.16 with pinCMx 33 on package pin 50 */
#define GRAY_B_R2_PIN                                           (DL_GPIO_PIN_16)
#define GRAY_B_R2_IOMUX                                          (IOMUX_PINCM33)


/* clang-format on */

void SYSCFG_DL_init(void);
void SYSCFG_DL_initPower(void);
void SYSCFG_DL_GPIO_init(void);
void SYSCFG_DL_SYSCTL_init(void);

bool SYSCFG_DL_SYSCTL_SYSPLL_init(void);
void SYSCFG_DL_MOTO_init(void);
void SYSCFG_DL_QEI_A_init(void);
void SYSCFG_DL_QEI_B_init(void);
void SYSCFG_DL_TIMG_12_init(void);
void SYSCFG_DL_TIMG_14_init(void);
void SYSCFG_DL_TIMG_7_init(void);
void SYSCFG_DL_I2C_OLED_init(void);
void SYSCFG_DL_UART_0_init(void);
void SYSCFG_DL_UART_3_init(void);
void SYSCFG_DL_UART_4_init(void);
void SYSCFG_DL_UART_1_init(void);
void SYSCFG_DL_UART_7_init(void);
void SYSCFG_DL_UART_5_init(void);


bool SYSCFG_DL_saveConfiguration(void);
bool SYSCFG_DL_restoreConfiguration(void);

#ifdef __cplusplus
}
#endif

#endif /* ti_msp_dl_config_h */
