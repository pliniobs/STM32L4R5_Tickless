#include "App.h"

/* Kernel includes. */
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_gpio.h"
#include "stm32l4xx_hal_lptim.h"
#include "task.h"
#include "timers.h"

/* STM32 Specific Includes */
#include "gpio.h"
#include "lptim.h"
#include "main.h"
#include "stm32l4xx_hal.h"

static void prvLEDBlueTask(void *pvParameters);
static void prvLEDGreenTask(void *pvParameters);
static void prvLOADTask(void *pvParameters);

/**
 * @brief   Suppress the RTOS tick and enter a low‑power STOP1 state.
 *
 * This function is called from the FreeRTOS kernel when the scheduler
 * determines that the system can remain idle for at least
 * \c xExpectedIdleTime tick periods.  The normal SysTick interrupt is
 * stopped and the 16‑bit LPTIM1 peripheral is programmed to generate a
 * wake‑up interrupt after the requested number of ticks.  The CPU is then
 * put into STOP1 mode using HAL_PWREx_EnterSTOP1Mode().
 *
 * When the device wakes (either because the LPTIM interrupt occurred or
 * some other interrupt fired), the clock configuration is restored, the
 * number of complete ticks that elapsed while sleeping is calculated and
 * added to the kernel tick count with vTaskStepTick(), and the SysTick
 * timer is restarted.  If a task becomes ready while sleep preparations
 * are under way, sleep is aborted and the function returns without
 * entering low‑power mode.
 *
 * @param[in] xExpectedIdleTime Number of tick periods that the kernel
 *            expects the system to be idle; limited to 0xFFFF to fit the
 *            LPTIM timeout register.
 *
 * @note    The code assumes a 1024 Hz LPTIM clock (prescaler = 1024).
 *          Adjust the conversion calculations if the clock setup changes.
 */
void App_Init(void) {
  /* Create the queue receive task as described in the comments at the top
  of this    file. */
  //  if (xTaskCreate(/* The function that implements the task. */
  //                  prvLEDBlueTask,
  //                  /* Text name for the task, just to help debugging. */
  //                  "LED BLUE",
  //                  /* The size (in words) of the stack that should be created
  //                  for the task. */
  //                  configMINIMAL_STACK_SIZE + 256,
  //                  /* A parameter that can be passed into the task.  Not used
  //                  in this simple demo. */
  //                  NULL,
  //                  /* The priority to assign to the task.  tskIDLE_PRIORITY
  //                  (which is 0) is the lowest priority.  configMAX_PRIORITIES - 1
  //                  is the highest priority. */
  //                  tskIDLE_PRIORITY + 2,
  //                  /* Used to obtain a handle to the created task.  Not used in
  //                  this simple demo, so set to NULL. */
  //                  NULL) != pdPASS) {
  //    while (1);
  //  }
  //
  //  if (xTaskCreate(/* The function that implements the task. */
  //                  prvLEDGreenTask,
  //                  /* Text name for the task, just to help debugging. */
  //                  "LED GREEN",
  //                  /* The size (in words) of the stack that should be created
  //                  for the task. */
  //                  configMINIMAL_STACK_SIZE + 256,
  //                  /* A parameter that can be passed into the task.  Not used
  //                  in this simple demo. */
  //                  NULL,
  //                  /* The priority to assign to the task.  tskIDLE_PRIORITY
  //                  (which is 0) is the lowest priority.  configMAX_PRIORITIES - 1
  //                  is the highest priority. */
  //                  tskIDLE_PRIORITY + 2,
  //                  /* Used to obtain a handle to the created task.  Not used in
  //                  this simple demo, so set to NULL. */
  //                  NULL) != pdPASS) {
  //    while (1);
  //  }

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
}

static void prvLEDBlueTask(void *pvParameters) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(5000));

    /* Toggle LED */
    HAL_GPIO_WritePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin, GPIO_PIN_SET);
    HAL_Delay(1000);
    HAL_GPIO_WritePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin, GPIO_PIN_RESET);
  }
}

static void prvLEDGreenTask(void *pvParameters) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(3000));

    /* Toggle LED */
    HAL_GPIO_WritePin(BSP_LED_Green_GPIO_Port, BSP_LED_Green_Pin, GPIO_PIN_SET);
    HAL_Delay(1000);
    HAL_GPIO_WritePin(BSP_LED_Green_GPIO_Port, BSP_LED_Green_Pin, GPIO_PIN_RESET);
  }
}

static void prvLOADTask(void *pvParameters) {
  for (;;) {
    vTaskDelay(pdMS_TO_TICKS(5000));

    /* Simulate load */
    HAL_GPIO_WritePin(BSP_LED_Red_GPIO_Port, BSP_LED_Red_Pin, GPIO_PIN_SET);
    HAL_Delay(5000);
    HAL_GPIO_WritePin(BSP_LED_Red_GPIO_Port, BSP_LED_Red_Pin, GPIO_PIN_RESET);
  }
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin) {
  if (GPIO_Pin == GPIO_PIN_13) {
    HAL_GPIO_TogglePin(BSP_LED_Blue_GPIO_Port, BSP_LED_Blue_Pin);
  }
}
