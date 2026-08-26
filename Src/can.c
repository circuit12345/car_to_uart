/*
 * can.c
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */

#include "can.h"
#include "vicp.h"
#include <string.h>
#include "isotp.h"
#include "transport.h"
#include "log.h"
#include "vicp_task.h"
#include "hw_config.h"

#define CAN_MODE_ACCEPT_ALL   0x00
#define CAN_MODE_WHITELIST    0x01
#define CAN_MODE_BLACKLIST    0x02

#define CAN_PKT_IS_EXT(p)   ((p)->hdr.IDE == CAN_ID_EXT)
#define CAN_PKT_ID(p)       (CAN_PKT_IS_EXT(p) ? (p)->hdr.ExtId : (p)->hdr.StdId)
extern QueueHandle_t transport_tx_queue;
//extern CAN_HandleTypeDef hcan1;
//volatile uint8_t can_stream_enabled = 0;
uint8_t current_can_baud = 2;

#define MAX_CAN_PER_VICP     20
#define CAN_BATCH_TIME_MS   5
#define CAN_BATCH_TIMEOUT pdMS_TO_TICKS(3)  // 3 ms window
//#define IS_ISOTP_PCI(pci)   (((pci) & 0xF0) >= 0x10)
#define IS_ISOTP_PCI(pci) \
    (((pci) & 0xF0) == 0x10 || \
     ((pci) & 0xF0) == 0x20 || \
     ((pci) & 0xF0) == 0x30)
#define MAX_CAN_FILTERS    14   // or your MCU limit

uint32_t stored_can_ids[MAX_CAN_IDS];
uint8_t stored_can_id_count = 0;

#define MAX_BLOCK_IDS   16

//static uint32_t can_block_list[MAX_BLOCK_IDS];
//static uint8_t  can_block_count = 0;
//static uint8_t  can_filter_mode = CAN_MODE_ACCEPT_ALL;
/* ================= EXTERNALS ================= */

//extern void transport_send(uint8_t *frame, uint8_t len);
/* ================= QUEUE ================= */

extern QueueHandle_t can_rx_queue;
static TaskHandle_t can_recovery_task_handle = NULL;

/* ================= CAN RX ISR ================= */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
	CAN_RxHeaderTypeDef rxHeader;
	uint8_t rxData[8];
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	if (platform_can_get_rx_message(CAN_RX_FIFO0, &rxHeader, rxData) != HAL_OK)
		return;
	/* -------- Extract CAN ID FIRST -------- */
//    uint32_t rx_id;
//
//    if (rxHeader.IDE == CAN_ID_STD)
//        rx_id = rxHeader.StdId;
//    else
//        rx_id = rxHeader.ExtId;
//    /* -------- BLACKLIST MODE -------- */
//    if (can_filter_mode == CAN_MODE_BLACKLIST)
//    {
//        for (uint8_t i = 0; i < can_block_count; i++)
//        {
//            if (rx_id == can_block_list[i])
//            {
//                return;   // ❌ Drop this frame completely
//            }
//        }
//    }
	can_pkt_t pkt;

	/* Copy full CAN header */
	pkt.hdr = rxHeader;

	/* Copy data */
	memcpy(pkt.data, rxData, 8);

	/* Push to queue */
	xQueueSendFromISR(can_rx_queue, &pkt, &xHigherPriorityTaskWoken);

	portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/* Called when FIFO0 becomes full (overflow imminent). Try to drain one frame
 * into the queue to free space, and notify recovery if queue is full. */
void HAL_CAN_RxFifo0FullCallback(CAN_HandleTypeDef *hcan) {
	CAN_RxHeaderTypeDef rxHeader;
	uint8_t rxData[8];
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

	LOGW("CAN RX FIFO0 FULL");

	/* Attempt to read one message and push to queue (best-effort in ISR). */
	if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData) == HAL_OK) {
		can_pkt_t pkt;
		pkt.hdr = rxHeader;
		memcpy(pkt.data, rxData, 8);

		if (xQueueSendFromISR(can_rx_queue, &pkt,
				&xHigherPriorityTaskWoken) != pdTRUE) {
			/* Queue is full; drop the frame and notify recovery task to take action */
			LOGW("can_rx_queue full, dropping frame");
			if (can_recovery_task_handle != NULL) {
				vTaskNotifyGiveFromISR(can_recovery_task_handle,
						&xHigherPriorityTaskWoken);
			}
		}

		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}

