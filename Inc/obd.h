/*
 * obd.h
 *
 *  Created on: Dec 20, 2025
 *      Author: Sriram
 */

#ifndef OBD_H
#define OBD_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "system_status.h"
/* ================= CONFIG ================= */

#define MAX_OBD_PIDS   250
//
#define MAX_GROUPS        6
#define MAX_PID_PER_GRP   100

typedef struct
{
    uint8_t  enabled;

    uint32_t can_id;
    uint16_t cycle_ms;
    uint8_t  mode;

    uint8_t  pid_count;
//    uint8_t *pids;
    uint8_t  pids[MAX_PID_PER_GRP];

    uint8_t  pid_index;
    TickType_t last_tick;
} obd_group_t;

extern obd_group_t obd_groups[MAX_GROUPS];
//obd_group_t *obd_groups = NULL;
//uint8_t obd_group_count = 0;

//
/* ================= API ================= */

/* Called from c2c_handle() */
void OBD_StartPolling(uint8_t mode,
                      uint8_t *pid_list,
                      uint8_t pid_count,
                      uint16_t interval_ms);

void OBD_StopPolling(void);

/* RTOS task */
void OBD_Poll_Task(void *arg);
//void OBD_Poll_Init(void);
void OBD_Send(uint32_t can_id, uint8_t mode, uint8_t pid);
/* CAN RX hook (called from CAN RX processing) */
void OBD_Handle_CAN_Response(uint32_t can_id, uint8_t *data);
//void obd_init_groups(uint8_t group_count);
#endif
/* INC_OBD_H_ */
