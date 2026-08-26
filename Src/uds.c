/*
 * uds.c
 *
 *  Created on: Dec 22, 2025
 *      Author: Sriram
 */



#include "uds.h"
#include "can.h"
#include <string.h>
#include "hw_config.h"
#include "isotp.h"
/* ================= EXTERNALS ================= */

extern CAN_HandleTypeDef hcan1;

/* ================= API ================= */

void uds_request(uint32_t can_id, uint8_t *uds, uint8_t uds_len)
{
    CAN_TxHeaderTypeDef tx;
    uint8_t data[8] = {0};
    uint32_t mb;

    if (uds_len > 7)
        return;   // Only ISO-TP Single Frame supported

    /* Decide CAN ID type */
    if (can_id > 0x7FF)
    {
        tx.ExtId = can_id;
        tx.IDE   = CAN_ID_EXT;
    }
    else
    {
        tx.StdId = (uint16_t)can_id;
        tx.IDE   = CAN_ID_STD;
    }

    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;

    /* ISO-TP Single Frame format */
    data[0] = uds_len;               // SF length
    memcpy(&data[1], uds, uds_len);  // UDS payload

    if (tx.IDE == CAN_ID_STD)
    {
        isotp_last_req_std_id = tx.StdId;
    }
    else
    {
        isotp_last_req_ext_id = tx.ExtId;
    }

//    platform_can_add_tx_message(&tx, data, &mailbox);
    platform_can_add_tx_message(&tx, data, &mb);
}
