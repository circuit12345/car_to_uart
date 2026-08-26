/*
 * hw_config.h
 *
 *  Created on: Jul 6, 2026
 *      Author: Sriram
 */

#ifndef INC_HW_CONFIG_H_
#define INC_HW_CONFIG_H_

#include <stdint.h>
#include "main.h"
#include "flash_layout.h"
/* ============================================================
 *  PLATFORM BOOTLOADER & INIT
 * ============================================================ */
void platform_request_bootloader(void);
void platform_init(void);

/* ============================================================
 *  PLATFORM CAN APIs
 * ============================================================ */
HAL_StatusTypeDef platform_can_get_rx_message(uint8_t fifo,
                                               CAN_RxHeaderTypeDef *rx_header,
                                               uint8_t *rx_data);
void platform_can_start(void);
void platform_can_stop(void);
void platform_can_enable(void);
void platform_can_disable(void);
void platform_CAN_RecoverBusError(void);
void platform_can_config_baud(uint8_t baud_code);
HAL_StatusTypeDef platform_can_start_notifications(void);
HAL_StatusTypeDef platform_can_config_filter(CAN_FilterTypeDef *filter);
HAL_StatusTypeDef platform_can_add_tx_message(CAN_TxHeaderTypeDef *tx_header,
                                               const uint8_t *data,
                                               uint32_t *mailbox);

/* ============================================================
 *  PLATFORM UART/TRANSPORT APIs
 * ============================================================ */
void platform_uart_init(void);
HAL_StatusTypeDef platform_uart_receive_it(uint8_t *data, uint16_t size);
HAL_StatusTypeDef platform_uart_transmit_it(const uint8_t *data, uint16_t len);
HAL_StatusTypeDef platform_uart_abort_receive(void);
void platform_uart_clear_errors(void);
UART_HandleTypeDef* platform_get_active_uart(void);
HAL_StatusTypeDef platform_uart_transmit(const uint8_t *data, uint16_t len, uint32_t timeout);

/* ============================================================
 *  PLATFORM GPIO APIs
 * ============================================================ */
uint8_t Read_UserGpioStates(void);
uint8_t platform_read_ignition_state(void);

#endif /* INC_HW_CONFIG_H_ */
