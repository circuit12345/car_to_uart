/*
 * vicp_task.c
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */
#include "vicp_task.h"
#include "usbd_cdc_if.h"
#include "usbd_cdc.h"
#include "main.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "vicp.h"
#include "system_status.h"
#include "log.h"
extern QueueHandle_t vicp_rx_queue;
//extern QueueHandle_t usb_tx_queue;
extern QueueHandle_t transport_tx_queue;
osSemaphoreId_t usb_mutex;

void VICP_Task(void *pvParameters)
{
    uint8_t  rx_buf[256];
    uint16_t rx_len = 0;
    uint8_t  byte;

    for (;;)
    {
        if (xQueueReceive(vicp_rx_queue, &byte, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            /* Resync on start bytes */
            if (rx_len == 0 && byte != VICP_START_BYTE_1)
                continue;

            if (rx_len == 1 && byte != VICP_START_BYTE_2)
            {
                rx_len = 0;
                continue;
            }

            /* Store byte */
            if (rx_len < sizeof(rx_buf))
                rx_buf[rx_len++] = byte;
            else
                rx_len = 0;   // overflow protection

            /* Minimum frame header received */
            if (rx_len >= 4)
            {
                uint8_t plen = rx_buf[3];

                /* Payload sanity check */
                if (plen > VICP_MAX_PAYLOAD)
                {
                    rx_len = 0;
                    continue;
                }

                uint16_t needed = 5 + plen;

                if (rx_len >= needed)
                {
                    vicp_frame_t frame;

                    if (vicp_parse_frame(rx_buf, needed, &frame))
                    {
                        vicp_handle_request(
                            transport_send,
                            c2c_handle,
                            &frame
                        );

                        /* Remove processed frame */
                        rx_len -= needed;
                        memmove(rx_buf, rx_buf + needed, rx_len);
                    }
                    else
                    {
                        uint8_t tx_buf[32];
                        uint8_t tx_len;
                        uint8_t payload[2];

                        payload[0] = rx_buf[2];
                        payload[1] = 0x00;

                        tx_len = vicp_build_frame(CMD_NACK, payload, 2, tx_buf);

                        transport_tx_t tx_pkt;
                        tx_pkt.len = tx_len;
                        memcpy(tx_pkt.data, tx_buf, tx_len);

                        xQueueSend(transport_tx_queue, &tx_pkt, 0);

                        /* Shift by one byte and resync */
                        if (rx_len > 1)
                        {
                            memmove(rx_buf, rx_buf + 1, rx_len - 1);
                            rx_len--;
                        }
                        else
                        {
                            rx_len = 0;
                        }
                    }
                }
            }
        }
        else
        {
            /* Timeout while partial packet pending */
            if (rx_len > 0)
            {
                rx_len = 0;
            }
        }
    }
}
void Transport_TX_Task(void *arg)
{
    transport_tx_t tx;

    for (;;)
    {
        if (xQueueReceive(transport_tx_queue, &tx, portMAX_DELAY) == pdTRUE)
        {
        	if(sys_mode.bit.stream){
            transport_send(tx.data, tx.len);
        	}
        }
        static int doneCount = 0;

        LOGI("DONE %d", ++doneCount);
    }
}

