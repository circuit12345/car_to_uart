/*
 * system_status.c
 *
 *  Created on: Dec 24, 2025
 *      Author: Sriram
 */


#include "system_status.h"
#include "vicp.h"
#include <string.h>
#include "can.h"
//#include "k_line.h"
#include "vicp_task.h"
#include "log.h"
extern QueueHandle_t transport_tx_queue;
//extern ADC_HandleTypeDef hadc1;
extern CAN_HandleTypeDef hcan1;
/* ================= EXTERNAL ================= */

extern void transport_send(uint8_t *frame, uint8_t len);

system_mode_t sys_mode;

/* ================= DEFINES ================= */

#define CMD_SYSTEM_STATUS   0xA5   // STM → Android

/* ================= INTERNAL ================= */

static TimerHandle_t system_status_timer;
static TimerHandle_t ign_low_power_timer;
static uint8_t system_status_enabled = 1;
volatile uint8_t ign_state = 0;
static volatile uint8_t low_power_active = 0;
/* ================= ADC BATTERY READ ================= */

static uint8_t SystemStatus_ReadIgnitionState(void)
{
    return platform_read_ignition_state();
}


static void SystemPower_RefreshIgnitionTimer(void)
{
    if (ign_low_power_timer == NULL)
        return;
    if (sys_mode.bit.lowpower == 0U)
    {
        xTimerStop(ign_low_power_timer, 0);
        return;
    }
    if (ign_state == 1U)
    {
        xTimerReset(ign_low_power_timer, 0);
    }
    else
    {
        xTimerStop(ign_low_power_timer, 0);
    }
}

static float Get_Battery_Voltage(void)
{
    uint32_t adc_val = 0;

//    HAL_ADC_Start(&hadc1);
//    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
//    {
//        adc_val = HAL_ADC_GetValue(&hadc1);
//    }
//    HAL_ADC_Stop(&hadc1);

    /*
     * Calibration:
     * ADC ref = 3.3V
     * 12-bit ADC = 4095
     * Voltage divider + calibration factor
     */
    float voltage = ((adc_val * 3.3f) / 4095.0f) * 5.5f * 1.1015f;

    /* round to 2 decimal places */
    voltage = ((int)(voltage * 100 + 0.5f)) / 100.0f;

    return voltage;
}

/* ================= TIMER CALLBACK ================= */

static void SystemStatus_SendNow(void)
{
    if (!system_status_enabled)
        return;

    uint16_t millivolt;
    uint8_t payload[10];
    uint8_t frame[32];

    {
        uint8_t sampled_ign_state = SystemStatus_ReadIgnitionState();

        if (sampled_ign_state != ign_state)
        {
            ign_state = sampled_ign_state;
            SystemPower_RefreshIgnitionTimer();
        }
        else
        {
            ign_state = sampled_ign_state;
        }
    }

    millivolt = (uint16_t)(Get_Battery_Voltage() * 1000.0f);

//    payload[0] = millivolt & 0xFF;
//    payload[1] = millivolt >> 8;

    payload[0] = 0x80;
       payload[1] =0x2F ;

    payload[2] = sys_mode.value & 0xFF;
    payload[3] = sys_mode.value >> 8;



    payload[4] = SW_VERSION_MAJOR;
    payload[5] = SW_VERSION_MINOR;
    payload[6] = SW_VERSION_PATCH;

    payload[7] = current_can_baud;
    payload[8] = !ign_state;

    payload[9] = low_power_active;

    uint8_t tx_len = vicp_build_frame(
        CMD_SYSTEM_STATUS,
        payload,
        10,
        frame
    );
    transport_tx_t tx_pkt;

    tx_pkt.len = tx_len;
    memcpy(tx_pkt.data, frame, tx_len);
//    uint8_t sampled_ign_state = HAL_GPIO_ReadPin(GPIOC, LEFT_IND_Pin);
	if(sys_mode.bit.stream){
		xQueueSend(transport_tx_queue, &tx_pkt, 0);
      }
	else{
    transport_send(frame, tx_len);
    LOGI("HB SENT");
}
}

