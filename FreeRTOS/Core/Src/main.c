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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "DHT11.h"
#include "i2c_lcd.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "queue.h"
#include "semphr.h"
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

TIM_HandleTypeDef htim4;

UART_HandleTypeDef huart1;

/* Definitions for Task_ISR */
osThreadId_t Task_ISRHandle;
const osThreadAttr_t Task_ISR_attributes = {
  .name = "Task_ISR",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};
/* Definitions for Task_DHT */
osThreadId_t Task_DHTHandle;
const osThreadAttr_t Task_DHT_attributes = {
  .name = "Task_DHT",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for Task_LCD */
osThreadId_t Task_LCDHandle;
const osThreadAttr_t Task_LCD_attributes = {
  .name = "Task_LCD",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for Task_UART */
osThreadId_t Task_UARTHandle;
const osThreadAttr_t Task_UART_attributes = {
  .name = "Task_UART",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for myQueueTemp */
osMessageQueueId_t myQueueTempHandle;
const osMessageQueueAttr_t myQueueTemp_attributes = {
  .name = "myQueueTemp"
};
/* Definitions for myQueueHumi */
osMessageQueueId_t myQueueHumiHandle;
const osMessageQueueAttr_t myQueueHumi_attributes = {
  .name = "myQueueHumi"
};
/* Definitions for myMutexUART */
osMutexId_t myMutexUARTHandle;
const osMutexAttr_t myMutexUART_attributes = {
  .name = "myMutexUART"
};
/* USER CODE BEGIN PV */
#define RX_BUFFER_SIZE 64
DHT11_t dht11;

// Chu kì thực hiện Task (ms)
uint16_t period_DHT = 2000;
uint16_t period_LCD = 500;
uint16_t period_UART = 3000;

volatile uint8_t display_mode = 2;

// Biến cho UART
uint8_t rx_buffer[RX_BUFFER_SIZE];
uint8_t rx_byte_temp;
uint8_t rx_indx = 0;
char msg_buf[150];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_TIM4_Init(void);
static void MX_USART1_UART_Init(void);
void StartTaskISR(void *argument);
void StartTaskDHT(void *argument);
void StartTaskLCD(void *argument);
void StartTaskUART(void *argument);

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
  MX_TIM4_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
    DHT11_Init(&dht11,DHT_GPIO_Port,DHT_Pin,&htim4);
    HAL_TIM_Base_Start(&htim4);

    lcd_init();
    lcd_put_cur(0, 0);
    lcd_send_string("PreemptiveMode");
    HAL_Delay(1000);
    lcd_clear();

    HAL_UART_Receive_IT(&huart1, &rx_byte_temp, 1);
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Create the mutex(es) */
  /* creation of myMutexUART */
  myMutexUARTHandle = osMutexNew(&myMutexUART_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of myQueueTemp */
  myQueueTempHandle = osMessageQueueNew (1, sizeof(float), &myQueueTemp_attributes);

  /* creation of myQueueHumi */
  myQueueHumiHandle = osMessageQueueNew (1, sizeof(float), &myQueueHumi_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of Task_ISR */
  Task_ISRHandle = osThreadNew(StartTaskISR, NULL, &Task_ISR_attributes);

  /* creation of Task_DHT */
  Task_DHTHandle = osThreadNew(StartTaskDHT, NULL, &Task_DHT_attributes);

  /* creation of Task_LCD */
  Task_LCDHandle = osThreadNew(StartTaskLCD, NULL, &Task_LCD_attributes);

  /* creation of Task_UART */
  Task_UARTHandle = osThreadNew(StartTaskUART, NULL, &Task_UART_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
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
  * @brief TIM4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM4_Init(void)
{

  /* USER CODE BEGIN TIM4_Init 0 */

  /* USER CODE END TIM4_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 71;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 65535;
  htim4.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim4.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim4, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */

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
  HAL_GPIO_WritePin(DHT11_GPIO_Port, DHT11_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : DHT11_Pin */
  GPIO_InitStruct.Pin = DHT11_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(DHT11_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if(huart->Instance == USART1)
  {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // Gửi thông báo (Notification) để đánh thức Task_ISR ngay lập tức
    vTaskNotifyGiveFromISR(Task_ISRHandle, &xHigherPriorityTaskWoken);

    // Tiếp tục nhận byte tiếp theo
    HAL_UART_Receive_IT(&huart1, &rx_byte_temp, 1);

    // Ép buộc chuyển ngữ cảnh (Context Switch) nếu Task_ISR có ưu tiên cao hơn
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartTaskISR */
/**
  * @brief  Function implementing the Task_ISR thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartTaskISR */
void StartTaskISR(void *argument)
{
  /* USER CODE BEGIN 5 */
	for(;;)
	  {
	    // Đợi tín hiệu từ HAL_UART_RxCpltCallback
	    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

	    // Kiểm tra ký tự kết thúc lệnh (Dấu cách, \r, hoặc \n)
	    if (rx_byte_temp == ' ' || rx_byte_temp == '\r' || rx_byte_temp == '\n')
	    {
	      rx_buffer[rx_indx] = '\0';

	      if (rx_indx > 0)
	      {
	        // TH 1: Đổi Mode (Độ dài = 1)
	        if (rx_indx == 1 && (rx_buffer[0] >= '0' && rx_buffer[0] <= '2')) {
	          display_mode = rx_buffer[0] - '0';
	        }
	        // TH 2: Cài đặt chu kỳ (Ví dụ: U3000, D500, L100)
	        else {
	          char type = rx_buffer[0];
	          int val = atoi((char*)&rx_buffer[1]);
	          if (val > 0) {
	            if (type == 'U' || type == 'u')      period_UART = (uint16_t)val;
	            else if (type == 'D' || type == 'd') period_DHT = (uint16_t)val;
	            else if (type == 'L' || type == 'l') period_LCD = (uint16_t)val;
	          }
	        }
	      }

	      // Phản hồi phản hồi ngay lên Hercules (Dùng Mutex để an toàn)
	      if(osMutexAcquire(myMutexUARTHandle, 100) == osOK) {
	        sprintf(msg_buf, "\r\n[Priority_Task] Executed! Mode: %d | UART:%dms\r\n", display_mode, period_UART);
	        HAL_UART_Transmit(&huart1, (uint8_t*)msg_buf, strlen(msg_buf), 100);
	        osMutexRelease(myMutexUARTHandle);
	      }

	      rx_indx = 0;
	      memset(rx_buffer, 0, RX_BUFFER_SIZE);
	    }
	    else {
	      // Lưu ký tự vào buffer
	      if (rx_indx < RX_BUFFER_SIZE - 1) {
	        rx_buffer[rx_indx++] = rx_byte_temp;
	      }
	    }
	  }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartTaskDHT */
/**
* @brief Function implementing the Task_DHT thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskDHT */
void StartTaskDHT(void *argument)
{
  /* USER CODE BEGIN StartTaskDHT */
	uint32_t tick = osKernelGetTickCount();
	    float temp, hum;

	    for (;;)
	    {
	        // Đọc cảm biến DHT11
	        if (DHT11_Read(&dht11) == 1)
	        {
	            temp = dht11.Temp;
	            hum  = dht11.Humi;

	            // Ghi đè dữ liệu mới nhất vào Queue để các Task khác sử dụng
	            xQueueOverwrite(myQueueTempHandle, &temp);
	            xQueueOverwrite(myQueueHumiHandle, &hum);
	        }

	        // Đợi cho đến chu kỳ tiếp theo dựa trên biến period_DHT
	        tick += period_DHT;
	        osDelayUntil(tick);
	    }
  /* USER CODE END StartTaskDHT */
}

/* USER CODE BEGIN Header_StartTaskLCD */
/**
* @brief Function implementing the Task_LCD thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskLCD */
void StartTaskLCD(void *argument)
{
  /* USER CODE BEGIN StartTaskLCD */
	float t_lcd = 0, h_lcd = 0;
	    char line1[17], line2[17];
	    uint32_t tick = osKernelGetTickCount();

	    for(;;)
	    {
	        // Lấy dữ liệu từ Queue (Peek để không làm mất dữ liệu cho Task UART)
	        xQueuePeek(myQueueTempHandle, &t_lcd, 0);
	        xQueuePeek(myQueueHumiHandle, &h_lcd, 0);

	        // Xử lý nội dung hiển thị theo Mode
	        if (display_mode == 1) {
	            strcpy(line1, "MODE: TEMP ONLY ");
	            sprintf(line2, "    %.1f C      ", t_lcd);
	        }
	        else if (display_mode == 0) {
	            strcpy(line1, "MODE: HUMI ONLY ");
	            sprintf(line2, "    %.1f %%      ", h_lcd);
	        }
	        else {
	            sprintf(line1, "Temp: %.1f C    ", t_lcd);
	            sprintf(line2, "Humi: %.1f %%    ", h_lcd);
	        }

	        // Cập nhật lên LCD
	        lcd_put_cur(0, 0);
	        lcd_send_string(line1);
	        lcd_put_cur(1, 0);
	        lcd_send_string(line2);

	        // Đợi theo chu kỳ period_LCD
	        tick += period_LCD;
	        osDelayUntil(tick);
	    }
  /* USER CODE END StartTaskLCD */
}

/* USER CODE BEGIN Header_StartTaskUART */
/**
* @brief Function implementing the Task_UART thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTaskUART */
void StartTaskUART(void *argument)
{
  /* USER CODE BEGIN StartTaskUART */
	float temp, hum;
	  uint32_t tick = osKernelGetTickCount();
	  for(;;)
	  {
	    // Lấy dữ liệu từ Queue (không lấy ra khỏi queue để LCD còn dùng)
	    xQueuePeek(myQueueTempHandle, &temp, 0);
	    xQueuePeek(myQueueHumiHandle, &hum, 0);

	    if(osMutexAcquire(myMutexUARTHandle, osWaitForever) == osOK)
	    {
	      // Log thông số và các chu kỳ hiện tại
	      sprintf(msg_buf, "[LOG] Temp:%.1f|Humi:%.1f | P_UART:%d | P_DHT:%d | P_LCD:%d\r\n",
	              temp, hum, period_UART, period_DHT, period_LCD);
	      HAL_UART_Transmit(&huart1, (uint8_t*)msg_buf, strlen(msg_buf), 100);

	      // Mô phỏng việc gửi dữ liệu nặng
	      HAL_UART_Transmit(&huart1, (uint8_t*)"UART_Busy: ", 11, 100);
	      for(int i = 0; i < 15; i++) {
	        HAL_UART_Transmit(&huart1, (uint8_t*)"#", 1, 10);
	        osDelay(30); // Trong khi delay, Task_ISR vẫn có thể chiếm quyền
	      }
	      HAL_UART_Transmit(&huart1, (uint8_t*)" [OK]\r\n", 7, 100);

	      osMutexRelease(myMutexUARTHandle);
	    }

	    tick += period_UART;
	    osDelayUntil(tick);
	  }
  /* USER CODE END StartTaskUART */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM2 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM2)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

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
