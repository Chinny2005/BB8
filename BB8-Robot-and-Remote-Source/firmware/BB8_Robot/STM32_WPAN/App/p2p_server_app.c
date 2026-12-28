/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    App/p2p_server_app.c
  * @author  MCD Application Team
  * @brief   Peer to peer Server Application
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

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "app_common.h"
#include "dbg_trace.h"
#include "ble.h"
#include "p2p_server_app.h"
#include "stm32_seq.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private defines ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macros -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
volatile uint16_t joystick_x = 0;
volatile uint16_t joystick_y = 0;
volatile uint32_t ble_write_count = 0;
volatile int16_t motor_a_cmd = 0;
volatile int16_t motor_b_cmd = 0;
volatile uint32_t last_joystick_tick = 0;
volatile uint32_t ble_rx_count = 0;
volatile uint32_t ble_rx_length = 0;
volatile uint32_t ble_rx_invalid_count = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Functions Definition ------------------------------------------------------*/
void P2PS_STM_App_Notification(P2PS_STM_App_Notification_evt_t *pNotification)
{
/* USER CODE BEGIN P2PS_STM_App_Notification_1 */

/* USER CODE END P2PS_STM_App_Notification_1 */
  switch(pNotification->P2P_Evt_Opcode)
  {
/* USER CODE BEGIN P2PS_STM_App_Notification_P2P_Evt_Opcode */

/* USER CODE END P2PS_STM_App_Notification_P2P_Evt_Opcode */

    case P2PS_STM__NOTIFY_ENABLED_EVT:
/* USER CODE BEGIN P2PS_STM__NOTIFY_ENABLED_EVT */

/* USER CODE END P2PS_STM__NOTIFY_ENABLED_EVT */
      break;

    case P2PS_STM_NOTIFY_DISABLED_EVT:
/* USER CODE BEGIN P2PS_STM_NOTIFY_DISABLED_EVT */

/* USER CODE END P2PS_STM_NOTIFY_DISABLED_EVT */
      break;

    case P2PS_STM_WRITE_EVT:
/* USER CODE BEGIN P2PS_STM_WRITE_EVT */
        ble_rx_count++;
        ble_rx_length = pNotification->DataTransfered.Length;

        if (ble_rx_length != 4)
        {
            ble_rx_invalid_count++;
        }

    	if (pNotification->DataTransfered.Length == 4)
    	{
    	    uint8_t *data = pNotification->DataTransfered.pPayload;

    	    joystick_x = (uint16_t)data[0] |
    	                 ((uint16_t)data[1] << 8);

    	    joystick_y = (uint16_t)data[2] |
    	                 ((uint16_t)data[3] << 8);

    	    ble_write_count++;
    	    last_joystick_tick = HAL_GetTick(); //timer for bluetooth disconnection

    	    /* Convert joystick readings to signed values */
    	    int32_t x = (int32_t)joystick_x - 2048; //joystick code
    	    int32_t y = (int32_t)joystick_y - 2048;

    	    /* Scale to approximately -1000 to +1000 */
    	    x = (x * 1000) / 2048;
    	    y = (y * 1000) / 2048;

    	    /* Limit input values */
    	    if (x > 1000) x = 1000;
    	    if (x < -1000) x = -1000;
    	    if (y > 1000) y = 1000;
    	    if (y < -1000) y = -1000;

    	    /* 7% dead zone on each axis */
    	    if (x > -70 && x < 70) x = 0;
    	    if (y > -70 && y < 70) y = 0;

    	    /* Reduce accidental steering near the forward axis */
    	    if (y > 0 || y < 0)
    	    {
    	        int32_t abs_y = (y < 0) ? -y : y;
    	        int32_t abs_x = (x < 0) ? -x : x;

    	        if (abs_x < abs_y / 5)
    	        {
    	            x = 0;
    	        }
    	    }

    	    /* Reduce accidental forward motion near the turning axis */
    	    if (x > 0 || x < 0)
    	    {
    	        int32_t abs_x = (x < 0) ? -x : x;
    	        int32_t abs_y = (y < 0) ? -y : y;

    	        if (abs_y < abs_x / 5)
    	        {
    	            y = 0;
    	        }
    	    }

    	    /* Arcade mixing */
    	    int32_t motor_a = y + x;
    	    int32_t motor_b = y - x;

    	    /* Normalize if either motor exceeds 1000 */
    	    int32_t abs_a = (motor_a < 0) ? -motor_a : motor_a;
    	    int32_t abs_b = (motor_b < 0) ? -motor_b : motor_b;

    	    int32_t maximum = (abs_a > abs_b) ? abs_a : abs_b;

    	    if (maximum > 1000)
    	    {
    	        motor_a = (motor_a * 1000) / maximum;
    	        motor_b = (motor_b * 1000) / maximum;
    	    }

    	    /* Store motor commands */
    	    motor_a_cmd = (int16_t)motor_a;
    	    motor_b_cmd = (int16_t)motor_b;
    	}
/* USER CODE END P2PS_STM_WRITE_EVT */
      break;

    default:
/* USER CODE BEGIN P2PS_STM_App_Notification_default */

/* USER CODE END P2PS_STM_App_Notification_default */
      break;
  }
/* USER CODE BEGIN P2PS_STM_App_Notification_2 */

/* USER CODE END P2PS_STM_App_Notification_2 */
  return;
}

void P2PS_APP_Notification(P2PS_APP_ConnHandle_Not_evt_t *pNotification)
{
/* USER CODE BEGIN P2PS_APP_Notification_1 */

/* USER CODE END P2PS_APP_Notification_1 */
  switch(pNotification->P2P_Evt_Opcode)
  {
/* USER CODE BEGIN P2PS_APP_Notification_P2P_Evt_Opcode */

/* USER CODE END P2PS_APP_Notification_P2P_Evt_Opcode */
  case PEER_CONN_HANDLE_EVT :
/* USER CODE BEGIN PEER_CONN_HANDLE_EVT */

/* USER CODE END PEER_CONN_HANDLE_EVT */
    break;

    case PEER_DISCON_HANDLE_EVT :
/* USER CODE BEGIN PEER_DISCON_HANDLE_EVT */

/* USER CODE END PEER_DISCON_HANDLE_EVT */
    break;

    default:
/* USER CODE BEGIN P2PS_APP_Notification_default */

/* USER CODE END P2PS_APP_Notification_default */
      break;
  }
/* USER CODE BEGIN P2PS_APP_Notification_2 */

/* USER CODE END P2PS_APP_Notification_2 */
  return;
}

void P2PS_APP_Init(void)
{
/* USER CODE BEGIN P2PS_APP_Init */

/* USER CODE END P2PS_APP_Init */
  return;
}

/* USER CODE BEGIN FD */

/* USER CODE END FD */

/*************************************************************
 *
 * LOCAL FUNCTIONS
 *
 *************************************************************/
/* USER CODE BEGIN FD_LOCAL_FUNCTIONS*/

/* USER CODE END FD_LOCAL_FUNCTIONS*/
