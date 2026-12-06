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
#include "i2c_lcd.h"
#include <stdint.h>
#include <stdbool.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define CONTADOR_MIN        0U //Valor mínimo del display
#define CONTADOR_MAX        7U //valor máximo del display
#define DEBOUNCE_MS         200U //ms de antirrebote
#define ADC_READ_MS         20U //intervalo de tiempo en ms entre lecturas del potenciómetro
#define PWM_MAX_ARR         4095U //Tope del contador PWM
#define PWM_MIN_BRILLO      30U     // Minimo visible para que no se apague el LED con el brillo al minimo
#define LCD_I2C_ADDR        0x4E    // Dirección I2C de la "mochila" del LCD

//DISPLAY
#define BTN_SUBIR_PORT      GPIOB
#define BTN_SUBIR_PIN       GPIO_PIN_12 //boton  subir contador
#define BTN_BAJAR_PORT      GPIOB
#define BTN_BAJAR_PIN       GPIO_PIN_13 //boton  bajar contador

/* Mapeo de segmentos DISPLAY:
 * PD0 -> Seg A (Pin 10)
 * PD1 -> Seg B (Pin 9)
 * PD2 -> Seg C (Pin 1)
 * PD3 -> Seg D (Pin 4)
 * PD4 -> Seg E (Pin 3)
 * PD5 -> Seg F (Pin 6)
 * PD6 -> Seg G (Pin 5)
 */
#define SEG_A_PIN           GPIO_PIN_0
#define SEG_B_PIN           GPIO_PIN_1
#define SEG_C_PIN           GPIO_PIN_2
#define SEG_D_PIN           GPIO_PIN_3
#define SEG_E_PIN           GPIO_PIN_4
#define SEG_F_PIN           GPIO_PIN_5
#define SEG_G_PIN           GPIO_PIN_6
#define SEG_ALL_MASK        (SEG_A_PIN | SEG_B_PIN | SEG_C_PIN | \
                             SEG_D_PIN | SEG_E_PIN | SEG_F_PIN | SEG_G_PIN)

//POTENCIÓMETRO
#define LED_BRILLO_TIM      (&htim4) //Canal 4 para el regulador de brillo
#define LED_BRILLO_CH       TIM_CHANNEL_4
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim4;

/* USER CODE BEGIN PV */
/* En anodo comun: 1 = segmento encendido, 0 = apagado.
 */
static const uint8_t tabla_digitos_7seg[10] = {
	0x3F, // 0: A B C D E F
    0x06, // 1:   B C
    0x5B, // 2: A B   D E   G
    0x4F, // 3: A B C D     G
    0x66, // 4:   B C     F G
    0x6D, // 5: A   C D   F G
    0x7D, // 6: A   C D E F G
    0x07, // 7: A B C
    0x7F, // 8: A B C D E F G
    0x6F  // 9: A B C D   F G
};
static I2C_LCD_HandleTypeDef lcd1; //Handler Pantalla LCD
static volatile uint8_t turno_actual = 0U;   // 0 = Equipo Azul, 1 = Equipo Rojo
static uint8_t turno_mostrado = 255U;        // Fuerza escribir en el LCD al inicio
static uint8_t contador = 0;
static volatile bool flag_subir = false; //Flag Display
static volatile bool flag_bajar = false; //Flag Display
static uint32_t ultimo_tick_subir = 0U;
static uint32_t ultimo_tick_bajar = 0U;
static uint32_t ultimo_tick_adc = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_TIM4_Init(void);
static void MX_I2C1_Init(void);
/* USER CODE BEGIN PFP */
static void mostrar_digito_7seg(uint8_t digito); // Enciende los segmentos PD0..PD6
static void actualizar_brillo_led_adc(void);        // Lee ADC1 (PA1) y ajusta el PWM de TIM4_CH4 (PD15)

//Funciones pantalla LCD
static void mostrar_turno_lcd(uint8_t turno);// Escribe "Turno equipo azul" o "Turno equipo rojo" en la pantalla según el turno.

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
//FUNCIONES DISPLAY
static void mostrar_digito_7seg(uint8_t digito)
{
    if (digito > 9U) //Protección ante fallos
    {
        return;
    }

    uint8_t mask = tabla_digitos_7seg[digito];

    /* Encendemos todos los segmentos primero (SET = nivel alto en anodo comun) */
    HAL_GPIO_WritePin(GPIOD, SEG_ALL_MASK, GPIO_PIN_SET);

    /* Encendemos solo los segmentos activos (RESET = nivel bajo en anodo comun) */
    if (mask & (1U << 0)) HAL_GPIO_WritePin(GPIOD, SEG_A_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 1)) HAL_GPIO_WritePin(GPIOD, SEG_B_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 2)) HAL_GPIO_WritePin(GPIOD, SEG_C_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 3)) HAL_GPIO_WritePin(GPIOD, SEG_D_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 4)) HAL_GPIO_WritePin(GPIOD, SEG_E_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 5)) HAL_GPIO_WritePin(GPIOD, SEG_F_PIN, GPIO_PIN_RESET);
    if (mask & (1U << 6)) HAL_GPIO_WritePin(GPIOD, SEG_G_PIN, GPIO_PIN_RESET);
}

