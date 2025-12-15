/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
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
#include <math.h>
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

/* USER CODE BEGIN PV */
/* ===== LIVE EXPRESSIONS (дивись ці змінні в Debug) ===== */
volatile int16_t ax_raw, ay_raw, az_raw;
volatile float   ax_g, ay_g, az_g;
volatile float   roll_deg, pitch_deg;
volatile uint8_t mpu_ok = 0;
volatile uint8_t mpu_whoami = 0;
volatile uint32_t loop_cnt = 0;

/* ===== MPU6500 CONFIG (Variant 6: 75 Hz, ±2g) ===== */
#define MPU_ADDR        (0x68 << 1)   // AD0=0 -> 0x68. Якщо AD0=1, постав (0x69<<1)
#define WHO_AM_I        0x75
#define PWR_MGMT_1      0x6B
#define SMPLRT_DIV      0x19
#define ACCEL_CONFIG    0x1C
#define ACCEL_CONFIG2   0x1D
#define ACCEL_XOUT_H    0x3B

static const float ACC_SENS_2G = 16384.0f;     // LSB/g for ±2g
static const float RAD2DEG     = 57.2957795f;  // 180/pi
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static HAL_StatusTypeDef MPU_Write(uint8_t reg, uint8_t val)
{
  return HAL_I2C_Mem_Write(&hi2c1, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, &val, 1, 100);
}

static HAL_StatusTypeDef MPU_Read(uint8_t reg, uint8_t *buf, uint16_t len)
{
  return HAL_I2C_Mem_Read(&hi2c1, MPU_ADDR, reg, I2C_MEMADD_SIZE_8BIT, buf, len, 100);
}

static void MPU6500_Init_Variant6(void)
{
  uint8_t id = 0;

  mpu_ok = 0;

  // WHO_AM_I
  if (MPU_Read(WHO_AM_I, &id, 1) != HAL_OK) return;
  mpu_whoami = id;

  // MPU6500 часто повертає 0x70, сумісні можуть 0x68
  if (id != 0x70 && id != 0x68) return;

  // Wake up
  if (MPU_Write(PWR_MGMT_1, 0x00) != HAL_OK) return;
  HAL_Delay(50);

  // Variant 6: акселерометр ±2g => AFS_SEL=0 => ACCEL_CONFIG=0x00
  if (MPU_Write(ACCEL_CONFIG, 0x00) != HAL_OK) return;

  // Трохи фільтрації акселя (стабільніше)
  // 0x03 — популярний варіант DLPF
  if (MPU_Write(ACCEL_CONFIG2, 0x03) != HAL_OK) return;

  // Частота: базова 1 кГц / (1 + SMPLRT_DIV)
  // SMPLRT_DIV=12 => ~76.9 Гц (максимально близько до 75 без складних налаштувань)
  if (MPU_Write(SMPLRT_DIV, 12) != HAL_OK) return;

  mpu_ok = 1;
}

static void MPU6500_ReadAccel(void)
{
  uint8_t b[6];

  if (!mpu_ok) return;
  if (MPU_Read(ACCEL_XOUT_H, b, 6) != HAL_OK) return;

  ax_raw = (int16_t)((b[0] << 8) | b[1]);
  ay_raw = (int16_t)((b[2] << 8) | b[3]);
  az_raw = (int16_t)((b[4] << 8) | b[5]);

  ax_g = (float)ax_raw / ACC_SENS_2G;
  ay_g = (float)ay_raw / ACC_SENS_2G;
  az_g = (float)az_raw / ACC_SENS_2G;
}

static void Compute_RollPitch_FromAccel(void)
{
  // методичка:
  // roll (крен)  = atan(ay/az)
  // pitch(тангаж)= atan(-ax/sqrt(ay^2+az^2))
  // краще використовувати atan2f (правильні квадранти)
  float roll  = atan2f(ay_g, az_g);
  float pitch = atan2f(-ax_g, sqrtf(ay_g*ay_g + az_g*az_g));

  roll_deg  = roll  * RAD2DEG;
  pitch_deg = pitch * RAD2DEG;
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
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */

  HAL_Delay(50);
  MPU6500_Init_Variant6();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

    // ~75 Hz (13.33 ms). SMPLRT_DIV дає ~76.9 Гц, а цикл оновлюємо приблизно 75 Гц.
    MPU6500_ReadAccel();
    Compute_RollPitch_FromAccel();

    loop_cnt++;

    HAL_Delay(13);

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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE2);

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
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOB_CLK_ENABLE();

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
