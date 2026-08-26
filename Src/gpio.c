#include <gpio.h>
extern QueueHandle_t transport_tx_queue;
TaskHandle_t gpioTaskHandle = NULL;
CANDataPayload payload = {0};
static GpioTaskParams_t gpioTaskParams;
//uint8_t Read_UserGpioStates(void)
//{
//
//    uint8_t gpio_state = 0;
//
//        gpio_state |= 0x04;
//
//    return gpio_state;
//}

void Enqueue_UserDefined_CanFrames(void)
{
    const uint32_t can_ids[2] = { 0x10000001U, 0x10000003U };
    uint32_t gpio_state = Read_UserGpioStates();

    if (can_rx_queue == NULL)
        return;

    for (uint8_t i = 0; i < 1; i++)
    {
        can_pkt_t pkt;

        memset(&pkt, 0, sizeof(pkt));

        pkt.hdr.IDE = CAN_ID_EXT;
        pkt.hdr.ExtId = can_ids[i];;
        pkt.hdr.StdId = 0;
        pkt.hdr.RTR = CAN_RTR_DATA;
        pkt.hdr.DLC = 8;
        pkt.hdr.Timestamp = 0;
        pkt.hdr.FilterMatchIndex = 0;

        pkt.data[0] = 0;
        pkt.data[1] = gpio_state;
        pkt.data[2] = 0;
        pkt.data[3] = 0;
        pkt.data[4] = 0;
        pkt.data[5] = 0;
        pkt.data[6] = 0;
        pkt.data[7] = 0;

        xQueueSend(can_rx_queue, &pkt, 0);
    }
}

void UserGpioCan_Task(void *argument)
{
    GpioTaskParams_t *params = (GpioTaskParams_t *)argument;

    TickType_t xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        Enqueue_UserDefined_CanFrames();

        vTaskDelayUntil(
            &xLastWakeTime,
            pdMS_TO_TICKS(params->period_ms));
    }
}

void gpio_task(uint32_t delay_ms)
{
    if (gpioTaskHandle != NULL)
    {
        return; // Task already running
    }

    gpioTaskParams.period_ms = delay_ms;

    xTaskCreate(
        UserGpioCan_Task,
        "GPIO_CAN",
        512,
        &gpioTaskParams,
        tskIDLE_PRIORITY + 2,
        &gpioTaskHandle
    );
}

void gpio_task_stop(void)
{
    if (gpioTaskHandle != NULL)
    {
        vTaskDelete(gpioTaskHandle);
        gpioTaskHandle = NULL;
    }
}
