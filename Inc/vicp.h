/*
 * vicp.h
 *
 *  Created on: Dec 19, 2025
 *      Author: Sriram
 */

#ifndef VICP_H
#define VICP_H

#include <stdint.h>
#include <stdbool.h>

#define VICP_START_BYTE_1   0xAA
#define VICP_START_BYTE_2   0x55
#define VICP_MAX_PAYLOAD    255
#define VICP_FRAME_OVERHEAD 5

// Command codes - Android → VIC
#define CMD_START_CAN_STREAM    0x10
#define CMD_STOP_CAN_STREAM     0x11
#define CMD_REQ_STANDARD_CAN    0x12
#define CMD_REQ_EXTENDED_CAN    0x13
#define CMD_SWITCH_TO_BOOT    	0x14
#define CMD_SYS_STATUS_PERIOD   0x15
#define CMD_BW_VER_REQ			0x16
#define CMD_FILTER_IDS			0x17
#define	CMD_LOWPOWER_TMR		0x18
#define	CMD_HWS					0x19
#define CMD_START_OBD_POLLING   0x21
#define CMD_STOP_OBD_POLLING    0x22
#define CMD_KLINE_PID_POLL		0x23
#define CMD_STOP_ALL_GROUPS     0x24
#define CMD_UDS_REQUEST         0x30
#define CMD_DEVICE_CONFIG       0x40
#define CMD_CAN_BAUD_CONFIG    	0x41
#define CMD_CAN_FILTER_CONFIG  	0x42
#define CMD_DEVICE_RESET        0x50

// Command codes - VIC → Android
#define CMD_STATUS_RESPONSE     0x80
#define CMD_ACK                 0x81
#define CMD_NACK                0x82
#define CMD_STREAM_STANDARD_CAN 0x90
#define CMD_STREAM_EXTENDED_CAN 0x91
#define CMD_STREAM_OBD_RESPONSE 0x92
#define CMD_KLINE_RESPONSE  	0x93
#define CMD_UDS_RESPONSE        0xA0
#define CMD_UDS_NRC             0xA1
#define CMD_UDS_FLOW_CONTROL    0xA2
#define CMD_UDS_ERROR           0xA3

typedef struct {
    uint8_t start[2];
    uint8_t cmd;
    uint8_t len;
    uint8_t payload[VICP_MAX_PAYLOAD];
    uint8_t checksum;
} vicp_frame_t;

typedef void (*vicp_send_fn)(uint8_t *frame, uint8_t len);
typedef void (*vicp_handle_fn)(vicp_frame_t *req);

bool vicp_parse_frame(uint8_t *buffer, uint16_t len, vicp_frame_t *frame);
uint8_t vicp_build_frame(uint8_t cmd,
                         uint8_t *payload,
                         uint8_t len,
                         uint8_t *frame);

void vicp_send_frame(vicp_send_fn send, uint8_t *frame, uint8_t len);
void vicp_handle_request(vicp_send_fn send, vicp_handle_fn handle, vicp_frame_t *req);

#endif

