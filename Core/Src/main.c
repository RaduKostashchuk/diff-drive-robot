/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "adc.h"
#include "dma.h"
#include "usart.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include <stdbool.h>
#include "app.h"
#include "main.h"
#include "format.h"
#include "stm_battery_drv.h"
#include "stm_motor_drv.h"
#include "stm_enc_drv.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint8_t dma_buf[RX_BUF_SIZE];
static char read_buf[RX_BUF_SIZE];
static char telemetry_buf[TELEMETRY_BUF_SIZE];
static char app_reply_buf[APP_REPLY_BUF_SIZE];
static volatile uint16_t received_len = 0;
static volatile bool rx_data_ready = false;
static volatile bool uart_hdmarx_locked = false;
static volatile bool need_rearm = false;
static uint16_t rearm_retries = 0;
static const uint16_t max_rearm_retries = 100;
static const char * const uart_rearm_stuck = "UART DMA rearm stuck\n";
static uint32_t uart_silence_start = 0;
static uint32_t telemetry_tx_start = 0;
static uint32_t battery_check_start = 0;
static bool calc_odometry = false;

static const battery_t battery =
{
    .get_vbat_raw = stm_bat_drv_get_vbat_raw,
    .get_vdda = stm_bat_drv_get_vdda,
};

static const motor_func_t motor_functions =
{
	  .set_dir_forward = stm_motor_drv_set_dir_forward,
	  .set_dir_backward = stm_motor_drv_set_dir_backward,
	  .stop = stm_motor_drv_stop,
	  .set_pwm = stm_motor_drv_set_pwm,
};

static const motor_drv_ctx_t motor_drv_ctx_1 =
{
		  .dir1_port = M1_D1_GPIO_Port,
		  .dir2_port = M1_D2_GPIO_Port,
		  .dir1_pin = M1_D1_Pin,
		  .dir2_pin = M1_D2_Pin,
		  .tim = &htim1,
		  .tim_channel = TIM_CHANNEL_1
};

static const motor_t motor1 =
{
		.functions = &motor_functions,
		.context = &motor_drv_ctx_1,
		.desc = "Left motor"
};

static const motor_drv_ctx_t motor_drv_ctx_2 =
{
		  .dir1_port = M2_D1_GPIO_Port,
		  .dir2_port = M2_D2_GPIO_Port,
		  .dir1_pin = M2_D1_Pin,
		  .dir2_pin = M2_D2_Pin,
		  .tim = &htim1,
		  .tim_channel = TIM_CHANNEL_2
};

static const motor_t motor2 =
{
		.functions = &motor_functions,
		.context = &motor_drv_ctx_2,
		.desc = "Right motor"
};

static const enc_func_t enc_functions =
{
		.get_position = stm_enc_drv_get_position,
		.init = stm_enc_drv_init
};

static const enc_drv_ctx_t enc_drv_ctx_1 = { .tim = TIM2 };

static const enc_t encoder1 =
{
		.functions = &enc_functions,
		.context = &enc_drv_ctx_1
};

static const enc_drv_ctx_t enc_drv_ctx_2 = { .tim = TIM5 };