static void SystemStatus_TimerCb(TimerHandle_t xTimer)
{
    SystemStatus_SendNow();
}

static void SystemPower_EnterLowPower(TimerHandle_t xTimer)
{
    (void)xTimer;

    ign_state = SystemStatus_ReadIgnitionState();

    if (sys_mode.bit.lowpower == 0U)
          return;

    if (ign_state != 1U || low_power_active)
        return;

    low_power_active = 1U;
    LOGI("Entering low power after IGN timeout");
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);

    SystemStatus_SendNow();
    CAN_Disable();
//    KLINE_Disable();

    HAL_SuspendTick();

    do
    {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_8);
        HAL_NVIC_ClearPendingIRQ(EXTI9_5_IRQn);
        HAL_PWR_EnterSLEEPMode(PWR_MAINREGULATOR_ON, PWR_SLEEPENTRY_WFI);
    } while (SystemStatus_ReadIgnitionState() == 1U);

    HAL_ResumeTick();
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);

    CAN_Enable();
    CAN_Start_Notifications(&hcan1);
//    if (sys_mode.bit.kline)
//    {
//        KLINE_Enable();
//    }

    ign_state = SystemStatus_ReadIgnitionState();
    low_power_active = 0U;
    SystemPower_RefreshIgnitionTimer();
    SystemStatus_SendNow();
    LOGI("Exited low power");
}

/* ================= PUBLIC API ================= */

void SystemStatus_Init(void)
{
    system_status_timer = xTimerCreate(
        "SYS_STAT",
        pdMS_TO_TICKS(SYS_STATUS_INTERVAL_MS),
        pdTRUE,        // auto reload
        NULL,
        SystemStatus_TimerCb
    );

    if (system_status_timer)
    {
        xTimerStart(system_status_timer, 0);
    }

    ign_low_power_timer = xTimerCreate(
        "IGN_LP",
        pdMS_TO_TICKS(IGN_LOW_POWER_TIMEOUT_MS),
        pdFALSE,
        NULL,
        SystemPower_EnterLowPower
    );

    ign_state = SystemStatus_ReadIgnitionState();
    if (ign_low_power_timer && ign_state == 1U)
    {
        xTimerStart(ign_low_power_timer, 0);
    }
}

void SystemStatus_Enable(uint8_t enable)
{
    system_status_enabled = enable ? 1 : 0;
}
void SystemStatus_SetInterval(uint16_t interval_ms)
{
    if (interval_ms < 50)    // safety minimum
        interval_ms = 50;

    if (system_status_timer)
    {
        xTimerChangePeriod(
            system_status_timer,
            pdMS_TO_TICKS(interval_ms),
            pdMS_TO_TICKS(10)
        );
    }
    LOGI("HB INT SET %i",interval_ms);
}
void Lowpower_SetInterval(uint16_t interval_ms)
{
	uint32_t lowpower_interval = interval_ms*1000;
    if (lowpower_interval < 50)    // safety minimum
    	lowpower_interval = 50;

    if (ign_low_power_timer)
    {
        xTimerChangePeriod(
        	ign_low_power_timer,
            pdMS_TO_TICKS(lowpower_interval),
            pdMS_TO_TICKS(10)
        );
    }
    LOGI("HB INT SET %i",lowpower_interval);
}
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_8)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;

        ign_state = SystemStatus_ReadIgnitionState();

        if (ign_low_power_timer != NULL)
        {
            if (ign_state == 1U)
            {
                xTimerResetFromISR(ign_low_power_timer, &xHigherPriorityTaskWoken);
            }
            else
            {
                xTimerStopFromISR(ign_low_power_timer, &xHigherPriorityTaskWoken);
            }
        }

        xTimerPendFunctionCallFromISR(
            (PendedFunction_t)SystemStatus_SendNow,
            NULL,
            0,
            &xHigherPriorityTaskWoken
        );

        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}


