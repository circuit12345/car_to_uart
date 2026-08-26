/*
 * log.c
 *
 *  Created on: Dec 28, 2025
 *      Author: Sriram
 */
#include "log.h"
#include "transport.h"
#include "main.h"
#include "usbd_cdc_if.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"

#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/* ================= EXTERNALS ================= */
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;
/* ================= INTERNAL ================= */

static volatile bool log_enabled = true;
static volatile log_level_t current_level = LOG_LVL_DEBUG;


//static char log_buf[LOG_MAX_LEN];

/* ================= NEW: LOG QUEUE ================= */

#define LOG_QUEUE_LEN   32

typedef struct {
    uint16_t len;
    char buf[LOG_MAX_LEN];
} log_msg_t;

static QueueHandle_t log_queue;

/* ================= HELPERS ================= */

static const char *lvl_str(log_level_t lvl)
{
    switch (lvl) {
        case LOG_LVL_ERROR: return "E";
        case LOG_LVL_WARN:  return "W";
        case LOG_LVL_INFO:  return "I";
        case LOG_LVL_DEBUG: return "D";
        case LOG_LVL_RAW:   return "R";
        default:            return "?";
    }
}

/* ================= INIT ================= */

void log_init(void)
{
    log_enabled = true;
    current_level = LOG_LVL_DEBUG;

    /* CREATE QUEUE */
    log_queue = xQueueCreate(LOG_QUEUE_LEN, sizeof(log_msg_t));
}

/* ================= NEW: LOG TASK ================= */

static void Log_Task(void *arg)
{
    log_msg_t msg;

    for (;;)
    {
        if (xQueueReceive(log_queue, &msg, portMAX_DELAY) == pdPASS)
        {
            /* EXISTING TRANSPORT SWITCH IS USED */
#ifdef TRANSPORT_USB
        	 platform_uart_transmit((const uint8_t *)msg.buf, msg.len, 50);

#elif defined(TRANSPORT_UART)
//            CDC_Transmit_FS((uint8_t *)msg.buf, msg.len);
        	 platform_uart_transmit((const uint8_t *)msg.buf, msg.len, 50);
#endif
        }
    }
}

void log_task_start(void)
{
    xTaskCreate(
        Log_Task,
        "LogTask",
        512,
        NULL,
        tskIDLE_PRIORITY + 1,   // LOW priority
        NULL
    );
}

/* ================= CONTROL ================= */

void log_enable(bool en)
{
    log_enabled = en;
}

void log_set_level(log_level_t lvl)
{
    current_level = lvl;
}

/* ================= PRINTF ================= */

void log_printf(log_level_t lvl, const char *fmt, ...)
{
#if LOG_ENABLE
    if (!log_enabled)
        return;

    if (lvl > current_level)
        return;

    log_msg_t msg;
//    uint32_t ts = HAL_GetTick();

    int hdr_len = snprintf(
        msg.buf,
        LOG_MAX_LEN,
        "[%s] ",
        lvl_str(lvl)
    );

    if (hdr_len < 0 || hdr_len >= LOG_MAX_LEN)
        return;

    va_list args;
    va_start(args, fmt);

    int body_len = vsnprintf(
        &msg.buf[hdr_len],
        LOG_MAX_LEN - hdr_len - 2,
        fmt,
        args
    );

    va_end(args);

    if (body_len <= 0)
        return;

    msg.len = hdr_len + body_len;
    msg.buf[msg.len++] = '\r';
    msg.buf[msg.len++] = '\n';

    /* 🔥 NON-BLOCKING */
    if (log_queue)
        xQueueSend(log_queue, &msg, 0);
#endif
}

/* ================= BINARY DUMP ================= */

void log_dump(log_level_t lvl,
              const char *tag,
              const uint8_t *data,
              uint16_t len)
{
#if LOG_ENABLE
    if (!log_enabled || lvl > current_level || !data || len == 0)
        return;

    log_msg_t msg;
    uint32_t ts = HAL_GetTick();

    int pos = snprintf(
        msg.buf,
        LOG_MAX_LEN,
        "[%lu][%s][%s] ",
        ts,
        lvl_str(lvl),
        tag ? tag : "BIN"
    );

    for (uint16_t i = 0; i < len && pos < (LOG_MAX_LEN - 4); i++)
    {
        pos += snprintf(
            &msg.buf[pos],
            LOG_MAX_LEN - pos,
            "%02X ",
            data[i]
        );
    }

    msg.buf[pos++] = '\r';
    msg.buf[pos++] = '\n';
    msg.len = pos;

    if (log_queue)
        xQueueSend(log_queue, &msg, 0);
#endif
}
