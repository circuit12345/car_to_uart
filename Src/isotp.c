/*
 * isotp.c
 *
 *  Created on: Dec 22, 2025
 *      Author: Sriram
 */

#include "isotp.h"
#include "vicp.h"
#include "can.h"
#include <string.h>
#include "vicp_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "hw_config.h"/* ================= CONFIG ================= */

#define MAX_ISOTP_FRAMES    16
#define MAX_VICP_PAYLOAD   240

/* dynamic ISO-TP session control */
#define MAX_ISOTP_SESSIONS  8
#define ISOTP_SESSION_TIMEOUT pdMS_TO_TICKS(1000)
#define ISOTP_CF_TIMEOUT_MS   50   // abort transfer if no CF within 50ms

/* ================= EXTERNALS ================= */

//extern CAN_HandleTypeDef hcan1;
extern void transport_send(uint8_t *frame, uint8_t len);
extern QueueHandle_t transport_tx_queue;

/* ================= INTERNAL STATE ================= */

static isotp_raw_frame_t frames[MAX_ISOTP_FRAMES];
static uint8_t  frame_count = 0;
static uint16_t expected_len = 0;
static uint16_t collected_len = 0;
static uint8_t  is_active = 0;
static TickType_t last_frame_tick = 0;   // transfer watchdog timer

uint32_t isotp_last_req_std_id = 0;
uint32_t isotp_last_req_ext_id = 0;
//static uint8_t  isotp_last_req_ide    = CAN_ID_STD;
/* ================= ISO-TP SESSION TABLE ================= */

typedef struct
{
    uint32_t can_id;
    uint8_t  is_ext;
    uint8_t  next_sn;
    TickType_t last_tick;
    uint8_t active;
} isotp_session_t;

static isotp_session_t sessions[MAX_ISOTP_SESSIONS];

/* ================= SESSION HELPERS ================= */

static isotp_session_t* sess_find(uint32_t id, uint8_t ext)
{
    for (int i = 0; i < MAX_ISOTP_SESSIONS; i++)
    {
        if (sessions[i].active &&
            sessions[i].can_id == id &&
            sessions[i].is_ext == ext)
            return &sessions[i];
    }
    return NULL;
}

static isotp_session_t* sess_alloc(uint32_t id, uint8_t ext)
{
    for (int i = 0; i < MAX_ISOTP_SESSIONS; i++)
    {
        if (!sessions[i].active)
        {
            sessions[i].active = 1;
            sessions[i].can_id = id;
            sessions[i].is_ext = ext;
            sessions[i].next_sn = 1;
            sessions[i].last_tick = xTaskGetTickCount();
            return &sessions[i];
        }
    }
    return NULL;
}

static void sess_cleanup(void)
{
    TickType_t now = xTaskGetTickCount();

    for (int i = 0; i < MAX_ISOTP_SESSIONS; i++)
    {
        if (sessions[i].active &&
           (now - sessions[i].last_tick) > ISOTP_SESSION_TIMEOUT)
        {
            sessions[i].active = 0;
        }
    }
}

/* ================= ISO-TP VALIDATION ================= */

static uint8_t isotp_validate_frame(CAN_RxHeaderTypeDef *rx_hdr, uint8_t *data)
{
    uint32_t id = (rx_hdr->IDE == CAN_ID_EXT) ? rx_hdr->ExtId : rx_hdr->StdId;
    uint8_t ext = (rx_hdr->IDE == CAN_ID_EXT);

    uint8_t pci = data[0] & 0xF0;
    uint8_t low = data[0] & 0x0F;

    isotp_session_t *s = sess_find(id, ext);

    /* ---------- SINGLE FRAME ---------- */
    if (pci == 0x00)
    {
        uint8_t len = data[0] & 0x0F;
        if (len > 7) return 0;
        return 1;
    }

    /* ---------- FIRST FRAME ---------- */
    if (pci == 0x10)
    {
        uint16_t len = ((data[0] & 0x0F) << 8) | data[1];

        /* reject fake multi-frame */
        if (len <= 7)
            return 0;

        /* payload sanity check (avoid empty FF) */
        uint8_t empty = 1;
        for (int i = 2; i < 8; i++)
        {
            if (data[i] != 0x00)
            {
                empty = 0;
                break;
            }
        }

        if (empty)
            return 0;

        if (!s)
            s = sess_alloc(id, ext);

        if (!s)
            return 0;

        s->next_sn = 1;
        s->last_tick = xTaskGetTickCount();
        return 1;
    }

    /* ---------- CONSECUTIVE FRAME ---------- */
    if (pci == 0x20 && s)
    {
        if (low != (s->next_sn & 0x0F))
        {
            s->active = 0;
            return 0;
        }

        s->next_sn++;
        s->last_tick = xTaskGetTickCount();
        return 1;
    }

    /* ---------- FLOW CONTROL ---------- */
    if (pci == 0x30 && s)
    {
        s->last_tick = xTaskGetTickCount();
        return 1;
    }

    return 0;
}

/* ================= RESET ================= */

static void isotp_reset(void)
{
    frame_count   = 0;
    expected_len  = 0;
    collected_len = 0;
    is_active     = 0;
}

void isotp_init(void)
{
    memset(sessions, 0, sizeof(sessions));
    isotp_reset();
}

