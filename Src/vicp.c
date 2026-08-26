/*
 * vicp.c
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */

#include "vicp.h"
#include "vicp_task.h"
#include "bl_ota_header.h"
#include "can.h"
#include <string.h>
/* ----------------------------------------------------
 * Parse VICP frame
 * Frame: AA 55 | CMD | LEN | PAYLOAD | CHK
 * CHK = ~(CMD + LEN + PAYLOAD)
 * ---------------------------------------------------- */

extern QueueHandle_t transport_tx_queue;
bool vicp_parse_frame(uint8_t *buffer, uint16_t len, vicp_frame_t *frame)
{
    if (len < VICP_FRAME_OVERHEAD)
        return false;

    if (buffer[0] != VICP_START_BYTE_1 ||
        buffer[1] != VICP_START_BYTE_2)
        return false;

    uint8_t cmd  = buffer[2];
    uint8_t plen = buffer[3];

    /* total length = 5 + payload */
    if (len < (5 + plen))
        return false;

    uint8_t checksum = 0;
    for (uint8_t i = 2; i < (4 + plen); i++)
        checksum += buffer[i];

    checksum ^= 0xFF;

    if (checksum != buffer[4 + plen])
        return false;

    frame->start[0] = buffer[0];
    frame->start[1] = buffer[1];
    frame->cmd = cmd;
    frame->len = plen;

    for (uint8_t i = 0; i < plen; i++)
        frame->payload[i] = buffer[4 + i];

    frame->checksum = buffer[4 + plen];

    return true;
}

/* ----------------------------------------------------
 * Build VICP frame
 * Returns total frame length
 * ---------------------------------------------------- */
uint8_t vicp_build_frame(uint8_t cmd,
                         uint8_t *payload,
                         uint8_t len,
                         uint8_t *frame)
{
    frame[0] = VICP_START_BYTE_1;
    frame[1] = VICP_START_BYTE_2;
    frame[2] = cmd;
    frame[3] = len;

    uint8_t checksum = cmd + len;

    for (uint8_t i = 0; i < len; i++) {
        frame[4 + i] = payload[i];
        checksum += payload[i];
    }

    frame[4 + len] = checksum ^ 0xFF;

    return (5 + len);   /* total frame size */
}

/* ----------------------------------------------------
 * Send frame
 * ---------------------------------------------------- */
void vicp_send_frame(vicp_send_fn send, uint8_t *frame, uint8_t len)
{
    if (send)
        send(frame, len);
}

/* ----------------------------------------------------
 * Handle incoming request
 * ---------------------------------------------------- */
void vicp_handle_request(vicp_send_fn send,
                         vicp_handle_fn handle,
                         vicp_frame_t *req)
{
    uint8_t payload[VICP_MAX_PAYLOAD];
    uint8_t frame[TX_MAX_LEN];
    uint8_t tx_len;

    switch (req->cmd)
    {
        case CMD_START_CAN_STREAM:
        case CMD_STOP_CAN_STREAM:
        case CMD_REQ_STANDARD_CAN:
        case CMD_REQ_EXTENDED_CAN:
        case CMD_START_OBD_POLLING:
        case CMD_STOP_OBD_POLLING:
        case CMD_UDS_REQUEST:
        case CMD_DEVICE_CONFIG:
        case CMD_DEVICE_RESET:
        case CMD_CAN_BAUD_CONFIG:
        case CMD_CAN_FILTER_CONFIG:
        case CMD_KLINE_PID_POLL:
        case CMD_SWITCH_TO_BOOT:
        case CMD_STOP_ALL_GROUPS:
        case CMD_SYS_STATUS_PERIOD:
        case CMD_LOWPOWER_TMR:
        case CMD_HWS:

            /* ACK = { original_cmd, status } */
            payload[0] = req->cmd;
            payload[1] = 0x00;   /* OK */

            tx_len = vicp_build_frame(CMD_ACK, payload, 2, frame);
            vicp_send_frame(send, frame, tx_len);

            /* forward to upper layer (CAN / OBD / UDS) */
            if (handle)
                handle(req);
            break;
        case CMD_BW_VER_REQ:
        {
            uint32_t bl_version = OTA_HDR->bootloader_version;

            payload[0] = (bl_version >> 16) & 0xFF;
            payload[1] = (bl_version >> 8) & 0xFF;
            payload[2] = bl_version & 0xFF;

            tx_len = vicp_build_frame(CMD_BW_VER_REQ, payload, 3, frame);
            vicp_send_frame(send, frame, tx_len);
        }
        break;
        case CMD_FILTER_IDS:
        {
            uint16_t idx = 0;

            /* First byte = number of IDs */
            payload[idx++] = stored_can_id_count;

            /* Add all stored CAN IDs */
            for (uint8_t i = 0; i < stored_can_id_count; i++)
            {
                uint32_t id = stored_can_ids[i];

                payload[idx++] = (id >> 24) & 0xFF;
                payload[idx++] = (id >> 16) & 0xFF;
                payload[idx++] = (id >> 8)  & 0xFF;
                payload[idx++] = (id)       & 0xFF;

                /* Safety: prevent overflow */
                if (idx >= VICP_MAX_PAYLOAD - 4)
                    break;
            }
//            tx_len = vicp_build_frame(CMD_FILTER_IDS, payload, idx, frame);
//
////            transport_tx_t tx_pkt;
////            tx_pkt.len = tx_len;
////
////            // Copy frame into queue packet
////            memcpy(tx_pkt.data, frame, tx_len);
////
////            // Send to queue
////            xQueueSend(transport_tx_queue, &tx_pkt, 0);
            tx_len = vicp_build_frame(CMD_FILTER_IDS, payload, idx, frame);
            vicp_send_frame(send, frame, tx_len);

//            LOGI("Sent %d CAN filter IDs", stored_can_id_count);
        }
        break;
        default:
            /* NACK = { original_cmd, error_code } */
            payload[0] = req->cmd;
            payload[1] = 0x01;   /* unknown command */

            tx_len = vicp_build_frame(CMD_NACK, payload, 2, frame);
            vicp_send_frame(send, frame, tx_len);
            break;
    }
}
