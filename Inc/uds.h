/*
 * uds.h
 *
 *  Created on: Dec 22, 2025
 *      Author: Sriram
 */

#ifndef UDS_H
#define UDS_H

#include <stdint.h>
#include "system_status.h"
/* Send UDS payload (e.g. 22 F1 90) */
//void uds_request(uint8_t *payload, uint8_t len);
void uds_request(uint32_t can_id, uint8_t *uds, uint8_t uds_len);
#endif /* INC_UDS_H_ */
