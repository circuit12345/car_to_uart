#ifndef GPIO_STATUS_H
#define GPIO_STATUS_H
#include "main.h"
#include "FreeRTOS.h"
#include "can.h"
#include "system_status.h"
#include "vicp.h"
#include <string.h>
#include "can.h"
#include "transport.h"
#include "vicp_task.h"
#include "log.h"

typedef union
{
    struct
    {
        uint8_t bit0 : 1;
        uint8_t bit1 : 1;
        uint8_t bit2 : 1;
        uint8_t bit3 : 1;
        uint8_t bit4 : 1;
        uint8_t bit5 : 1;
        uint8_t bit6 : 1;
        uint8_t bit7 : 1;
    };

    uint8_t FullByte;

} BitFieldByte;

typedef union
{
    struct
    {
        BitFieldByte byte0;
        BitFieldByte byte1;
        BitFieldByte byte2;
        BitFieldByte byte3;
        BitFieldByte byte4;
        BitFieldByte byte5;
        BitFieldByte byte6;
        BitFieldByte byte7;
    };

    uint8_t bytes[8];      /* Array access */
    uint64_t FullCANdata;  /* 64-bit access */

} CANDataPayload;
typedef struct
{
    uint32_t period_ms;
} GpioTaskParams_t;
extern CANDataPayload payload;

void Enqueue_UserDefined_CanFrames(void);
void UserGpioCan_Task(void *argument);
void gpio_task(uint32_t delay_ms);
void gpio_task_stop(void);
#endif