//FUNCIONES REGULADOR BRILLO
static void actualizar_brillo_led_adc(void)
{
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 10U) == HAL_OK)
    {
        uint32_t valor_adc = HAL_ADC_GetValue(&hadc1); // 0..4095 (12 bits)
        uint32_t arr = LED_BRILLO_TIM->Instance->ARR;

        /* Escala 0..4095 a PWM_MIN_BRILLO..PWM_MAX_ARR */
        uint32_t pulso_base = PWM_MIN_BRILLO +
                              ((valor_adc * (PWM_MAX_ARR - PWM_MIN_BRILLO)) / PWM_MAX_ARR);

        uint32_t compare = (arr == PWM_MAX_ARR) ? pulso_base : ((pulso_base * arr) / PWM_MAX_ARR);

        __HAL_TIM_SET_COMPARE(LED_BRILLO_TIM, LED_BRILLO_CH, compare);
    }
    HAL_ADC_Stop(&hadc1);
}

//FUNCIONES PANTALLA LCD

static void mostrar_turno_lcd(uint8_t turno)//Escribe "Turno equipo azul" o "Turno equipo rojo"
{
    lcd_clear(&lcd1);
    lcd_gotoxy(&lcd1, 0, 0);

    if (turno == 0U)//De momento no hay forma de cambiar de turno
    {
        lcd_puts(&lcd1, "Turno equipo azul");
    }
    else
    {
        lcd_puts(&lcd1, "Turno equipo rojo");
    }
}



void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) //Configuración de la función callback (activa flags)
{
    uint32_t ahora = HAL_GetTick();

    if (GPIO_Pin == BTN_SUBIR_PIN) //PIN PB12
    {
        if ((ahora - ultimo_tick_subir) >= DEBOUNCE_MS)
        {
            ultimo_tick_subir = ahora;
            flag_subir = true;
        }
    }
    else if (GPIO_Pin == BTN_BAJAR_PIN) //PIN PB13
    {
        if ((ahora - ultimo_tick_bajar) >= DEBOUNCE_MS)
        {
            ultimo_tick_bajar = ahora;
            flag_bajar = true;
        }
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
  SystemClock_Config();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_TIM4_Init();
  MX_I2C1_Init();
  /* USER CODE BEGIN 2 */
  mostrar_digito_7seg(contador);

      lcd1.hi2c = &hi2c1;
      lcd1.address = LCD_I2C_ADDR;
      lcd_init(&lcd1);
      lcd_clear(&lcd1);
      mostrar_turno_lcd(turno_actual);
      turno_mostrado = turno_actual;

      HAL_TIM_PWM_Start(LED_BRILLO_TIM, LED_BRILLO_CH);
      actualizar_brillo_led_adc();
      ultimo_tick_adc = HAL_GetTick();
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
      {
          /* USER CODE BEGIN WHILE */
	  	  //Actualizar, para cambiar el display
          bool actualizar = false;
          if (flag_subir)
          {
              flag_subir = false;
              contador = (contador >= CONTADOR_MAX) ? CONTADOR_MIN : (uint8_t)(contador + 1U);
              actualizar = true;
          }

          if (flag_bajar)
          {
              flag_bajar = false;
              contador = (contador <= CONTADOR_MIN) ? CONTADOR_MAX : (uint8_t)(contador - 1U);
              actualizar = true;
          }

          if (actualizar)
          {
              mostrar_digito_7seg(contador);
          }

          //MOSTRAR TURNO EN LCD
          uint8_t turno_snapshot = turno_actual;
                  if (turno_snapshot != turno_mostrado)
                  {
                      mostrar_turno_lcd(turno_snapshot);
                      turno_mostrado = turno_snapshot;
                  }
           //REGULADOR DE BRILLO
          uint32_t ahora = HAL_GetTick();
             if ((ahora - ultimo_tick_adc) >= ADC_READ_MS)
             {
              ultimo_tick_adc = ahora;
              actualizar_brillo_led_adc();
             }
    /* USER CODE END WHILE */
      }
    /* USER CODE BEGIN 3 */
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
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV2;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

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
  TIM_OC_InitTypeDef sConfigOC = {0};

  /* USER CODE BEGIN TIM4_Init 1 */

  /* USER CODE END TIM4_Init 1 */
  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 0;
  htim4.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim4.Init.Period = 4096-1;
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
  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim4, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigOC.OCMode = TIM_OCMODE_PWM1;
  sConfigOC.Pulse = 0;
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(&htim4, &sConfigOC, TIM_CHANNEL_4) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM4_Init 2 */

  /* USER CODE END TIM4_Init 2 */
  HAL_TIM_MspPostInit(&htim4);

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
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOD, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6, GPIO_PIN_RESET);

  /*Configure GPIO pins : PB12 PB13 */
  GPIO_InitStruct.Pin = GPIO_PIN_12|GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PD0 PD1 PD2 PD3
                           PD4 PD5 PD6 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3
                          |GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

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