uint8_t CAN_Get_Configured_IDs(uint8_t *resp) {
	uint8_t idx = 0;

	resp[idx++] = stored_can_id_count;

	for (uint8_t i = 0; i < stored_can_id_count; i++) {
		resp[idx++] = (stored_can_ids[i] >> 24) & 0xFF;
		resp[idx++] = (stored_can_ids[i] >> 16) & 0xFF;
		resp[idx++] = (stored_can_ids[i] >> 8) & 0xFF;
		resp[idx++] = stored_can_ids[i] & 0xFF;
	}

	return idx;
}
/* ================= CAN STREAM TASK ================= */
void DATA_Stream_Task(void *arg) {
	can_pkt_t pkt;
	uint8_t payload[256];
	uint8_t frame[256];

	for (;;) {
		if (!sys_mode.bit.stream) {
			vTaskDelay(pdMS_TO_TICKS(10));
			continue;
		}

		uint8_t count = 0;

		/* Wait for first CAN frame */
		xQueueReceive(can_rx_queue, &pkt, portMAX_DELAY);

		uint32_t can_id = CAN_PKT_ID(&pkt);
		uint8_t is_ext = CAN_PKT_IS_EXT(&pkt);

		/* ================= ISO-TP FILTER ================= */

		/* Standard UDS response range */
//        if (!is_ext && ((can_id & 0x7F8) == 0x7E8 || (can_id & 0x7F8) == 0x7C8))
//        if (!is_ext )
//        {
//            uint8_t pci = pkt.data[0] & 0xF0;
//
//            if (IS_ISOTP_PCI(pci))
//            {
//                isotp_on_can_rx(&pkt.hdr, pkt.data);
//                continue;
//            }
//        }
//
//        /* Extended addressing (18DAxxxx) */
//        if (is_ext )
//        {
//            uint8_t pci = pkt.data[0] & 0xF0;
//
//            if (IS_ISOTP_PCI(pci))
//            {
//                isotp_on_can_rx(&pkt.hdr, pkt.data);
//                continue;
//            }
//        }
		uint8_t pci = pkt.data[0] & 0xF0;

		if (IS_ISOTP_PCI(pci)) {
			isotp_on_can_rx(&pkt.hdr, pkt.data);
			continue;
		}

		TickType_t startTick = xTaskGetTickCount();

		/* ================= BATCH STREAM ================= */

		while (count < MAX_CAN_PER_VICP) {
			uint16_t idx;

			if (is_ext) {
				idx = count * EXT_CAN_BYTES;

				payload[idx + 0] = (can_id >> 24) & 0xFF;
				payload[idx + 1] = (can_id >> 16) & 0xFF;
				payload[idx + 2] = (can_id >> 8) & 0xFF;
				payload[idx + 3] = can_id & 0xFF;

				memcpy(&payload[idx + 4], pkt.data, 8);
			} else {
				idx = count * STD_CAN_BYTES;

				payload[idx + 0] = (can_id >> 8) & 0xFF;
				payload[idx + 1] = can_id & 0xFF;

				memcpy(&payload[idx + 2], pkt.data, 8);
			}

			count++;

			if ((xTaskGetTickCount() - startTick) >= CAN_BATCH_TIMEOUT)
				break;

			/* Fetch next packet */
			if (xQueueReceive(can_rx_queue, &pkt, pdMS_TO_TICKS(2)) != pdPASS) {
//                vTaskDelay(pdMS_TO_TICKS(1));
//                continue;
				break;
			}

			can_id = CAN_PKT_ID(&pkt);

			/* ================= ISO-TP FILTER (BATCH) ================= */

//            if (!is_ext)
//            {
//                uint8_t pci = pkt.data[0] & 0xF0;
//
//                if (IS_ISOTP_PCI(pci))
//                {
//                    isotp_on_can_rx(&pkt.hdr, pkt.data);
//                    continue;
//                }
//            }
//
//            if (is_ext )
//            {
//                uint8_t pci = pkt.data[0] & 0xF0;
//
//                if (IS_ISOTP_PCI(pci))
//                {
//                    isotp_on_can_rx(&pkt.hdr, pkt.data);
//                    continue;
//                }
//            }
			uint8_t pci = pkt.data[0] & 0xF0;

			if (IS_ISOTP_PCI(pci)) {
				isotp_on_can_rx(&pkt.hdr, pkt.data);
				continue;
			}

			/* ❌ Do not mix STD & EXT frames */
			if (CAN_PKT_IS_EXT(&pkt) != is_ext)
				break;
		}

		/* ================= SEND STREAM ================= */

		uint8_t payload_len =
				is_ext ? (count * EXT_CAN_BYTES) : (count * STD_CAN_BYTES);

		if (count > 0) {
			uint8_t tx_len = vicp_build_frame(is_ext ? CMD_STREAM_EXTENDED_CAN :
			CMD_STREAM_STANDARD_CAN, payload, payload_len, frame);

			transport_tx_t tx_pkt;
			tx_pkt.len = tx_len;
			memcpy(tx_pkt.data, frame, tx_len);

			if (xQueueSend(transport_tx_queue, &tx_pkt,
					pdMS_TO_TICKS(10)) != pdTRUE) {
				transport_send(frame, tx_len);
			}

		}
	}
}

