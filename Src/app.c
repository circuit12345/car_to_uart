/* Common application logic shared by STM32F1 and STM32F4 targets. */
#include "app.h"

#include <string.h>

#include "boot_req.h"
#include "can.h"
#include "gpio.h"
#include "log.h"
#include "obd.h"
#include "system_status.h"
#include "transport.h"
#include "uds.h"
#include "vicp.h"
#include "vicp_task.h"

QueueHandle_t vicp_rx_queue;
QueueHandle_t transport_tx_queue;
QueueHandle_t can_rx_queue;

static void can_filter_configure(void)
{
    CAN_FilterTypeDef filter = {0};

    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    filter.FilterActivation = ENABLE;

    platform_can_config_filter(&filter);
}

void c2c_handle(vicp_frame_t *req)
{
    switch (req->cmd)
    {
        case CMD_START_CAN_STREAM:
            sys_mode.bit.stream = 1;
            if (can_rx_queue != NULL)
                xQueueReset(can_rx_queue);
            LOGI("FEED STARTED");
            break;

        case CMD_STOP_CAN_STREAM:
            sys_mode.bit.stream = 0;
            LOGI("FEED STOPED");
            break;

        case CMD_CAN_BAUD_CONFIG:
            CAN_Config_Baud(req->payload[0]);
            break;

        case CMD_CAN_FILTER_CONFIG:
            CAN_Config_Filters(req->payload, req->len);
            break;

        case CMD_START_OBD_POLLING:
        {
            uint8_t *payload = req->payload;
            uint8_t group_id = *payload++;

            if (group_id >= MAX_GROUPS)
                return;

            obd_group_t *group = &obd_groups[group_id];
            group->can_id = payload[3] | (payload[2] << 8) |
                            (payload[1] << 16) | (payload[0] << 24);
            payload += 4;
            group->cycle_ms = payload[1] | (payload[0] << 8);
            payload += 2;
            group->mode = *payload++;
            group->pid_count = *payload++;
            if (group->pid_count > MAX_PID_PER_GRP)
                group->pid_count = MAX_PID_PER_GRP;
            memset(group->pids, 0, sizeof(group->pids));
            memcpy(group->pids, payload, group->pid_count);
            group->pid_index = 0;
            group->last_tick = xTaskGetTickCount();
            group->enabled = 1;
            taskENTER_CRITICAL();
            sys_mode.value |= (1 << (8 + group_id));
            taskEXIT_CRITICAL();
            LOGI("OBD REQ STARTED");
            break;
        }

        case CMD_STOP_OBD_POLLING:
        {
            uint8_t group_id = req->payload[0];
            if (group_id < MAX_GROUPS)
            {
                obd_groups[group_id].enabled = 0;
                obd_groups[group_id].pid_index = 0;
                sys_mode.value &= ~(1 << (8 + group_id));
            }
            LOGI("OBD REQ STOPED");
            break;
        }

        case CMD_STOP_ALL_GROUPS:
            for (int group_id = 0; group_id < MAX_GROUPS; group_id++)
            {
                obd_groups[group_id].enabled = 0;
                obd_groups[group_id].pid_index = 0;
            }
            sys_mode.value &= ~(0x3F << 8);
            LOGI("OBD STOP ALL GROUPS");
            break;

        case CMD_LOWPOWER_TMR:
        {
            uint16_t period_ms = req->payload[1] | (req->payload[0] << 8);
            sys_mode.bit.lowpower = req->payload[2] ? 1 : 0;
            Lowpower_SetInterval(period_ms);
            break;
        }

        case CMD_SYS_STATUS_PERIOD:
        {
            uint16_t period_ms = req->payload[1] | (req->payload[0] << 8);
            SystemStatus_SetInterval(period_ms);
            break;
        }

        case CMD_UDS_REQUEST:
        {
            uint32_t can_id = (req->payload[0] << 24) |
                              (req->payload[1] << 16) |
                              (req->payload[2] << 8) | req->payload[3];
            uds_request(can_id, &req->payload[4], req->len - 4);
            LOGI("ISOTP / UDS REQ RECEIVED");
            break;
        }

        case CMD_SWITCH_TO_BOOT:
            LOGI("SWITCH TO BOOT");
            App_RequestOTA();
            break;

        case CMD_HWS:
        {
            uint16_t period_ms = req->payload[1] | (req->payload[0] << 8);
            if (req->payload[2])
            {
                sys_mode.bit.hws = 1;
                gpio_task(period_ms);
                LOGI("HARDWIRE SIGNAL STARTED");
            }
            else
            {
                sys_mode.bit.hws = 0;
                gpio_task_stop();
                LOGI("HARDWIRE SIGNAL STOPED");
            }
            break;
        }

        case CMD_DEVICE_CONFIG:
        {
            uint8_t enabled = req->payload[1] == 0x01;
            if (req->payload[0] == 0x01)
            {
                sys_mode.bit.can = enabled;
                LOGI("CAN %s", enabled ? "ENABLED" : "DISABLED");
            }
            else if (req->payload[0] == 0x02)
            {
                sys_mode.bit.kline_bus = 0;
                sys_mode.bit.kline = enabled;
                LOGI("KLINE %s", enabled ? "ENABLED" : "DISABLED");
            }
            break;
        }

        default:
            break;
    }
}

void app_init(void)
{
    transport_init();
    CAN_Enable();

    vicp_rx_queue = xQueueCreate(512, sizeof(uint8_t));
    transport_tx_queue = xQueueCreate(20, sizeof(transport_tx_t));
    can_rx_queue = xQueueCreate(128, sizeof(can_pkt_t));

    can_filter_configure();
    CAN_Start_Notifications(NULL);
    configASSERT(can_rx_queue);
    configASSERT(vicp_rx_queue);
    configASSERT(transport_tx_queue);

    xTaskCreate(VICP_Task, "VICP", 512, NULL, tskIDLE_PRIORITY + 4, NULL);
    xTaskCreate(DATA_Stream_Task, "DATA_STREAM", 768, NULL, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(OBD_Poll_Task, "OBD_POLL", 512, NULL, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(Transport_TX_Task, "TransportTX", 512, NULL, tskIDLE_PRIORITY + 3, NULL);

    log_init();
    log_task_start();
    SystemStatus_Init();
    LOGI("STARTED");
}