/* ================= FLOW CONTROL ================= */
//
//static void isotp_send_fc(CAN_RxHeaderTypeDef *rx_hdr)
//{
//    CAN_TxHeaderTypeDef tx;
//    uint8_t d[8] = {0};
//    uint32_t mb;
//
//    tx.RTR = CAN_RTR_DATA;
//    tx.DLC = 8;
//
//    if (rx_hdr->IDE == CAN_ID_EXT)
//    {
//        uint32_t rx_id = rx_hdr->ExtId;
//
//        uint8_t prio = (rx_id >> 26) & 0x07;
//        uint8_t pf   = (rx_id >> 16) & 0xFF;
//        uint8_t ps   = (rx_id >> 8)  & 0xFF;
//        uint8_t sa   = rx_id & 0xFF;
//
//        tx.ExtId =
//            (prio << 26) |
//            (pf   << 16) |
//            (sa   << 8)  |
//            (ps);
//
//        tx.IDE = CAN_ID_EXT;
//    }
//    else
//    {
//        tx.StdId = rx_hdr->StdId - 8;
//        tx.IDE   = CAN_ID_STD;
//    }
//
//    d[0] = 0x30;
//    d[1] = 0x00;
//    d[2] = 0x00;
//
//    platform_can_add_tx_message(&tx, d, &mb);
//}
static void isotp_send_fc(CAN_RxHeaderTypeDef *rx_hdr)
{
    CAN_TxHeaderTypeDef tx;
    uint8_t d[8] = {0};
    uint32_t mb;

    memset(&tx, 0, sizeof(tx));

    tx.RTR = CAN_RTR_DATA;
    tx.DLC = 8;

    if (rx_hdr->IDE == CAN_ID_EXT)
    {
        /* Extended ID:
         * Send FC to the same request ID.
         * Example:
         * Req  : 18DB33F1
         * Resp : 18DAF133
         * FC   : 18DB33F1
         */
        tx.IDE   = CAN_ID_EXT;
        tx.ExtId = isotp_last_req_ext_id;
    }
    else
    {
        tx.IDE = CAN_ID_STD;

        if (isotp_last_req_std_id == 0x7DF)
        {
            /* Functional request.
             * ECU response:
             * 7E8 -> FC to 7E0
             * 7E9 -> FC to 7E1
             * ...
             * 7EF -> FC to 7E7
             */
            if ((rx_hdr->StdId >= 0x7E8) && (rx_hdr->StdId <= 0x7EF))
            {
                tx.StdId = rx_hdr->StdId - 8;
            }
            else
            {
                /* Fallback */
                tx.StdId = isotp_last_req_std_id;
            }
        }
        else
        {
            /* Physical request:
             * Send FC to the same request ID.
             *
             * Examples:
             * Req : 7E0 -> FC : 7E0
             * Req : 763 -> FC : 763
             * Req : 700 -> FC : 700
             */
            tx.StdId = isotp_last_req_std_id;
        }
    }

    /* Flow Control (Continue To Send) */
    d[0] = 0x30;
    d[1] = 0x00;      /* Block Size = 0 */
    d[2] = 0x00;      /* STmin = 0 ms */

    platform_can_add_tx_message(&tx, d, &mb);
}
/* ================= MAIN RX ================= */

void isotp_on_can_rx(CAN_RxHeaderTypeDef *rx_hdr, uint8_t *data)
{
    /* -------- Transfer Timeout Watchdog -------- */
    if (is_active)
    {
        TickType_t now = xTaskGetTickCount();

        if ((now - last_frame_tick) > pdMS_TO_TICKS(ISOTP_CF_TIMEOUT_MS))
        {
            /* ECU stopped mid-transfer → reset safely */
            isotp_reset();
        }
    }
    sess_cleanup();

    /* validate ISO-TP frame */
    if (!isotp_validate_frame(rx_hdr, data))
        return;

    uint8_t pci = data[0] & 0xF0;

    if (frame_count >= MAX_ISOTP_FRAMES)
        return;

    /* save CAN ID */
    if (rx_hdr->IDE == CAN_ID_EXT)
        frames[frame_count].can_id = rx_hdr->ExtId;
    else
        frames[frame_count].can_id = rx_hdr->StdId;

    memcpy(frames[frame_count].data, data, 8);
    frame_count++;

    /* ---------- Single Frame ---------- */
    if (pci == 0x00)
    {
        goto send_result;
    }

    /* ---------- First Frame ---------- */
    else if (pci == 0x10)
    {
        expected_len  = ((data[0] & 0x0F) << 8) | data[1];
        collected_len = 6;
        is_active     = 1;

        last_frame_tick = xTaskGetTickCount();   // start watchdog

        isotp_send_fc(rx_hdr);
    }

    /* ---------- Consecutive Frame ---------- */
    else if (pci == 0x20 && is_active)
    {
    	 last_frame_tick = xTaskGetTickCount();
        collected_len += 7;

        if (collected_len >= expected_len)
        {
            goto send_result;
        }
    }

    return;

/* ================= SEND VICP ================= */

send_result:
    {
        uint8_t payload[MAX_VICP_PAYLOAD];
        uint16_t idx = 0;

        for (uint8_t i = 0; i < frame_count; i++)
        {
            payload[idx++] = (frames[i].can_id >> 8) & 0xFF;
            payload[idx++] = frames[i].can_id & 0xFF;

            memcpy(&payload[idx], frames[i].data, 8);
            idx += 8;
        }

        uint8_t frame[256];

        uint8_t tx_len = vicp_build_frame(
                            CMD_UDS_RESPONSE,
                            payload,
                            idx,
                            frame
                        );

        transport_tx_t tx_pkt;
        tx_pkt.len = tx_len;
        memcpy(tx_pkt.data, frame, tx_len);

        xQueueSend(transport_tx_queue, &tx_pkt, portMAX_DELAY);

        isotp_reset();
    }
}
