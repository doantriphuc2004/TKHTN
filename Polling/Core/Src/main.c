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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "DHT11.h"      // Thư viện DHT
#include "i2c_lcd.h"  // Thư viện LCD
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
I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
DHT11_t dht11;

// Dữ liệu dùng chung
float shared_temp = 0.0f;
float shared_humi = 0.0f;

// Chu kỳ mặc định (Có thể thay đổi qua Hercules)
uint32_t period_DHT  = 2000;
uint32_t period_LCD  = 500;
uint32_t period_UART = 3000;

// Quản lý tick
uint32_t last_tick_DHT  = 0;
uint32_t last_tick_LCD  = 0;
uint32_t last_tick_UART = 0;

// Chế độ hiển thị LCD
volatile uint8_t display_mode = 2; // 0: Hum, 1: Temp, 2: Cả hai

// Buffer nhận lệnh UART
#define RX_BUFFER_SIZE 32
uint8_t rx_buffer[RX_BUFFER_SIZE];
uint8_t rx_indx = 0;
uint8_t rx_byte;

char msg_buf[100];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM1_Init(void);
static void MX_USART1_UART_Init(void);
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
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
  // 1. Khởi tạo LCD
    lcd_init();
    lcd_clear();
    lcd_put_cur(0, 2);
    lcd_send_string("PollingMode");
    HAL_Delay(1500);
    lcd_clear();

    // 2. Khởi tạo Timer và DHT11
    HAL_TIM_Base_Start(&htim1); // Kích hoạt Timer1 để dùng cho delay micro giây

    // Khởi tạo struct DHT11: truyền chân GPIOA, PIN 1 (Sửa lại theo thực tế của bạn)
    DHT11_Init(&dht11,DHT_GPIO_Port,DHT_Pin,&htim1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  uint32_t current_tick = HAL_GetTick();

	      /* 1. NHẬN UART: Chỉ xử lý khi có dấu Cách (Space) hoặc Enter */
	      if (HAL_UART_Receive(&huart1, &rx_byte, 1, 0) == HAL_OK)
	      {
	          // Nếu là ký tự kết thúc (Dấu cách, Xuống dòng, Về đầu dòng)
	          if (rx_byte == ' ' || rx_byte == '\r' || rx_byte == '\n')
	          {
	              rx_buffer[rx_indx] = '\0'; // Kết thúc chuỗi trong buffer

	              if (rx_indx > 0)
	              {
	                  // TH 1: Đổi Mode (Chỉ gõ đúng 1 ký tự: 0, 1 hoặc 2)
	                  if (rx_indx == 1 && (rx_buffer[0] >= '0' && rx_buffer[0] <= '2')) {
	                      display_mode = rx_buffer[0] - '0';
	                      sprintf(msg_buf, "\r\n[MODE] -> %d\r\n", display_mode);
	                      HAL_UART_Transmit(&huart1, (uint8_t*)msg_buf, strlen(msg_buf), 100);
	                  }
	                  // TH 2: Cài đặt thời gian (Ví dụ U3000, D2000, L500)
	                  else {
	                      char type = rx_buffer[0];
	                      int val = atoi((char*)&rx_buffer[1]); // Chuyển chữ số sau ký tự đầu thành số nguyên

	                      if (val > 0) {
	                          if (type == 'U' || type == 'u') {
	                              period_UART = (uint32_t)val;
	                              last_tick_UART = current_tick; // Reset nhịp gửi để có hiệu lực ngay
	                              HAL_UART_Transmit(&huart1, (uint8_t*)"\r\nUART SET OK\r\n", 15, 100);
	                          }
	                          else if (type == 'D' || type == 'd') {
	                              period_DHT = (uint32_t)val;
	                              HAL_UART_Transmit(&huart1, (uint8_t*)"\r\nDHT SET OK\r\n", 14, 100);
	                          }
	                          else if (type == 'L' || type == 'l') {
	                              period_LCD = (uint32_t)val;
	                              HAL_UART_Transmit(&huart1, (uint8_t*)"\r\nLCD SET OK\r\n", 14, 100);
	                          }
	                      }
	                  }
	              }
	              rx_indx = 0; // Xóa index để nhận lệnh mới
	              memset(rx_buffer, 0, sizeof(rx_buffer));
	          }
	          else
	          {
	              // Gom ký tự vào buffer cho đến khi thấy dấu Cách hoặc Enter
	              if (rx_indx < 32 - 1) {
	                  rx_buffer[rx_indx++] = rx_byte;
	              }
	          }
	      }

	      /* --- 2. TÁC VỤ ĐỌC DHT11 --- */
	      if (current_tick - last_tick_DHT >= period_DHT)
	      {
	          if (DHT11_Read(&dht11) == 1) {
	              shared_temp = dht11.Temp;
	              shared_humi = dht11.Humi;
	          }
	          last_tick_DHT = current_tick;
	      }

	      /* --- 3. TÁC VỤ HIỂN THỊ LCD --- */
	      if (current_tick - last_tick_LCD >= period_LCD)
	      {
	          char line1[17], line2[17];
	          if (display_mode == 1) {
	              strcpy(line1, "MODE: TEMP ONLY ");
	              sprintf(line2, "    %.1f C      ", shared_temp);
	          }
	          else if (display_mode == 0) {
	              strcpy(line1, "MODE: HUMI ONLY ");
	              sprintf(line2, "    %.1f %%      ", shared_humi);
	          }
	          else {
	              sprintf(line1, "Temp: %.1f C    ", shared_temp);
	              sprintf(line2, "Humi: %.1f %%    ", shared_humi);
	          }
	          lcd_put_cur(0, 0); lcd_send_string(line1);
	          lcd_put_cur(1, 0); lcd_send_string(line2);
	          last_tick_LCD = current_tick;
	      }

	      /* --- 4. TÁC VỤ GỬI LOG UART (CHỐNG GỬI LIÊN TỤC) --- */
	      if (current_tick - last_tick_UART >= period_UART)
	      {
	    	  // Thêm P_DHT và P_LCD vào chuỗi định dạng
	    	      sprintf(msg_buf, "[LOG] Temp:%.1f|Humi:%.1f | P_UART:%lu | P_DHT:%lu | P_LCD:%lu\r\n",
	    	              shared_temp,
	    	              shared_humi,
	    	              period_UART,
	    	              period_DHT,
	    	              period_LCD);

	    	      HAL_UART_Transmit(&huart1, (uint8_t*)msg_buf, strlen(msg_buf), 100);

	    	      // Chốt thời gian mới nhất để bắt đầu chu kỳ nghỉ tiếp theo
	    	      last_tick_UART = HAL_GetTick();
	      }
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

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM1_Init(void)
{

  /* USER CODE BEGIN TIM1_Init 0 */

  /* USER CODE END TIM1_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM1_Init 1 */

  /* USER CODE END TIM1_Init 1 */
  htim1.Instance = TIM1;
  htim1.Init.Prescaler = 71;
  htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim1.Init.Period = 65535;
  htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim1.Init.RepetitionCounter = 0;
  htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim1) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim1, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim1, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM1_Init 2 */

  /* USER CODE END TIM1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(DHT1_GPIO_Port, DHT1_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : DHT1_Pin */
  GPIO_InitStruct.Pin = DHT1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DHT1_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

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
