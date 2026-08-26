/*
 * isotp.h
 *
 *  Created on: Dec 22, 2025
 *      Author: Sriram
 */
#ifndef ISOTP_H
#define ISOTP_H

#include <stdint.h>
#include "system_status.h"

/* RAW ISO-TP CAN frame */
typedef struct {
    uint16_t can_id;
    uint8_t  data[8];
} isotp_raw_frame_t;

extern uint32_t isotp_last_req_std_id;
extern uint32_t isotp_last_req_ext_id;
/* API */
void isotp_init(void);
//void isotp_on_can_rx(uint16_t can_id, uint8_t *data);

void isotp_on_can_rx(CAN_RxHeaderTypeDef *rx_hdr, uint8_t *data);
#endif /* INC_ISOTP_H_ */
