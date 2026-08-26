/*
 * transport.h
 *
 *  Created on: Dec 26, 2025
 *      Author: Sriram
 */

#ifndef TRANSPORT_H
#define TRANSPORT_H

#include <stdint.h>

/* ================= SELECT TRANSPORT ================= */
/* Enable ONLY one */
//#define TRANSPORT_USB
#define TRANSPORT_UART
#define UART_RX_BUF_SIZE 256

extern uint8_t uart_rx_buf[UART_RX_BUF_SIZE];
extern uint8_t rx_byte;

/* ================= API ================= */

void transport_init(void);

/* TX (STM → Android) */
void transport_send(uint8_t *data, uint8_t len);

/* RX start (Android → STM) */
void transport_uart_rx_start(void);

#endif


