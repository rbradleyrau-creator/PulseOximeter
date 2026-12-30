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

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define SP02_HP_FILTER_ALPHA 0.9543f
#define SP02_LP_FILTER_ALPHA 0.6180f
#define HR_HP_FILTER_ALPHA 0.675f
#define HR_LP_FILTER_ALPHA 0.308f

#define BUFFER_SIZE 512 // Number of samples before peaks are computed (10*128)
#define BUFFER_SAMPLE_START 32 // We toss out the first half-second so 64 / 2 = 32
#define MEDIAN_FILT_PNT 5 // 5-point median filter for corrupted samples
#define FINGER_THRESHOLD_MIN 50000.0f
#define LOOP_DELAY 1000 / FS
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi3;

PCD_HandleTypeDef hpcd_USB_DRD_FS;

/* USER CODE BEGIN PV */
static volatile uint32_t red_pd1        = 0;
static volatile uint32_t ir_pd1         = 0;
static volatile uint32_t green_pd1      = 0;
static volatile uint32_t red_pd2        = 0;
static volatile uint32_t ir_pd2         = 0;
static volatile uint32_t green_pd2      = 0;

// Variable declarations/initializations
float rBuffer[BUFFER_SIZE] = {0.0f}, iBuffer[BUFFER_SIZE] = {0.0f};
float gBuffer[BUFFER_SIZE] = {0.0f};
int bufferIdx = 0, hr = 0;
float sp02 = 0.0f;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USB_PCD_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI1_Init(void);
static void MX_SPI3_Init(void);
/* USER CODE BEGIN PFP */
static void PERIPHERAL_Init(); // initializes all peripherals
static void updateHR();
static void updateSP02();
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void on_sample(const MAX86141_Sample *s)
{
    switch (s->tag) {
        case MAX86141_TAG_PPG1_LEDC1: ir_pd1 = s->value; break;      // PPG1 IR
        case MAX86141_TAG_PPG1_LEDC2: red_pd1 = s->value; break;     // PPG1 Red
        case MAX86141_TAG_PPG1_LEDC3: green_pd1 = s->value; break;   // PPG1 Green
        case MAX86141_TAG_PPG2_LEDC1: ir_pd2 = s->value; 
          // Update IR buffer
          if (bufferIdx < BUFFER_SIZE) { // Out of Range protection
            float avgIR = ((float) ir_pd1 + (float) ir_pd2) / 2;
            iBuffer[bufferIdx] = avgIR;
          }
        break;      // PPG2 IR
        case MAX86141_TAG_PPG2_LEDC2: red_pd2 = s->value; 
          // Update red buffer
          if (bufferIdx < BUFFER_SIZE) { // Out of Range protection
            float avgRed = ((float) red_pd1 + (float) red_pd2) / 2;
            rBuffer[bufferIdx] = avgRed;
          }
        break;     // PPG2 Red
        case MAX86141_TAG_PPG2_LEDC3: green_pd2 = s->value;
          // Update green buffer
          if (bufferIdx < BUFFER_SIZE) {
            float avgGreen = ((float) green_pd1 + (float) green_pd2) / 2;
            gBuffer[bufferIdx] = avgGreen;

            bufferIdx++; // increment all buffers (green is collected last)
          }
          // Check to see if all sample have been collected for this interval
          if (bufferIdx >= BUFFER_SIZE) {
            updateHR();
            updateSP02();
            bufferIdx = 0; // set all buffer indices to zero
          }
        break;   // PPG2 Green
        default: break; 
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
  MX_USB_PCD_Init();
  MX_I2C1_Init();
  MX_SPI1_Init();
  MX_SPI3_Init();
  /* USER CODE BEGIN 2 */

  // Initialize all peripherals
  PERIPHERAL_Init();

  // Variable declarations/intializations
  int loopCnt = 0;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // Grab latest sample
    MAX86141_Poll(on_sample);

    // At 64sps x 6, The FIFO fills in ~330ms
    HAL_Delay(100);

    Pwr_Btn_CheckForPress();

    // Only updates once per second
    if (loopCnt >= 5) {

      loopCnt = 0;

      if (!isFingerDetected()) {
        // Reset data collection until finger is detected again.
        // bufferIdx = 0;
        hr = 0;
        sp02 = 0.0f;
        resetIntervalBuffer();
      } 

      updateScreen(&hi2c1, hr, sp02, false);
      
    }
    loopCnt++;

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
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE2);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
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
  hi2c1.Init.Timing = 0x00303D5B;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_256;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI3_Init(void)
{

  /* USER CODE BEGIN SPI3_Init 0 */

  /* USER CODE END SPI3_Init 0 */

  /* USER CODE BEGIN SPI3_Init 1 */

  /* USER CODE END SPI3_Init 1 */
  /* SPI3 parameter configuration*/
  hspi3.Instance = SPI3;
  hspi3.Init.Mode = SPI_MODE_MASTER;
  hspi3.Init.Direction = SPI_DIRECTION_1LINE;
  hspi3.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi3.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi3.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi3.Init.NSS = SPI_NSS_SOFT;
  hspi3.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi3.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi3.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi3.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi3.Init.CRCPolynomial = 7;
  hspi3.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi3.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi3) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI3_Init 2 */

  /* USER CODE END SPI3_Init 2 */

}

