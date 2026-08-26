/*
 * obd.c
 *
 *  Created on: Dec 20, 2025
 *      Author: Sriram
 */

#include "obd.h"
#include "can.h"
#include "vicp.h"
#include <string.h>
#include "hw_config.h"
/* ================= EXTERNALS ================= */
obd_group_t obd_groups[MAX_GROUPS];
extern CAN_HandleTypeDef hcan1;
extern void transport_send(uint8_t *frame, uint8_t len);


/* ================= START / STOP ================= */

void OBD_Send(uint32_t can_id, uint8_t mode, uint8_t pid)
{
    CAN_TxHeaderTypeDef tx = {0};
    uint8_t data[8] = {0};
    uint32_t mb;

    if (can_id > 0x7FF)
    {
        tx.IDE = CAN_ID_EXT;
        tx.ExtId = can_id;
    }
    else
    {
        tx.IDE = CAN_ID_STD;
        tx.StdId = can_id & 0x7FF;
    }

    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;

    data[0] = (mode == 0x03 || mode == 0x07 || mode == 0x0A) ? 0x01 : 0x02;
    data[1] = mode;
    data[2] = pid;
    platform_can_add_tx_message(&tx, data, &mb);

}

//void OBD_Poll_Init(void)
//{
//    TickType_t now = xTaskGetTickCount();
//
//    for (int i = 0; i < MAX_GROUPS; i++)
//    {
//        obd_group_t *g = &obd_groups[i];
//        if (!g->enabled) continue;
//
//        /* Spread groups so they don't fire at same time */
//        TickType_t offset = (i * 7) % g->cycle_ms;  // simple phase shift
//
//        g->last_tick = now + pdMS_TO_TICKS(offset);
//        g->pid_index = 0;
//    }
//}

void OBD_Poll_Task(void *arg){

	    for (;;)
	    {
	        TickType_t now = xTaskGetTickCount();

	        for (int i = 0; i < MAX_GROUPS; i++)
	        {
	            obd_group_t *g = &obd_groups[i];
	            if (!g->enabled) continue;

	            if ((now - g->last_tick) >= pdMS_TO_TICKS(g->cycle_ms))
	            {
//	                /* ✅ PROTECT bxCAN — keep at least 1 mailbox free */
//	                if (HAL_CAN_GetTxMailboxesFreeLevel(&hcan1) <= 1)
//	                {
//	                    /* Skip this round — try next tick */
//	                    continue;
//	                }
	                uint8_t pid = g->pids[g->pid_index];

	                OBD_Send(
	                    g->can_id,
	                    g->mode,
	                    pid
	                );

	                g->pid_index++;
	                if (g->pid_index >= g->pid_count)
	                    g->pid_index = 0;

	                g->last_tick = now;
	            }
	        }

	        vTaskDelay(pdMS_TO_TICKS(2));   // 2 ms resolution
	    }


}
