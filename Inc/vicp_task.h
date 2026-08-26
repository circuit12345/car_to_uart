/*
 * vicp_task.h
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */

#ifndef VICP_TASK_H
#define VICP_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "vicp.h"
#include "cmsis_os.h"
#define TX_MAX_LEN 256

typedef struct
{
    uint16_t len;
    uint8_t  data[TX_MAX_LEN];
} transport_tx_t;

extern QueueHandle_t usb_rx_queue;
extern osSemaphoreId_t usb_mutex;

extern void transport_send(uint8_t *frame, uint8_t len);
extern void c2c_handle(vicp_frame_t *req);

void VICP_Task(void *pvParameters);
void Transport_TX_Task(void *arg);
#endif

