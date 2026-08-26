/*
 * system_status.h
 *
 *  Created on: Dec 24, 2025
 *      Author: Sriram
 */

/*
 * system_status.h
 *
 *  Created on: Jan 2026
 *  Author: Sriram
 */

#ifndef SYSTEM_STATUS_H
#define SYSTEM_STATUS_H

#include <stdint.h>
#include "FreeRTOS.h"
#include "timers.h"
#include "main.h"
/* ================= CONFIG ================= */

#define SW_VERSION_MAJOR  2 // MAJOR
#define SW_VERSION_MINOR  1 // MINOR
#define SW_VERSION_PATCH  7 // PATCH
#define SYS_STATUS_INTERVAL_MS   1000   // 1 seconds
#define IGN_LOW_POWER_TIMEOUT_MS  (1UL * 60UL * 1000UL)

/* ================= FLAGS ================= */

extern uint8_t can_enabled;
extern uint8_t kline_enabled;
extern uint8_t kline_bus_ok;
typedef struct
{
    uint8_t can     	: 1;   // bit0 	→ CAN
    uint8_t kline   	: 1;   // bit1 	→ KLINE
    uint8_t can_filter  : 1;   // bit2 	→ FILTER
    uint8_t stream 		: 1;   // bit3 	→ CAN STREAM
    uint8_t kline_bus  	: 1;   // bit4 	→ KLINE BUS INIT
    uint8_t lowpower    : 1;   // bit5 	→ RESERVED
    uint8_t hws   		: 1;   // bit6 	→ RESERVED
    uint8_t rsv7   		: 1;   // bit7 	→ RESERVED

    uint8_t group_0   	: 1;   // bit8 	→ GROUP 0
    uint8_t group_1     : 1;   // bit9 	→ GROUP 1
    uint8_t group_2  	: 1;   // bit10 → GROUP 2
    uint8_t group_3     : 1;   // bit11 → GROUP 3
    uint8_t group_4 	: 1;   // bit12 → GROUP 4
    uint8_t group_5  	: 1;   // bit13 → GROUP 5
    uint8_t rsv8   		: 1;   // bit14 → RESERVED
    uint8_t rsv9   		: 1;   // bit15 → RESERVED
} mode_bits_t;

typedef union
{
    uint16_t      value;   // 0x00 – 0xFF (system status)
    mode_bits_t   bit;     // individual flags
} system_mode_t;

extern system_mode_t sys_mode;

/* ================= API ================= */

void SystemStatus_Init(void);
void SystemStatus_Enable(uint8_t enable);
void SystemStatus_SetInterval(uint16_t interval_ms);
void Lowpower_SetInterval(uint16_t interval_ms);
#endif