static const enc_t encoder2 =
{
		.functions = &enc_functions,
		.context = &enc_drv_ctx_2
};
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
static void unlock_uart_hdma();
static void init_debugmcu();
static void rearm_uart_dma_rx();
void debug_print_str(const char *msg);
void debug_print(char *buf, size_t len);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance != LPUART1)
		return;

	if ((huart->ErrorCode & HAL_UART_ERROR_ORE) != 0 && huart->hdmarx->Lock == HAL_LOCKED)
		uart_hdmarx_locked = true;
	else
		need_rearm = true;
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
	if (huart->Instance != LPUART1)
		return;

	if (HAL_UARTEx_GetRxEventType(huart) == HAL_UART_RXEVENT_HT)
		return;

	memcpy(read_buf, dma_buf, Size);
	received_len = Size;
	rx_data_ready = true;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM6)
	{
		app_do_control_action();
		calc_odometry = true;
	}

	if (htim->Instance == TIM3)
	{
		if (__HAL_TIM_GET_FLAG(htim, TIM_FLAG_TRIGGER) == SET)
			__HAL_TIM_CLEAR_FLAG(htim, TIM_FLAG_TRIGGER);
		else
			app_try_reset_t_method(MOTOR_LEFT, HAL_GetTick());
	}

	if (htim->Instance == TIM4)
	{
		if (__HAL_TIM_GET_FLAG(htim, TIM_FLAG_TRIGGER) == SET)
			__HAL_TIM_CLEAR_FLAG(htim, TIM_FLAG_TRIGGER);
		else
			app_try_reset_t_method(MOTOR_RIGHT, HAL_GetTick());
	}
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if (htim->Instance == TIM3)
	{
		app_run_t_method(MOTOR_LEFT, htim->Instance->CCR1, HAL_GetTick());
	}

	if (htim->Instance == TIM4)
	{
		app_run_t_method(MOTOR_RIGHT, htim->Instance->CCR1, HAL_GetTick());
	}
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_LPUART1_UART_Init();
  MX_TIM2_Init();
  MX_TIM6_Init();
  MX_TIM1_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  MX_TIM4_Init();
  MX_TIM5_Init();
  /* USER CODE BEGIN 2 */
  init_debugmcu();

  HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, dma_buf, RX_BUF_SIZE);

  HAL_TIM_Base_Start_IT(&htim6); // PID timer

  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL); // encoder 1
  HAL_TIM_Encoder_Start(&htim5, TIM_CHANNEL_ALL); // encoder 2

  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1); // motor 1
  HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2); // motor 2

  HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1); // input capture encoder 1
  HAL_TIM_IC_Start_IT(&htim4, TIM_CHANNEL_1); // input capture encoder 2

  HAL_TIM_Base_Start_IT(&htim3); // period elapsed encoder 1
  HAL_TIM_Base_Start_IT(&htim4); // period elapsed encoder 2

  HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED);

  stm_bat_drv_init(&hadc1, ADC_CHANNEL_VREFINT, ADC_CHANNEL_7);

  app_init(&motor1, &motor2, &encoder1, &encoder2);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	uint32_t now = HAL_GetTick();

	if (rx_data_ready && hlpuart1.gState == HAL_UART_STATE_READY)
	{
		rx_data_ready = false;
		uint16_t reply_len = app_process_command(read_buf, received_len, app_reply_buf);
		if (reply_len > 0)
			HAL_UART_Transmit_DMA(&hlpuart1, (uint8_t *)app_reply_buf, reply_len);

		need_rearm = true;
		uart_silence_start = now;
	}

	if (!rx_data_ready && now - uart_silence_start >= UART_MAX_SILENCE_DURATION_MS)
	{
		app_do_silence_action();
		uart_silence_start = now;
	}

	if ((now - telemetry_tx_start >= TELEMETRY_INTERVAL_MS) && hlpuart1.gState == HAL_UART_STATE_READY)
	{
		uint16_t telemetry_len = app_get_telemetry(telemetry_buf, now);
		if (telemetry_len > 0)
			HAL_UART_Transmit_DMA(&hlpuart1, (uint8_t *)telemetry_buf, (uint16_t)telemetry_len);

		telemetry_tx_start = now;
	}

	if (now - battery_check_start >= BATTERY_CHECK_INTERVAL_MS)
	{
		app_calc_v_bat(&battery);
		battery_check_start = now;
	}

	if (calc_odometry)
	{
		calc_odometry = false;
		app_calc_odometry();
	}

	if (need_rearm)
		rearm_uart_dma_rx();

	if (uart_hdmarx_locked)
		unlock_uart_hdma();

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
static void unlock_uart_hdma()
{
	uart_hdmarx_locked = false;
	app_reader_reset();
	if (HAL_UART_AbortReceive(&hlpuart1) != HAL_OK)
	{
	    __HAL_UNLOCK(&hlpuart1);
	    if (hlpuart1.hdmarx)
	    {
	        __HAL_UNLOCK(hlpuart1.hdmarx);
	        hlpuart1.hdmarx->State = HAL_DMA_STATE_READY;
	    }
	    hlpuart1.RxState = HAL_UART_STATE_READY;
	}
	need_rearm = true;
}

static void rearm_uart_dma_rx()
{
	need_rearm = false;
    if (hlpuart1.RxState == HAL_UART_STATE_BUSY_RX)
    {
    	return;
    }

	if (HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, dma_buf, RX_BUF_SIZE) != HAL_OK)
	{
		if (++rearm_retries >= max_rearm_retries)
		{
			debug_print_str(uart_rearm_stuck);
			rearm_retries = 0;
		}
		need_rearm = true;
	}
	else
	{
		rearm_retries = 0;
	}
}

static void init_debugmcu()
{
	// 1. Включаем тактирование DBGMCU
	SET_BIT(RCC->APB1ENR1, (1UL << 22));

	// 2. Включаем трассировку
	DBGMCU->CR |= 0x00300000;

	// 3. Настраиваем PB3 как SWO (AF0)
	__HAL_RCC_GPIOB_CLK_ENABLE();
	GPIO_InitTypeDef gpio = {0};
	gpio.Pin = GPIO_PIN_3;
	gpio.Mode = GPIO_MODE_AF_PP;
	gpio.Pull = GPIO_NOPULL;
	gpio.Speed = GPIO_SPEED_FREQ_HIGH;
	gpio.Alternate = GPIO_AF0_TRACE;
	HAL_GPIO_Init(GPIOB, &gpio);
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