/* ================= START CAN ================= */

static void CAN_ErrorRecoveryTask(void *argument) {
	(void) argument;

	for (;;) {
		ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
		platform_CAN_RecoverBusError();
	}
}

void CAN_Start_Notifications(CAN_HandleTypeDef *hcan) {
	platform_can_start();
	platform_can_start_notifications();
	if (can_recovery_task_handle == NULL) {
		xTaskCreate(CAN_ErrorRecoveryTask, "CAN_REC", 256,
		NULL,
		tskIDLE_PRIORITY + 2, &can_recovery_task_handle);
	}
}

void CAN_Enable() {
	platform_can_enable();
}

void CAN_Disable(void) {
	platform_can_stop();
	platform_can_disable();
}

/* ================= BAUD CONFIG ================= */

void CAN_Config_Baud(uint8_t baud_code) {
	platform_can_config_baud(baud_code);

}

/* ================= FILTER CONFIG ================= */

void CAN_Config_Filters(uint8_t *payload, uint8_t len) {
	CAN_FilterTypeDef filter = { 0 };

	uint8_t mode = payload[0];   // 0 = clear, 1 = whitelist
	uint8_t id_count = payload[1];

	/* Stop CAN temporarily (NO deinit) */
	platform_can_stop();

	/* -------- CLEAR ALL FILTER BANKS -------- */
	for (uint8_t i = 0; i < MAX_CAN_FILTERS; i++) {
		filter.FilterBank = i;
		filter.FilterActivation = DISABLE;
		sys_mode.bit.can_filter = 0;
		platform_can_config_filter(&filter);
	}

	if (mode == CAN_MODE_WHITELIST) /* WHITELIST MODE */
	{
		CAN_Clear_All_Filters();
		sys_mode.bit.can_filter = 1;
		uint8_t idx = 2;
		uint8_t bank = 0;

		for (uint8_t i = 0; i < id_count && bank < MAX_CAN_FILTERS; i++) {
			uint32_t can_id = ((uint32_t) payload[idx] << 24)
					| ((uint32_t) payload[idx + 1] << 16)
					| ((uint32_t) payload[idx + 2] << 8)
					| (uint32_t) payload[idx + 3];
			idx += 4;

			uint8_t is_ext = (can_id > 0x7FF);

			/* -------- STORE ID -------- */
			if (stored_can_id_count < MAX_CAN_IDS) {
				stored_can_ids[stored_can_id_count++] = can_id;
			}

			memset(&filter, 0, sizeof(filter));

			filter.FilterBank = bank;
			filter.FilterMode = CAN_FILTERMODE_IDMASK;
			filter.FilterScale = CAN_FILTERSCALE_32BIT;
			filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
			filter.FilterActivation = ENABLE;

			if (!is_ext) {
				/* -------- STANDARD ID -------- */
				filter.FilterIdHigh = (can_id << 5) & 0xFFFF;
				filter.FilterIdLow = 0x0000;
				filter.FilterMaskIdHigh = 0xFFE0;   // match all 11 bits
				filter.FilterMaskIdLow = 0x0000;
			} else {
				/* -------- EXTENDED ID -------- */
				filter.FilterIdHigh = (can_id >> 13) & 0xFFFF;

				filter.FilterIdLow = ((can_id << 3) & 0xFFF8) | (1 << 2); // IDE bit

				filter.FilterMaskIdHigh = 0xFFFF;
				filter.FilterMaskIdLow = 0xFFFC;
			}

			platform_can_config_filter(&filter);
			bank++;
		}
	}
//    else if (mode == CAN_MODE_BLACKLIST)
//    {
//        /* Hardware must accept all */
//        sys_mode.bit.can_filter = 1;
//
//        memset(&filter, 0, sizeof(filter));
//        filter.FilterBank = 0;
//        filter.FilterMode = CAN_FILTERMODE_IDMASK;
//        filter.FilterScale = CAN_FILTERSCALE_32BIT;
//        filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
//        filter.FilterActivation = ENABLE;
//
//        filter.FilterIdHigh = 0x0000;
//        filter.FilterIdLow  = 0x0000;
//        filter.FilterMaskIdHigh = 0x0000;
//        filter.FilterMaskIdLow  = 0x0000;
//
//        HAL_CAN_ConfigFilter(&hcan1, &filter);
//
//        /* Store IDs to block */
//        uint8_t idx = 2;
//        can_block_count = id_count;
//
//        if (can_block_count > MAX_BLOCK_IDS)
//            can_block_count = MAX_BLOCK_IDS;
//
//        for (uint8_t i = 0; i < can_block_count; i++)
//        {
//            can_block_list[i] =
//                ((uint32_t)payload[idx]   << 24) |
//                ((uint32_t)payload[idx+1] << 16) |
//                ((uint32_t)payload[idx+2] << 8)  |
//                 (uint32_t)payload[idx+3];
//            idx += 4;
//        }
//    }
	else {
		/* ACCEPT ALL */
		sys_mode.bit.can_filter = 0;
		/* CLEAR STORED IDS */
		stored_can_id_count = 0;
		memset(stored_can_ids, 0, sizeof(stored_can_ids));

		memset(&filter, 0, sizeof(filter));
		filter.FilterBank = 0;
		filter.FilterMode = CAN_FILTERMODE_IDMASK;
		filter.FilterScale = CAN_FILTERSCALE_32BIT;
		filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
		filter.FilterActivation = ENABLE;

		filter.FilterIdHigh = 0x0000;
		filter.FilterIdLow = 0x0000;
		filter.FilterMaskIdHigh = 0x0000;
		filter.FilterMaskIdLow = 0x0000;

		platform_can_config_filter(&filter);
	}

    platform_can_start();

	LOGI("CAN filters updated (mode=%d, count=%d)", mode, id_count);
}

