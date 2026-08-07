#include "App.h"

/* Kernel includes. */
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_gpio.h"
#include "stm32l4xx_hal_lptim.h"
#include "stm32l4xx_hal_rcc.h"
#include "task.h"
#include "timers.h"

/* STM32 Specific Includes */
#include "driver_gpio.h"
#include "main.h"
#include "stm32l4xx_hal.h"

#define LPTUART_RX_TX_BUFFER_SIZE 32
UART_HandleTypeDef hlpuart1;
uint8_t RX_Data;
uint8_t RX_Buffer[LPTUART_RX_TX_BUFFER_SIZE];
uint16_t RX_Buffer_Counter = 0;

static void prvLEDBlueTask(void *pvParameters);
static void prvLEDGreenTask(void *pvParameters);
static void prvLOADTask(void *pvParameters);
void Configure_UART(void);

void App_Init(void) {
  /* Create the queue receive task as described in the comments at the top
  of this    file. */
  // if (xTaskCreate(/* The function that implements the task. */
  //                 prvLEDBlueTask,
  //                 /* Text name for the task, just to help debugging. */
  //                 "LED BLUE",
  //                 /* The size (in words) of the stack that should be created
  //                 for the task. */
  //                 configMINIMAL_STACK_SIZE + 256,
  //                 /* A parameter that can be passed into the task.  Not used
  //                 in this simple demo. */
  //                 NULL,
  //                 /* The priority to assign to the task.  tskIDLE_PRIORITY
  //                 (which is 0) is the lowest priority.  configMAX_PRIORITIES - 1
  //                 is the highest priority. */
  //                 tskIDLE_PRIORITY + 2,
  //                 /* Used to obtain a handle to the created task.  Not used in
  //                 this simple demo, so set to NULL. */
  //                 NULL) != pdPASS) {
  //   while (1);
  // }

  // if (xTaskCreate(/* The function that implements the task. */
  //                 prvLEDGreenTask,
  //                 /* Text name for the task, just to help debugging. */
  //                 "LED GREEN",
  //                 /* The size (in words) of the stack that should be created
  //                 for the task. */
  //                 configMINIMAL_STACK_SIZE + 256,
  //                 /* A parameter that can be passed into the task.  Not used
  //                 in this simple demo. */
  //                 NULL,
  //                 /* The priority to assign to the task.  tskIDLE_PRIORITY
  //                 (which is 0) is the lowest priority.  configMAX_PRIORITIES - 1
  //                 is the highest priority. */
  //                 tskIDLE_PRIORITY + 2,
  //                 /* Used to obtain a handle to the created task.  Not used in
  //                 this simple demo, so set to NULL. */
  //                 NULL) != pdPASS) {
  //   while (1);
  // }

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOG_CLK_ENABLE();
  HAL_PWREx_EnableVddIO2();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  gpioSetPinModeOutput(BSP_LED_Red_GPIO_Port, BSP_LED_Red_Pin);
  gpioSetPinModeOutput(BSP_LED_Green_GPIO_Port, BSP_LED_Green_Pin);
  gpioSetPinModeOutput(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.Alternate = GPIO_AF0_MCO;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  HAL_RCC_MCOConfig(RCC_MCO1, RCC_MCO1SOURCE_LSE, RCC_MCODIV_1);

  /* EXTI interrupt init*/
  HAL_NVIC_SetPriority(EXTI15_10_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);

  if (xTaskCreate(/* The function that implements the task. */
                  prvLOADTask,
                  /* Text name for the task, just to help debugging. */
                  "LOAD TASK",
                  /* The size (in words) of the stack that should be created
                  for the task. */
                  configMINIMAL_STACK_SIZE + 256,
                  /* A parameter that can be passed into the task.  Not used
                  in this simple demo. */
                  NULL,
                  /* The priority to assign to the task.  tskIDLE_PRIORITY
                  (which is 0) is the lowest priority.  configMAX_PRIORITIES - 1
                  is the highest priority. */
                  tskIDLE_PRIORITY + 2,
                  /* Used to obtain a handle to the created task.  Not used in
                  this simple demo, so set to NULL. */
                  NULL) != pdPASS) {
    while (1);
  }

  Configure_UART();
}

static void prvLEDBlueTask(void *pvParameters) {
  for (;;) {
    /* Toggle LED */
    gpioWritePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin, 1);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpioWritePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin, 0);

    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

static void prvLEDGreenTask(void *pvParameters) {
  for (;;) {
    /* Toggle LED */
    gpioWritePin(BSP_LED_Green_GPIO_Port, BSP_LED_Green_Pin, 1);
    vTaskDelay(pdMS_TO_TICKS(200));
    gpioWritePin(BSP_LED_Green_GPIO_Port, BSP_LED_Green_Pin, 0);

    vTaskDelay(pdMS_TO_TICKS(4000));
  }
}

static void prvLOADTask(void *pvParameters) {
  for (;;) {
    /* Simulate load */
    gpioWritePin(BSP_LED_Red_GPIO_Port, BSP_LED_Red_Pin, 1);
    HAL_Delay(2000);  // vTaskDelay(pdMS_TO_TICKS(300));
    gpioWritePin(BSP_LED_Red_GPIO_Port, BSP_LED_Red_Pin, 0);

    vTaskDelay(pdMS_TO_TICKS(5000));
  }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == GPIO_PIN_13) {
    HAL_GPIO_TogglePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin);
  }
}

