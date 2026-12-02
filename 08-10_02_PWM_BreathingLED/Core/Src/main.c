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
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* USER CODE BEGIN Includes */
#include "stdio.h"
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
volatile uint8_t key_event = 0;      // EXTI 候选事件标志
volatile uint32_t app_tick = 0;      // 1ms 应用节拍

uint8_t led_mode = 0;                // 0常亮 1闪烁 2呼吸
uint32_t effect_timer = 0;           // 灯效计时器
int16_t  breath_ccr = 0;             // 当前 CCR1 值
int8_t   breath_dir = 1;             // 1增亮 -1变暗
uint8_t  blink_state = 0;            // 闪烁状态

// 按键消抖状态机
uint8_t key_state = 0;               // 0空闲 1按下确认中 2按住/释放确认中
uint32_t key_debounce_ms = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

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
  MX_TIM6_Init();
  MX_TIM10_Init();
  /* USER CODE BEGIN 2 */
  /* USER CODE BEGIN 2 */
  HAL_TIM_Base_Start_IT(&htim6);                       // 启动 TIM6 1ms 中断
  HAL_TIM_PWM_Start(&htim10, TIM_CHANNEL_1);           // 启动 TIM10 PWM 输出
  __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 800);  // 默认常亮（CCR1=800）
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

//    /* USER CODE BEGIN 3 */
	  /* USER CODE BEGIN 3 */
	  // ----- 1. 按键消抖与模式切换 -----
	  if (key_event) {
	      __disable_irq(); // 短临界区，防止中断丢失
	      key_event = 0;
	      __enable_irq();

	      if (key_state == 0) {
	          key_state = 1;
	          key_debounce_ms = app_tick;
	      }
	  }

	  // 确认按下 (20ms)
	  if (key_state == 1 && (app_tick - key_debounce_ms) >= 20) {
	      if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_RESET) {
	          // 确认切换模式
	          led_mode = (led_mode + 1) % 3;
	          key_state = 2; // 进入按住状态

	          // 重置灯效参数
	          effect_timer = app_tick;
	          breath_ccr = 0;
	          breath_dir = 1;
	          blink_state = 0;

	          if (led_mode == 0) __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 800); // 常亮
	          else if (led_mode == 1) __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 800); // 闪烁从亮开始
	          else __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, 0); // 呼吸从暗开始
	      } else {
	          key_state = 0; // 抖动，复位
	      }
	  }

	  // 释放确认 (20ms)
	  if (key_state == 2) {
	      if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_SET) {
	          key_state = 3;
	          key_debounce_ms = app_tick;
	      }
	  }
	  if (key_state == 3 && (app_tick - key_debounce_ms) >= 20) {
	      if (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_0) == GPIO_PIN_SET) {
	          key_state = 0; // 允许下一次按下
	      } else {
	          key_state = 2; // 抖动，回到按住
	      }
	  }

	  // ----- 2. 灯效执行 -----
	  if (led_mode == 0) {
	      // 常亮不处理
	  }
	  else if (led_mode == 1) {
	      // 闪烁：500ms 翻转
	      if ((app_tick - effect_timer) >= 500) {
	          effect_timer = app_tick;
	          blink_state = !blink_state;
	          __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, blink_state ? 0 : 800);
	      }
	  }
	  else if (led_mode == 2) {
	      // 呼吸：基础版每 5ms 更新一次，步长 4
	      if ((app_tick - effect_timer) >= 5) {
	          effect_timer = app_tick;

	          breath_ccr += breath_dir * 4;
	          if (breath_ccr >= 800) {
	              breath_ccr = 800;
	              breath_dir = -1;
	          } else if (breath_ccr <= 0) {
	              breath_ccr = 0;
	              breath_dir = 1;
	          }
	          __HAL_TIM_SET_COMPARE(&htim10, TIM_CHANNEL_1, (uint16_t)breath_ccr);
	      }
	  }
	  /* USER CODE END 3 */
}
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
/* USER CODE BEGIN 4 */
/* USER CODE BEGIN 4 */

// EXTI 外部中断回调
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_0) {
        key_event = 1;
        HAL_GPIO_TogglePin(GPIOF, GPIO_PIN_6); // 加这一行：如果进中断，L7灯会被强行翻转
    }
}

/* USER CODE END 4 */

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