void CAN_Clear_All_Filters(void) {
	CAN_FilterTypeDef filter = { 0 };

	filter.FilterBank = 0;
	filter.FilterMode = CAN_FILTERMODE_IDMASK;
	filter.FilterScale = CAN_FILTERSCALE_32BIT;

	/* Accept ALL */
	filter.FilterIdHigh = 0x0000;
	filter.FilterIdLow = 0x0000;
	filter.FilterMaskIdHigh = 0x0000;
	filter.FilterMaskIdLow = 0x0000;

	filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
	filter.FilterActivation = ENABLE;

    platform_can_config_filter(&filter);
}

void CAN_RecoverBusError(CAN_HandleTypeDef *hcan) {
	uint32_t error = HAL_CAN_GetError(hcan);

	if (error == HAL_CAN_ERROR_NONE)
		return;

	LOGE("CAN error detected 0x%08lX", error);

	if (error & HAL_CAN_ERROR_BOF) {
		LOGE("CAN bus-off triggered, restarting CAN peripheral");
	}

	HAL_CAN_Stop(hcan);
	if (HAL_CAN_DeInit(hcan) != HAL_OK) {
		LOGE("CAN deinit failed during recovery");
		return;
	}

	if (HAL_CAN_Init(hcan) != HAL_OK) {
		LOGE("CAN reinit failed during recovery");
		return;
	}

	HAL_CAN_Start(hcan);
	HAL_CAN_ActivateNotification(hcan,
	CAN_IT_RX_FIFO0_MSG_PENDING |
	CAN_IT_ERROR |
	CAN_IT_ERROR_WARNING |
	CAN_IT_ERROR_PASSIVE |
	CAN_IT_BUSOFF |
	CAN_IT_LAST_ERROR_CODE);
	LOGI("CAN recovered from error");
}

void HAL_CAN_ErrorCallback(CAN_HandleTypeDef *hcan) {
	if (hcan->Instance == CAN1) {
		BaseType_t xHigherPriorityTaskWoken = pdFALSE;

		if (can_recovery_task_handle != NULL) {
			vTaskNotifyGiveFromISR(can_recovery_task_handle,
					&xHigherPriorityTaskWoken);
		}

		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
	}
}
