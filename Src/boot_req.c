/*
 * boot_req.c
 *
 *  Created on: Jan 9, 2026
 *      Author: Sriram
 */

#include "boot_req.h"
#include "hw_config.h"

/* Goes to .bss → survives software reset */


void App_RequestOTA(void)
{
    __disable_irq();

    ota_request_flag = OTA_REQUEST_MAGIC;

    __DSB();
    __ISB();
    SCB->AIRCR = (0x5FA << 16) | (1 << 2);

}


