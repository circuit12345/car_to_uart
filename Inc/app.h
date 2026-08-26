/*
 * Common application interface.
 */
#ifndef INC_APP_H_
#define INC_APP_H_

#include "FreeRTOS.h"
#include "queue.h"

extern QueueHandle_t vicp_rx_queue;
extern QueueHandle_t transport_tx_queue;
extern QueueHandle_t can_rx_queue;

void app_init(void);

#endif /* INC_APP_H_ */