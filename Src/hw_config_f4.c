/*
 * hw_config_f4.c
 *
 *  Created on: Jul 7, 2026
 *      Author: Sriram
 */
//#ifdef FAMILY_F4
#include "hw_config.h"
#include "main.h"
#include "boot_req.h"
#include "can.h"
#include "log.h"
#include "gpio.h"
extern CAN_HandleTypeDef hcan1;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart3;

/* Private static variable to track active UART */
static UART_HandleTypeDef *active_uart = NULL;
static UART_HandleTypeDef *log_uart = NULL;
void platform_request_bootloader(void) {
	__disable_irq();

	ota_request_flag = OTA_REQUEST_MAGIC;

	__DSB();
	__ISB();
	SCB->AIRCR = (0x5FA << 16) | (1 << 2);
}

HAL_StatusTypeDef platform_can_get_rx_message(uint8_t fifo,
		CAN_RxHeaderTypeDef *rx_header, uint8_t *rx_data) {
	return HAL_CAN_GetRxMessage(&hcan1, fifo, rx_header, rx_data);
}

void platform_init(void) {
	HAL_Init();
}

void platform_can_start(void) {
	HAL_CAN_Start(&hcan1);
}

void platform_can_stop(void) {
	HAL_CAN_Stop(&hcan1);
}

void platform_can_enable(void) {
	HAL_GPIO_WritePin(GPIOD, CAN_EN_GPIO_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(GPIOD, CAN1_STB_N_Pin, GPIO_PIN_SET);
}
void platform_can_disable(void) {
	HAL_GPIO_WritePin(GPIOD, CAN1_STB_N_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(GPIOD, CAN_EN_GPIO_Pin, GPIO_PIN_RESET);
}
HAL_StatusTypeDef platform_can_start_notifications(void) {
	HAL_StatusTypeDef status = HAL_CAN_ActivateNotification(&hcan1,
	CAN_IT_RX_FIFO0_MSG_PENDING |
	// CAN_IT_RX_FIFO0_OVERRUN |
			CAN_IT_ERROR |
			CAN_IT_ERROR_WARNING |
			CAN_IT_ERROR_PASSIVE |
			CAN_IT_BUSOFF |
			CAN_IT_LAST_ERROR_CODE);
	return status;
}

void platform_CAN_RecoverBusError(void) {
	CAN_RecoverBusError(&hcan1);
}

void platform_can_config_baud(uint8_t baud_code) {
	HAL_CAN_Stop(&hcan1);

	/* Reset CAN */
	HAL_CAN_DeInit(&hcan1);

	/* NOTE: These values depend on APB1 clock (usually 36 MHz) */
	switch (baud_code) {
	case 0: /* 125 kbps */
		hcan1.Init.Prescaler = 18;
		break;

	case 1: /* 250 kbps */
		hcan1.Init.Prescaler = 9;
		break;

	case 2: /* 500 kbps */
		hcan1.Init.Prescaler = 4;
		break;

	case 3: /* 1 Mbps */
		hcan1.Init.Prescaler = 2;
		break;

	default:
		baud_code = 2;               // fallback = 500k
		hcan1.Init.Prescaler = 4;
		LOGW("Invalid CAN baud code");
		return;
	}

	if (HAL_CAN_Init(&hcan1) != HAL_OK) {
		LOGE("CAN baud init failed");
		return;
	}

	HAL_CAN_Start(&hcan1);
	current_can_baud = baud_code;
	LOGI("CAN baud updated");
}

HAL_StatusTypeDef platform_can_config_filter(CAN_FilterTypeDef *filter)
{
    return HAL_CAN_ConfigFilter(&hcan1, filter);
}

uint8_t Read_UserGpioStates(void)
{
    payload.byte0.bit0 = HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_13);
    payload.byte0.bit1 = HAL_GPIO_ReadPin(GPIOC, RIGHT_IND_Pin);
    payload.byte0.bit2 = HAL_GPIO_ReadPin(GPIOC, LEFT_IND_Pin);
    payload.byte0.bit3 = HAL_GPIO_ReadPin(GPIOC, HEAD_LIGHT_Pin);
    payload.byte0.bit4 = HAL_GPIO_ReadPin(GPIOC, BRAKE_LIGHT_Pin);
    payload.byte0.bit5 = HAL_GPIO_ReadPin(GPIOC, SIDE_STAND_Pin);
    payload.byte0.bit6 = 0;
    payload.byte0.bit7 = 0;

    return payload.byte0.FullByte;
}

HAL_StatusTypeDef platform_can_add_tx_message(CAN_TxHeaderTypeDef *tx_header,
                                               const uint8_t *data,
                                               uint32_t *mailbox)
{
    return HAL_CAN_AddTxMessage(&hcan1, tx_header, (uint8_t *)data, mailbox);
}

HAL_StatusTypeDef platform_uart_transmit(const uint8_t *data, uint16_t len, uint32_t timeout)
{
    return HAL_UART_Transmit(log_uart, (uint8_t *)data, len, timeout);
}

uint8_t platform_read_ignition_state(void)
{
    return (HAL_GPIO_ReadPin(GPIOC, LEFT_IND_Pin) == GPIO_PIN_SET) ? 1U : 0U;
}

/* ============================================================
 *  PLATFORM UART/TRANSPORT IMPLEMENTATION
 * ============================================================ */



/* Helper function to check if a UART handle is the active one */
UART_HandleTypeDef* platform_get_active_uart(void)
{
    return active_uart;
}

void platform_uart_init(void)
{
    /* Initialize to UART1, can be changed as needed */
    active_uart = &huart1;
    log_uart = &huart3;
}

HAL_StatusTypeDef platform_uart_receive_it(uint8_t *data, uint16_t size)
{
    if (active_uart == NULL)
        return HAL_ERROR;

    return HAL_UART_Receive_IT(active_uart, data, size);
}

HAL_StatusTypeDef platform_uart_transmit_it(const uint8_t *data, uint16_t len)
{
    if (active_uart == NULL)
        return HAL_ERROR;

    return HAL_UART_Transmit_IT(active_uart, (uint8_t *)data, len);
}

HAL_StatusTypeDef platform_uart_abort_receive(void)
{
    if (active_uart == NULL)
        return HAL_ERROR;

    return HAL_UART_AbortReceive(active_uart);
}

void platform_uart_clear_errors(void)
{
    if (active_uart == NULL)
        return;

    /* Clear UART error flags */
    __HAL_UART_CLEAR_OREFLAG(active_uart);
    __HAL_UART_CLEAR_NEFLAG(active_uart);
    __HAL_UART_CLEAR_FEFLAG(active_uart);
    __HAL_UART_CLEAR_PEFLAG(active_uart);
}
//#endif
