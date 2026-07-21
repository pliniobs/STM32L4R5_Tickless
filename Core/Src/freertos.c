/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * File Name          : freertos.c
 * Description        : Code for freertos applications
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
#include "FreeRTOS.h"

#include "cmsis_os.h"
#include "main.h"
#include "task.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FreeRTOSConfig.h"
#include "lptim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define OS_TICK_TIMER_FREQUENCY_HZ 32768U                                                                           // The frequency of the timer used for the OS tick interrupt (HSE = 32768 kHz)
#define OS_TICK_TIMER_PRESCALER 32U                                                                                 // The prescaler value for the timer used for the OS tick interrupt
#define OS_TICK_TIMER_PERIOD (uint32_t)(OS_TICK_TIMER_FREQUENCY_HZ / OS_TICK_TIMER_PRESCALER / configTICK_RATE_HZ)  // The period value for the timer used for the OS tick interrupt
#define OS_TICK_MAX_PERIOD 0xFFFF                                                                                   // The maximum period value for the timer used for the OS tick interrupt

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
/* Flag set from the tick interrupt to allow the sleep processing to know if
 * sleep mode was exited because of an tick interrupt or a different interrupt.
 */

static volatile uint8_t ucTickFlag = pdFALSE;

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
    .name = "defaultTask",
    .stack_size = 128 * 4,
    .priority = (osPriority_t)osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void prvStopTickInterruptTimer(void);
void prvStartTickInterruptTimer(void);
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime);
int32_t ulGetExternalTime(void);
void prvEnterSleepMode(void);
void xPortSysTickHandler(void);
extern void SystemClock_Config(void);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* USER CODE BEGIN VPORT_SUPPORT_TICKS_AND_SLEEP */
void vPortSetupTimerInterrupt(void) {
  __HAL_DBGMCU_FREEZE_LPTIM1();  // Stop the LPTIM1 while debugging
  prvStartTickInterruptTimer();  // Start the LPTIM1 timer to generate an interrupt every OS_TICK_TIMER_PERIOD ticks
}
void HAL_LPTIM_CompareMatchCallback(LPTIM_HandleTypeDef *hlptim) {
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    xPortSysTickHandler();         // Call the FreeRTOS tick handler to increment the tick count and perform context switching if necessary
    prvStartTickInterruptTimer();  // Restart the LPTIM1 timer to generate an interrupt every OS_TICK_TIMER_PERIOD ticks
    ucTickFlag = pdFALSE;
  }
}
void vPortSuppressTicksAndSleep(TickType_t xExpectedIdleTime) {
  int32_t ulLowPowerTimeAfterSleep = 0;
  eSleepModeStatus eSleepStatus;

  /* Read the current time from a time source that will remain operational
     while the microcontroller is in a low power state. */
  /* Stop the timer that is generating the tick interrupt. */
  prvStopTickInterruptTimer();

  /* Enter a critical section that will not effect interrupts bringing the MCU
     out of sleep mode. */
  __disable_irq();

  /* Ensure it is still ok to enter the sleep mode. */
  eSleepStatus = eTaskConfirmSleepModeStatus();

  if (eSleepStatus == eAbortSleep) {
    /* A task has been moved out of the Blocked state since this macro was
       executed, or a context switch is being held pending. Do not enter a
       sleep state. Restart the tick and exit the critical section. */
    prvStartTickInterruptTimer();
    __enable_irq();
  } else {
    if (eSleepStatus == eNoTasksWaitingTimeout) {
      /* It is not necessary to configure an interrupt to bring the
         microcontroller out of its low power state at a fixed time in the
         future. */
      prvEnterSleepMode();  // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt
    } else {
      /* Configure an interrupt to bring the microcontroller out of its low
         power state at the time the kernel next needs to execute. The
         interrupt must be generated from a source that remains operational
         when the microcontroller is in a low power state. */
      prvSetWakeTimeInterrupt(xExpectedIdleTime);

      ucTickFlag = pdFALSE;
      /* Enter the low power state. */
      prvEnterSleepMode();

      /* Determine how long the microcontroller was actually in a low power
         state for, which will be less than xExpectedIdleTime if the
         microcontroller was brought out of low power mode by an interrupt
         other than that configured by the vSetWakeTimeInterrupt() call.
         Note that the scheduler is suspended before
         portSUPPRESS_TICKS_AND_SLEEP() is called, and resumed when
         portSUPPRESS_TICKS_AND_SLEEP() returns. Therefore no other tasks will
         execute until this function completes. */
      ulLowPowerTimeAfterSleep = ulGetExternalTime();

      /* Stop the timer that is generating the tick interrupt. */
      prvStopTickInterruptTimer();

      /* Check if the tick interrupt has already executed while the microcontroller was in a low power state.*/
      if (ucTickFlag != pdTRUE) {
        if (ulLowPowerTimeAfterSleep > xExpectedIdleTime)
          ulLowPowerTimeAfterSleep = xExpectedIdleTime;

        /* Correct the kernels tick count to account for the time the
        microcontroller spent in its low power state. */
        vTaskStepTick(ulLowPowerTimeAfterSleep);

      } else {
        /* The tick interrupt has already executed, and the tick count
           updated.  Reset the flag to allow the low power timer to be
           restarted. */
        ucTickFlag = pdFALSE;
        vTaskStepTick(xExpectedIdleTime);
      }
    }

    /* Exit the critical section - it might be possible to do this immediately
       after the prvSleep() calls. */
    __enable_irq();

    /* Reconfigure the system clock */
    SystemClock_Config();

    /* Restart the timer that is generating the tick interrupt. */
    prvStartTickInterruptTimer();
  }
}
void prvEnterSleepMode(void) {
  HAL_SuspendTick();
  NVIC_ClearPendingIRQ(LPTIM1_IRQn);
  NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);          // Clear the pending interrupt for TIM6 to avoid immediate wakeup from STOP mode
  HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);  // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt
  HAL_ResumeTick();
}
int32_t ulGetExternalTime(void) {
  /* Return the current time in ticks from a time source that will remain
  operational when the microcontroller is in a low power state. */
  return HAL_LPTIM_ReadCounter(&hlptim1);
}
void prvStopTickInterruptTimer(void) {
  HAL_LPTIM_TimeOut_Stop_IT(&hlptim1);  // Stop the LPTIM1 timer that is generating the tick interrupt
  __HAL_LPTIM_CLEAR_FLAG(&hlptim1, LPTIM_FLAG_CMPM | LPTIM_FLAG_ARRM);
  NVIC_ClearPendingIRQ(LPTIM1_IRQn);
}
void prvStartTickInterruptTimer(void) {
  HAL_LPTIM_TimeOut_Start_IT(&hlptim1, OS_TICK_TIMER_PERIOD, OS_TICK_TIMER_PERIOD);
}
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime) {
  HAL_LPTIM_TimeOut_Start_IT(&hlptim1, OS_TICK_TIMER_PERIOD, OS_TICK_TIMER_PERIOD * xExpectedIdleTime);  // Start the LPTIM1 timer to generate an interrupt after xExpectedIdleTime ticks
}
/* USER CODE END VPORT_SUPPORT_TICKS_AND_SLEEP */

/**
 * @brief  FreeRTOS initialization
 * @param  None
 * @retval None
 */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */
}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
 * @brief  Function implementing the defaultTask thread.
 * @param  argument: Not used
 * @retval None
 */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument) {
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for (;;) {
    osDelay(5000);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */
