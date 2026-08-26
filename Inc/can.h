/*
 * can.h
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */

#ifndef CAN_STREAM_H
#define CAN_STREAM_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "queue.h"
#include "main.h"
#include "transport.h"
/* ================= CONFIG ================= */

#define MAX_CAN_PER_VICP   	20
#define STD_CAN_BYTES		10   /* 2B ID + 8B DATA */
#define EXT_CAN_BYTES     	12   // 4B ID + 8B DATA
#define MAX_CAN_IDS        50
/* ================= TYPES ================= */

typedef struct {
	CAN_RxHeaderTypeDef hdr;
    uint8_t  is_ext;
    uint8_t  data[8];
} can_pkt_t;

/* ================= GLOBALS ================= */

extern QueueHandle_t can_rx_queue;
extern uint8_t current_can_baud;
/* ================= API ================= */

void DATA_Stream_Task(void *argument);
void CAN_Start_Notifications(CAN_HandleTypeDef *hcan);
void CAN_Enable();
void CAN_Disable(void);
void CAN_Config_Baud(uint8_t baud_code);
void CAN_Config_Filters(uint8_t *payload, uint8_t len);
void CAN_Clear_All_Filters(void);
void CAN_RecoverBusError(CAN_HandleTypeDef *hcan);

extern uint32_t stored_can_ids[MAX_CAN_IDS];
extern uint8_t stored_can_id_count;
#endif /* CAN_STREAM_H */