void Configure_UART(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the peripherals clock
   */
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_LPUART1;
  PeriphClkInit.Lpuart1ClockSelection = RCC_LPUART1CLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    Error_Handler();
  }

  /* LPUART1 clock enable */
  __HAL_RCC_LPUART1_CLK_ENABLE();

  __HAL_RCC_GPIOG_CLK_ENABLE();
  HAL_PWREx_EnableVddIO2();
  /**LPUART1 GPIO Configuration
  PG7     ------> LPUART1_TX
  PG8     ------> LPUART1_RX
  */
  GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF8_LPUART1;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* LPUART1 interrupt Init */
  HAL_NVIC_SetPriority(LPUART1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(LPUART1_IRQn);

  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 9600;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK) {
    Error_Handler();
  }

  /**
   *  LPUART preparation for Low Power operation
   *
   */

  /* Setup the wakeup event for LPUART */
  UART_WakeUpTypeDef WakeUpSelection = {
      .WakeUpEvent = UART_WAKEUP_ON_STARTBIT};
  if (HAL_UARTEx_StopModeWakeUpSourceConfig(&hlpuart1, WakeUpSelection) != HAL_OK) {
    Error_Handler();
  }

  /* Enable LPUART RX Not Empty Interrupt to trigger wakeup */
  __HAL_UART_ENABLE_IT(&hlpuart1, UART_IT_RXNE);

  /* Ensure no transfers are ongoing */
  while (__HAL_UART_GET_FLAG(&hlpuart1, USART_ISR_BUSY) == SET);

  /* Ensure the LPUART is ready to receive */
  while (__HAL_UART_GET_FLAG(&hlpuart1, USART_ISR_REACK) == RESET);

  /* Clear the LPUART wakeup flag */
  __HAL_UART_CLEAR_FLAG(&hlpuart1, UART_CLEAR_WUF);

  /* Enable Wakeup from stop mode interrupt for the LPUART */
  __HAL_UART_ENABLE_IT(&hlpuart1, UART_IT_WUF);

  /*Enable Wakeup of MCU from the LPUART */
  HAL_UARTEx_EnableStopMode(&hlpuart1);

  /**
   *
   * Data receiving setup
   */
  HAL_UART_Receive_IT(&hlpuart1, &RX_Data, 1);  // Start the data reception
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (RX_Buffer_Counter < LPTUART_RX_TX_BUFFER_SIZE) {
    RX_Buffer[RX_Buffer_Counter++] = RX_Data;
  } else {
    RX_Buffer_Counter = 0;
  }

  HAL_UART_Receive_IT(&hlpuart1, &RX_Data, 1);  // Restart the data reception
}

void LPUART1_IRQHandler(void) {
  /* Check if it's a wakeup or standard RXNE interrupt */
  if (__HAL_UART_GET_FLAG(&hlpuart1, UART_FLAG_WUF) != RESET) {
    __HAL_UART_CLEAR_FLAG(&hlpuart1, UART_CLEAR_WUF);  // Clear Wakeup Flag
  }

  HAL_UART_IRQHandler(&hlpuart1);
}
