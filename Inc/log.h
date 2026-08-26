/*
 * log.h
 *
 *  Created on: Dec 28, 2025
 *      Author: Sriram
 */


#ifndef LOG_H
#define LOG_H

#include <stdint.h>
#include <stdbool.h>

/* ================= CONFIG ================= */

#define LOG_ENABLE   1
#define LOG_MAX_LEN  128

/* ================= LOG LEVELS ================= */

typedef enum {
    LOG_LVL_NONE = 0,
    LOG_LVL_ERROR,
    LOG_LVL_WARN,
    LOG_LVL_INFO,
    LOG_LVL_DEBUG,
    LOG_LVL_RAW
} log_level_t;

/* ================= API ================= */

void log_init(void);
void log_task_start(void);   // ✅ NEW
void log_enable(bool en);
void log_set_level(log_level_t lvl);

void log_printf(log_level_t lvl, const char *fmt, ...);

void log_dump(log_level_t lvl,
              const char *tag,
              const uint8_t *data,
              uint16_t len);

/* ================= SHORT MACROS ================= */

#if LOG_ENABLE

#define LOGE(...) log_printf(LOG_LVL_ERROR, __VA_ARGS__)
#define LOGW(...) log_printf(LOG_LVL_WARN,  __VA_ARGS__)
#define LOGI(...) log_printf(LOG_LVL_INFO,  __VA_ARGS__)
#define LOGD(...) log_printf(LOG_LVL_DEBUG, __VA_ARGS__)
#define LOG_BIN(tag, buf, len) log_dump(LOG_LVL_RAW, tag, buf, len)

#else

#define LOGE(...)
#define LOGW(...)
#define LOGI(...)
#define LOGD(...)
#define LOG_BIN(tag, buf, len)

#endif

#endif /* LOG_H */

