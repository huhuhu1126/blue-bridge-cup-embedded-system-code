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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include "stdio.h"
#include "lcd.h"
#include "i2c_hal.h"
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
int Page = 0;
float val_R37,val_R38,VR37,VR38,FR39,FR40;
uint8_t PWM_R39_state = 0,PWM_R40_state = 0;
uint8_t rx_cnt = 0,rx_buf[10],uart_buf[20];
uint8_t key_val = 0,key_dowm = 0,key_up = 0,key_old = 0;
uint16_t R39_cnt1 = 0,R39_cnt2 = 0,R40_cnt1 = 0,R40_cnt2 = 0;
uint32_t keyTick = 0,LED_Date = 0,uartTick = 0,dowm_time = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t key_read()
{
	uint8_t temp = 0;
	if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0) == 0) temp = 1;
	if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1) == 0) temp = 2;
	if(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2) == 0) temp = 3;
	if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0) == 0) temp = 4;
	return temp;
}
void LED_Disp(unsigned char ucLED)
{
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_All,1);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,1);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,0);

	HAL_GPIO_WritePin(GPIOC,ucLED << 8,0);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,1);
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,0);	
}
void KEY_Process(void)
{
	if(uwTick - keyTick < 20) return;
	keyTick = uwTick;
	
	key_val = key_read();
	key_dowm = key_val & (key_val ^ key_old);
	key_up = ~ key_val & (key_val ^ key_old);
	key_old = key_val;
	
	switch(key_dowm)
	{
		case 1:
			dowm_time = uwTick;
		break;
		case 2:
			LED_Date &=~ 0x01;
		break;
		case 3:
			LED_Date &=~ 0x02;
	}
	if(key_up == 1 && uwTick - dowm_time >= 2000) LED_Date |= 0x02;
	else if(key_up == 1 && uwTick - dowm_time < 1000) LED_Date |= 0x01;
}
void LCD_Process(void)
{
	if(Page == 0)
	{
		char text[20];
		LCD_DisplayStringLine(Line1,(uint8_t *)"        DATA");
		sprintf(text,"      VR37:%.2fV  ",VR37);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"      VR38:%.2fV  ",VR38);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"      FR39:%.0fHz  ",FR39);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
		sprintf(text,"      FR40:%.0fHz  ",FR40);
		LCD_DisplayStringLine(Line6,(uint8_t *)text);
	}
}	

void ADC_Process(void)
{
	HAL_ADC_Start(&hadc1);
	val_R38 = HAL_ADC_GetValue(&hadc1);
	VR38 = val_R38 / 4095.0f * 3.3f;
	
	HAL_ADC_Start(&hadc2);
	val_R37 = HAL_ADC_GetValue(&hadc2);
	VR37 = val_R37 / 4095.0f * 3.3f;
}
extern void sendchar(char *ch);
int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1,(unsigned char *)&ch,1,50);
	return ch;
}

void UART_Clear(void)
{
	if(uwTick - uartTick < 50) return;
	uartTick = uwTick;
	rx_cnt = 0;
	memset(rx_buf,'\0',sizeof(rx_buf));
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	uartTick = uwTick;
	rx_buf[rx_cnt++] = uart_buf[0];
	
	HAL_UART_Receive_IT(&huart1,uart_buf,1);
}
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	if(htim == &htim2)
	{
		if(PWM_R40_state == 0)
		{
			TIM2->CNT = 0;
			TIM2->CCER |= 0x02;
			PWM_R40_state = 1;
		}
		else if(PWM_R40_state == 1)
		{
			R40_cnt1 = TIM2->CNT;
			TIM2->CCER &=~ 0x02;
			PWM_R40_state = 2;
		}
		else if(PWM_R40_state == 2)
		{
			R40_cnt2 = TIM2->CNT;
			FR40 = 1000000 / R40_cnt2;
			PWM_R40_state = 0;
		}
		HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
	}
	if(htim == &htim3)
	{
		if(PWM_R39_state == 0)
		{
			TIM3->CNT = 0;
			TIM3->CCER |= 0x02;
			PWM_R39_state = 1;
		}
		else if(PWM_R39_state == 1)
		{
			R39_cnt1 = TIM3->CNT;
			TIM3->CCER &=~ 0x02;
			PWM_R39_state = 2;
		}
		else if(PWM_R39_state == 2)
		{
			R39_cnt2 = TIM3->CNT;
			FR39 = 1000000 / R39_cnt2;
			PWM_R39_state = 0;
		}
	}
	HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_1);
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
	LCD_Init();
	LCD_SetTextColor(White);
	LCD_SetBackColor(Black);
	LCD_Clear(Black);
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_TIM16_Init();
  MX_TIM17_Init();
  MX_USART1_UART_Init();
  /* USER CODE BEGIN 2 */
	HAL_TIM_PWM_Start(&htim17,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim16,TIM_CHANNEL_1);
	HAL_TIM_IC_Start_IT(&htim3,TIM_CHANNEL_1);
	HAL_TIM_IC_Start_IT(&htim2,TIM_CHANNEL_1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		LED_Disp(LED_Date);
		KEY_Process();
		LCD_Process();
		ADC_Process();
		UART_Clear();		
		HAL_UART_Receive_IT(&huart1,uart_buf,1); 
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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV3;
  RCC_OscInitStruct.PLL.PLLN = 20;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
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

#ifdef  USE_FULL_ASSERT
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
