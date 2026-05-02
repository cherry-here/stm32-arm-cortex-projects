/**
 * STM32F103C8 LED Blinking Timer -- ARM Cortex-M3
 * Author: Mothi Charan Naik Desavath
 * Hardware: STM32F103C8T6 "Blue Pill" + ST-Link V2
 * Features: TIM2 peripheral, 2s interval, HAL + bare-metal register access
 *
 * Clock Tree:
 *   HSE (8 MHz crystal) -> PLL (x9) -> SYSCLK (72 MHz)
 *                                      v
 *   APB1 Prescaler (/2) -> APB1 Bus (36 MHz) -> Timer Clock (x2 = 72 MHz)
 *
 * Timer Calculation:
 *   Target: 2.0 seconds -> 0.5 Hz frequency
 *   TIM2 Clock = 72 MHz
 *   Prescaler (PSC) = 7200 - 1 = 7199  -> 72 MHz / 7200 = 10 kHz tick
 *   Auto-Reload (ARR) = 10000 - 1 = 9999 -> 10 kHz / 10000 = 1 Hz (1s half-period)
 *   With update event -> 2.0 seconds total toggle period
 */

/* Includes */
#include "stm32f1xx_hal.h"

/* Private variables */
TIM_HandleTypeDef htim2;

/* Private function prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM2_Init(void);

int main(void) {
    /* HAL initialization */
    HAL_Init();

    /* Configure system clock to 72 MHz via PLL */
    SystemClock_Config();

    /* Enable GPIOC and TIM2 clocks */
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM2_CLK_ENABLE();

    /* Initialize peripherals */
    MX_GPIO_Init();
    MX_TIM2_Init();

    /* Start timer */
    HAL_TIM_Base_Start_IT(&htim2);

    /* Enable global interrupts */
    __enable_irq();

    /* Main loop -- all work done in interrupt */
    while (1) {
        /* Low-power mode while waiting */
        __WFI();
    }
}

/**
 * @brief  System Clock Configuration
 *         HSE (8 MHz) -> PLL (x9) -> SYSCLK = 72 MHz
 */
void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Configure HSE oscillator as PLL source */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;  /* 8 MHz x 9 = 72 MHz */
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    /* Configure AHB, APB1, APB2 prescalers */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                  | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;   /* HCLK = 72 MHz */
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;   /* APB1 = 36 MHz */
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;   /* APB2 = 72 MHz */
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

/**
 * @brief  GPIO Initialization -- PC13 as Output Push-Pull
 *         On-board LED is active-low (ON when PC13 = LOW)
 */
static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;         /* Push-Pull output */
    GPIO_InitStruct.Pull = GPIO_NOPULL;                 /* No pull-up/down */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;        /* 2 MHz (LED only) */
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    /* Start with LED OFF (active-low = HIGH = off) */
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);
}

/**
 * @brief  TIM2 Initialization -- 2-second period for LED toggle
 *
 *   Timer clock = 72 MHz (APB1 timer clock is doubled when APB1 prescaler != 1)
 *   PSC = 7199  -> Counter clock = 72 MHz / 7200 = 10 kHz
 *   ARR = 9999  -> Overflow every 10000 / 10 kHz = 1.0 seconds
 *   LED toggles on each overflow -> 2.0 second blink period
 */
static void MX_TIM2_Init(void) {
    htim2.Instance = TIM2;
    htim2.Init.Prescaler = 7199;           /* PSC: divide by 7200 */
    htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim2.Init.Period = 9999;              /* ARR: count to 10000 */
    htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_Base_Init(&htim2);

    /* Enable update interrupt */
    HAL_TIM_Base_Start_IT(&htim2);
}

/**
 * @brief  TIM2 Update Interrupt Handler
 *         Called when counter overflows -> toggle PC13 (LED)
 */
void TIM2_IRQHandler(void) {
    HAL_TIM_IRQHandler(&htim2);
}

/**
 * @brief  HAL Timer Period Elapsed Callback
 *         Toggle LED every timer overflow (every 1 second -> 2s blink)
 */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == TIM2) {
        HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);  /* Toggle on-board LED */
    }
}