/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f4xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define RIGHT_IND_Pin GPIO_PIN_1
#define RIGHT_IND_GPIO_Port GPIOC
#define LEFT_IND_Pin GPIO_PIN_2
#define LEFT_IND_GPIO_Port GPIOC
#define HEAD_LIGHT_Pin GPIO_PIN_3
#define HEAD_LIGHT_GPIO_Port GPIOC
#define BUZZER_3V3_Pin GPIO_PIN_1
#define BUZZER_3V3_GPIO_Port GPIOA
#define IMU_3V3_Pin GPIO_PIN_2
#define IMU_3V3_GPIO_Port GPIOA
#define LOCK_UNLOCK_3V3_Pin GPIO_PIN_3
#define LOCK_UNLOCK_3V3_GPIO_Port GPIOA
#define BOOTSPACE_3V3_Pin GPIO_PIN_4
#define BOOTSPACE_3V3_GPIO_Port GPIOA
#define BRAKE_LIGHT_Pin GPIO_PIN_4
#define BRAKE_LIGHT_GPIO_Port GPIOC
#define SIDE_STAND_Pin GPIO_PIN_5
#define SIDE_STAND_GPIO_Port GPIOC
#define CAN0_WAKE_Pin GPIO_PIN_1
#define CAN0_WAKE_GPIO_Port GPIOB
#define CAN1_WAKE_Pin GPIO_PIN_2
#define CAN1_WAKE_GPIO_Port GPIOB
#define SPI1_CS_Pin GPIO_PIN_14
#define SPI1_CS_GPIO_Port GPIOB
#define CAN_EN_GPIO_Pin GPIO_PIN_10
#define CAN_EN_GPIO_GPIO_Port GPIOD
#define CAN1_EN_GPIO_Pin GPIO_PIN_11
#define CAN1_EN_GPIO_GPIO_Port GPIOD
#define CAN1_STB_N_Pin GPIO_PIN_12
#define CAN1_STB_N_GPIO_Port GPIOD
#define DEBUG_TX_Pin GPIO_PIN_9
#define DEBUG_TX_GPIO_Port GPIOA
#define DEBUG_RX_Pin GPIO_PIN_10
#define DEBUG_RX_GPIO_Port GPIOA
#define NEOWAY_TX_Pin GPIO_PIN_10
#define NEOWAY_TX_GPIO_Port GPIOC
#define NEOWAY_RX_Pin GPIO_PIN_11
#define NEOWAY_RX_GPIO_Port GPIOC
void   MX_CAN1_Init(void);
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