/**
  * @brief USB Initialization Function
  * @param None
  * @retval None
  */
static void MX_USB_PCD_Init(void)
{

  /* USER CODE BEGIN USB_Init 0 */

  /* USER CODE END USB_Init 0 */

  /* USER CODE BEGIN USB_Init 1 */

  /* USER CODE END USB_Init 1 */
  hpcd_USB_DRD_FS.Instance = USB_DRD_FS;
  hpcd_USB_DRD_FS.Init.dev_endpoints = 8;
  hpcd_USB_DRD_FS.Init.speed = USBD_FS_SPEED;
  hpcd_USB_DRD_FS.Init.phy_itface = PCD_PHY_EMBEDDED;
  hpcd_USB_DRD_FS.Init.Sof_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.low_power_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.lpm_enable = DISABLE;
  hpcd_USB_DRD_FS.Init.battery_charging_enable = DISABLE;
  if (HAL_PCD_Init(&hpcd_USB_DRD_FS) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USB_Init 2 */

  /* USER CODE END USB_Init 2 */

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
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  /*Configure GPIO pins : PA2 PA3 PA4 */
  GPIO_InitStruct.Pin = GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PB0 */
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /*Configure GPIO pins : PA2 */
  GPIO_InitStruct.Pin  = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;      
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
int isFingerDetected() {

  float currGreen = ((float) green_pd1 + (float) green_pd2) / 2;

  if (currGreen > FINGER_THRESHOLD_MIN) {
    return 1;
  }

  return 0;
}

static void PERIPHERAL_Init() {
  // NOTE: All delays are for visual effect

  // Ensure that the both CS bits are high before initialization
  HAL_GPIO_WritePin(MAX_CS_PORT, MAX_CS_PIN, GPIO_PIN_SET); 
  HAL_GPIO_WritePin(ST7735_CS_PORT, ST7735_CS_PIN, GPIO_PIN_SET); 

  // Initialize LCD display (with ST7735 drivers)
  ST7735_Init(1);

  // Initialize max86141
  MAX86141_Init();

  // Initialize Battery readings
  HAL_StatusTypeDef stc3115init = STC3115_Init(&hi2c1);
  if (stc3115init != HAL_OK) {
    while (1);
  }

  // Display Loading bar for visual effect
  ST7735_LoadingBar();

  updateScreen(&hi2c1, hr, sp02, true);

}

static void updateHR() {

  medianFilter(gBuffer, BUFFER_SIZE, MEDIAN_FILT_PNT);

  float hpFiltered;
  float hp_prevInput_grn = gBuffer[0], hp_prevOutput_grn = 0.0f, lp_prevOutput_grn = 0.0f;
  for (int i = 0; i < BUFFER_SIZE; i++) {
    hpFiltered = highPassFilter(gBuffer[i], &hp_prevInput_grn, &hp_prevOutput_grn, HR_HP_FILTER_ALPHA);
    gBuffer[i] = lowPassFilter(hpFiltered, &lp_prevOutput_grn, HR_LP_FILTER_ALPHA);
  }

  findPeaks(gBuffer + BUFFER_SAMPLE_START, BUFFER_SIZE - BUFFER_SAMPLE_START);
  hr = (int) heartRate();
}

static void updateSP02() {

  medianFilter(rBuffer, BUFFER_SIZE, MEDIAN_FILT_PNT);
  medianFilter(iBuffer, BUFFER_SIZE, MEDIAN_FILT_PNT);

  float dcRed = mean(rBuffer, BUFFER_SIZE);
  float dcIR = mean(iBuffer, BUFFER_SIZE);

   // Filter before finding AC component
  float hpFiltered;
  float hp_prevInput_red = rBuffer[0] - dcRed, hp_prevOutput_red = rBuffer[0] - dcRed, lp_prevOutput_red = rBuffer[0] - dcRed;
  for (int i = 0; i < BUFFER_SIZE; i++) {
    hpFiltered = highPassFilter(rBuffer[i] - dcRed, &hp_prevInput_red, &hp_prevOutput_red, SP02_HP_FILTER_ALPHA);
    rBuffer[i] = lowPassFilter(hpFiltered, &lp_prevOutput_red, SP02_LP_FILTER_ALPHA);
  }

  float hp_prevInput_ir = iBuffer[0] - dcIR, hp_prevOutput_ir = iBuffer[0] - dcIR, lp_prevOutput_ir = iBuffer[0] - dcIR;
  for (int i = 0; i < BUFFER_SIZE; i++) {
    hpFiltered = highPassFilter(iBuffer[i] - dcIR, &hp_prevInput_ir, &hp_prevOutput_ir, SP02_HP_FILTER_ALPHA);
    iBuffer[i] = lowPassFilter(hpFiltered, &lp_prevOutput_ir, SP02_LP_FILTER_ALPHA);
  }

  sp02 = (float) calculate_SpO2(rBuffer + BUFFER_SAMPLE_START, iBuffer + BUFFER_SAMPLE_START, dcRed, dcIR, BUFFER_SIZE - BUFFER_SAMPLE_START);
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
