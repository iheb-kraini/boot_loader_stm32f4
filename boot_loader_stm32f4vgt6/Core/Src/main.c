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
#include <constant.h>
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <string.h>
#include "xmode.h"
#include "monocypher-ed25519.h"
#include "appHeader.h"

#define RAM_START 0x20000000U
#define RAM_END   0x20020000U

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
UART_HandleTypeDef huart4;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_UART4_Init(void);
/* USER CODE BEGIN PFP */
void jump_to_app(uint32_t app_start);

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
  MX_UART4_Init();
  /* USER CODE BEGIN 2 */
  const slot_rec_t *slot =find_latest();
  uint32_t app_start =APP_START_A;
  if (slot == NULL){
	  HAL_UART_Transmit(&huart4, (uint8_t *)"no app yet", 10, 100);
	  // no slot so clear the sectors then jump to flash

		FLASH_EraseInitTypeDef EraseInit ={
				.TypeErase = FLASH_TYPEERASE_SECTORS,
				.Sector = FLASH_SECTOR_2,
				.NbSectors =2U,
				.VoltageRange = FLASH_VOLTAGE_RANGE_3,
		};
		uint32_t sectorError =0;
		HAL_FLASH_Unlock();
		HAL_StatusTypeDef res = HAL_FLASHEx_Erase(&EraseInit, &sectorError);
		HAL_FLASH_Lock();
		if (res != HAL_OK)
			return 1;
	  goto flash_loop;
  }
  else if (slot->slot ==0){
	  app_start = APP_START_A;
	  HAL_UART_Transmit(&huart4, (uint8_t *)"A is used", 9, 100);
  }else {
	  app_start = APP_START_B;
	  HAL_UART_Transmit(&huart4, (uint8_t *)"B is used", 9, 100);
  }
  uint8_t pinState = HAL_GPIO_ReadPin( GPIOA, GPIO_PIN_2);
  app_header_t header = {0};
  memcpy(&header,(uint32_t *)app_start,sizeof(app_header_t));
  if (pinState ==0){
	  if (isHeaderValid(&header) &&
		  	  	  crypto_ed25519_check( (const uint8_t *)&header.signature,PUBLIC_KEY,
				  (const uint8_t *)app_start+0x200,header.size)==0){

	  jump_to_app(app_start+0x200);

  }
	  else {
		  //recover test the other slot maybe ?
	  }

  }


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  flash_loop:
  slot_rec_t new_slot ={0};
  uint8_t app_version =0;
  if (slot== NULL){
	   new_slot = (slot_rec_t){0,0,SLOT_COMMIT_MAGIC};
  }
  else {
	  memcpy(&new_slot, slot, sizeof(new_slot));
	  new_slot.seq++;
	  new_slot.slot = slot->slot +1 %2;
	  uint32_t old_app_start = (slot->slot ==0)? APP_START_A:APP_START_B;
	  memcpy(&app_version, (const void *)(old_app_start + 8U),sizeof(app_version));
  }

  app_start = (new_slot.slot ==0)? APP_START_A:APP_START_B;
  while (1)
  {
	  HAL_FLASH_Unlock();
	  if (xmode_flash(&huart4,new_slot.slot,app_version)==0){
		  memcpy(&header,(uint32_t *)app_start,sizeof(app_header_t));
		  if (isHeaderValid(&header) &&
				  	  	  crypto_ed25519_check( (const uint8_t *)&header.signature,PUBLIC_KEY,
						  (const uint8_t *)app_start+0x200,header.size)==0){
			  // save slot before jump to the app & check if any slot sector need erase
			  uint32_t new_slot_add = (uint32_t) (slot +1);
			  if (slot == NULL)
				  new_slot_add = SLOT_SECTOR_1_ADD;
			  if (new_slot_add + sizeof(slot_rec_t) > SLOT_SECTOR_2_ADD- sizeof(slot_rec_t))
				  new_slot_add = SLOT_SECTOR_2_ADD;
			  if ((uint32_t) slot <SLOT_SECTOR_2_ADD && new_slot_add>=SLOT_SECTOR_2_ADD){
				  //ERASE SLOT SECTOR 2 BEFORE WRITING THERE FOR THE FIRST TIME
				  FLASH_EraseInitTypeDef EraseInit ={
				  				.TypeErase = FLASH_TYPEERASE_SECTORS,
				  				.Sector = FLASH_SECTOR_3,// or falsh sector num 8 in other slot
				  				.NbSectors =1U,
				  				.VoltageRange = FLASH_VOLTAGE_RANGE_3,
				};
				uint32_t sectorError =0;

				HAL_StatusTypeDef res = HAL_FLASHEx_Erase(&EraseInit, &sectorError);

				if (res != HAL_OK)
					return res;


			  }
			  if (new_slot_add> (SLOT_SECTOR_2_ADD +SECTOR_SIZE - sizeof(slot_rec_t)) ){
				  //erase slot 1 and set new slot add to start of sector 1
				  FLASH_EraseInitTypeDef EraseInit ={
				 				  				.TypeErase = FLASH_TYPEERASE_SECTORS,
				 				  				.Sector = FLASH_SECTOR_2,// or falsh sector num 8 in other slot
				 				  				.NbSectors =1U,
				 				  				.VoltageRange = FLASH_VOLTAGE_RANGE_3,
				};
				uint32_t sectorError =0;

				HAL_StatusTypeDef res = HAL_FLASHEx_Erase(&EraseInit, &sectorError);

				if (res != HAL_OK)
					return res;
			  }
			  if (saveSlot(&new_slot, new_slot_add) ==0){
				  HAL_FLASH_Lock();
				  jump_to_app(app_start+0x200);

			  }

		  }
	    }
	  HAL_FLASH_Lock();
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
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief UART4 Initialization Function
  * @param None
  * @retval None
  */
static void MX_UART4_Init(void)
{

  /* USER CODE BEGIN UART4_Init 0 */

  /* USER CODE END UART4_Init 0 */

  /* USER CODE BEGIN UART4_Init 1 */

  /* USER CODE END UART4_Init 1 */
  huart4.Instance = UART4;
  huart4.Init.BaudRate = 115200;
  huart4.Init.WordLength = UART_WORDLENGTH_8B;
  huart4.Init.StopBits = UART_STOPBITS_1;
  huart4.Init.Parity = UART_PARITY_NONE;
  huart4.Init.Mode = UART_MODE_TX_RX;
  huart4.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart4.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN UART4_Init 2 */

  /* USER CODE END UART4_Init 2 */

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
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin : PA2 */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void jump_to_app(uint32_t app_start)
{
    uint32_t sp    = *(volatile uint32_t *)app_start;
    uint32_t reset = *(volatile uint32_t *)(app_start + 4U);

    if (sp < RAM_START || sp > RAM_END)            return;
    if (reset < app_start || reset >= app_start + MAX_APP_SIZE) return;

    HAL_FLASH_Lock();
    HAL_UART_DeInit(&huart4);
    /* HAL_GPIO_DeInit(<your button port>, <your button pin>); */
    HAL_DeInit();

    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;

    for (int i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFFU;
        NVIC->ICPR[i] = 0xFFFFFFFFU;
    }

    SCB->VTOR = app_start;
    __DSB();
    __ISB();

    __asm volatile ("msr msp, %0 \n bx %1" :: "r"(sp), "r"(reset));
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
