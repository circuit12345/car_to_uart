/*
 * transport.c
 *
 *  Created on: Dec 26, 2025
 *      Author: Sriram
 */

#include "transport.h"
#include "hw_config.h"
#include "main.h"
#include <string.h>
#include "vicp.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

#define UART_RX_BUF_SIZE 256

uint8_t uart_rx_buf[UART_RX_BUF_SIZE];
uint8_t rx_byte;

SemaphoreHandle_t uart_tx_semaphore;
static volatile uint32_t uart_rx_drop_count = 0;
static volatile uint32_t uart_rx_error_count = 0;

#ifdef TRANSPORT_UART
static uint8_t uart_tx_buf[256];
extern QueueHandle_t vicp_rx_queue;
#endif

extern void stm32_send(uint8_t *frame, uint8_t len);

void transport_uart_rx_start(void)
{
    if (platform_uart_receive_it(&rx_byte, 1) != HAL_OK)
    {
        /* Force RX path back to ready state if an error left UART stuck */
        (void)platform_uart_abort_receive();
        (void)platform_uart_receive_it(&rx_byte, 1);
    }
}

/* ================= INIT ================= */

void transport_init(void)
{
#ifdef TRANSPORT_UART

    /* Initialize platform UART */
    platform_uart_init();

    /* Create TX semaphore */
    uart_tx_semaphore = xSemaphoreCreateBinary();

    if (uart_tx_semaphore != NULL)
    {
        xSemaphoreGive(uart_tx_semaphore);   /* Give initially (UART free) */
    }

    /* Start RX interrupt */
    transport_uart_rx_start();

#endif
}

/* ================= SEND ================= */

void transport_send(uint8_t *data, uint8_t len)
{
    if (!data || len == 0)
        return;

#ifdef TRANSPORT_USB

    stm32_send(data, len);

#elif defined(TRANSPORT_UART)

    if (len > sizeof(uart_tx_buf))
        return;

    /* Wait until UART free */
    if (xSemaphoreTake(uart_tx_semaphore, portMAX_DELAY) == pdTRUE)
    {
        memcpy(uart_tx_buf, data, len);

        if (platform_uart_transmit_it(uart_tx_buf, len) != HAL_OK)
        {
            /* If transmit failed, release semaphore */
            xSemaphoreGive(uart_tx_semaphore);
        }
    }

#endif
}

/* ================= UART TX COMPLETE ================= */

#ifdef TRANSPORT_UART

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    UART_HandleTypeDef *active_uart = platform_get_active_uart();

    if (huart == active_uart)
    {
        /* Release semaphore from ISR */
        xSemaphoreGiveFromISR(uart_tx_semaphore, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

#endif

/* ================= UART RX COMPLETE ================= */

#ifdef TRANSPORT_UART

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    UART_HandleTypeDef *active_uart = platform_get_active_uart();

    if (huart == active_uart)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        if (vicp_rx_queue != NULL)
        {
            if (xQueueSendFromISR(vicp_rx_queue, &rx_byte, &xHigherPriorityTaskWoken) != pdTRUE)
            {
                uart_rx_drop_count++;
            }
        }

        platform_uart_receive_it(&rx_byte, 1);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

#endif

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    UART_HandleTypeDef *active_uart = platform_get_active_uart();

    if (huart == active_uart)
    {
        uart_rx_error_count++;

        platform_uart_clear_errors();
        platform_uart_receive_it(&rx_byte, 1);
    }
}
