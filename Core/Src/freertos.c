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
#include <stdint.h>
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lptim.h"
#include "FreeRTOSConfig.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define App_LPTIMER_OS_TICK_INTERVAL_MS 1U
#define App_LPTIMER_MAX_PERIOD 0xFFFFU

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
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void prvStopTickInterruptTimer(void);
void prvStartTickInterruptTimer(void);
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime);
unsigned long ulGetExternalTime( void );
void prvEnterSleepMode(void);
void xPortSysTickHandler(void);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationIdleHook(void);
void vApplicationTickHook(void);

/* USER CODE BEGIN 2 */
void vApplicationIdleHook( void )
{
   /* vApplicationIdleHook() will only be called if configUSE_IDLE_HOOK is set
   to 1 in FreeRTOSConfig.h. It will be called on each iteration of the idle
   task. It is essential that code added to this hook function never attempts
   to block in any way (for example, call xQueueReceive() with a block time
   specified, or call vTaskDelay()). If the application makes use of the
   vTaskDelete() API function (as this demo application does) then it is also
   important that vApplicationIdleHook() is permitted to return to its calling
   function, because it is the responsibility of the idle task to clean up
   memory allocated by the kernel to any task that has since been deleted. */
}
/* USER CODE END 2 */

/* USER CODE BEGIN 3 */
void vApplicationTickHook( void )
{
   /* This function will be called by each tick interrupt if
   configUSE_TICK_HOOK is set to 1 in FreeRTOSConfig.h. User code can be
   added here, but the tick hook is called from an interrupt context, so
   code must not attempt to block, and only the interrupt safe FreeRTOS API
   functions can be used (those that end in FromISR()). */
}

void vPortSetupTimerInterrupt(void) {
  __HAL_DBGMCU_FREEZE_LPTIM1();
  //HAL_LPTIM_TimeOut_Start_IT(&hlptim1, App_LPTIMER_MAX_PERIOD, App_LPTIMER_OS_TICK_INTERVAL_MS);
}

void HAL_LPTIM_CompareMatchCallback(LPTIM_HandleTypeDef *hlptim) {
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    /* Call tick handler */
    xPortSysTickHandler();
    /* Restart the timer with the default period */
    //HAL_LPTIM_TimeOut_Start_IT(&hlptim1, App_LPTIMER_MAX_PERIOD, App_LPTIMER_OS_TICK_INTERVAL_MS);
    ucTickFlag = pdTRUE;
  }
}

/* USER CODE END 3 */

/* USER CODE BEGIN VPORT_SUPPORT_TICKS_AND_SLEEP */
void PreSleepProcessing(uint32_t ulExpectedIdleTime){
   HAL_SuspendTick();
}
void PostSleepProcessing(uint32_t ulExpectedIdleTime){
   HAL_ResumeTick();
}
__weak void vPortSuppressTicksAndSleep( TickType_t xExpectedIdleTime )
{
  unsigned long ulLowPowerTimeBeforeSleep = 0, ulLowPowerTimeAfterSleep = 0;
  eSleepModeStatus eSleepStatus;

    /* Read the current time from a time source that will remain operational
       while the microcontroller is in a low power state. */
    //ulLowPowerTimeBeforeSleep = ulGetExternalTime();

    /* Stop the timer that is generating the tick interrupt. */
    prvStopTickInterruptTimer();

    /* Enter a critical section that will not effect interrupts bringing the MCU
       out of sleep mode. */
    __disable_irq();

    /* Ensure it is still ok to enter the sleep mode. */
    eSleepStatus = eTaskConfirmSleepModeStatus();

    if( eSleepStatus == eAbortSleep )
    {
        /* A task has been moved out of the Blocked state since this macro was
           executed, or a context switch is being held pending. Do not enter a
           sleep state. Restart the tick and exit the critical section. */
        prvStartTickInterruptTimer();
        __enable_irq();
    }
    else
    {
        if( eSleepStatus == eNoTasksWaitingTimeout )
        {
            /* It is not necessary to configure an interrupt to bring the
               microcontroller out of its low power state at a fixed time in the
               future. */
            prvEnterSleepMode(); //HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);    // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt
        }
        else
        {
            /* Configure an interrupt to bring the microcontroller out of its low
               power state at the time the kernel next needs to execute. The
               interrupt must be generated from a source that remains operational
               when the microcontroller is in a low power state. */
            prvSetWakeTimeInterrupt( xExpectedIdleTime );
            /* Enter the low power state. */
            prvEnterSleepMode(); //HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);    // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt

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

            /* Correct the kernels tick count to account for the time the
               microcontroller spent in its low power state. */
            vTaskStepTick( ulLowPowerTimeAfterSleep - ulLowPowerTimeBeforeSleep );
        }

        /* Exit the critical section - it might be possible to do this immediately
           after the prvSleep() calls. */
        __enable_irq();

        /* Restart the timer that is generating the tick interrupt. */
        prvStartTickInterruptTimer();
    }
}
void prvEnterSleepMode(void){

   HAL_SuspendTick();
   uint32_t lptim_isr = LPTIM1->ISR;
   uint32_t lptim_cmp = LPTIM1->CMP;
   uint32_t lptim_arr = LPTIM1->ARR;
   uint32_t lptim_cnt = LPTIM1->CNT;
   uint32_t exti_pr1  = EXTI->PR1;
   uint32_t ispr0     = NVIC->ISPR[0];
   uint32_t ispr1     = NVIC->ISPR[1];
   (void)lptim_cmp;
   (void)lptim_arr;
   (void)lptim_cnt;
   (void)lptim_isr;
   (void)exti_pr1;
   (void)ispr0;
   (void)ispr1;
   NVIC_ClearPendingIRQ(LPTIM1_IRQn);
   HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);    // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt
   HAL_ResumeTick();
}
unsigned long ulGetExternalTime( void )
{
   /* Return the current time in ticks from a time source that will remain
   operational when the microcontroller is in a low power state. */
   return HAL_LPTIM_ReadCounter(&hlptim1);
}
void prvStopTickInterruptTimer(void){
   HAL_LPTIM_TimeOut_Stop_IT(&hlptim1); // Stop the LPTIM1 timer that is generating the tick interrupt
   __HAL_LPTIM_CLEAR_FLAG(&hlptim1, LPTIM_FLAG_CMPM | LPTIM_FLAG_ARRM);
   NVIC_ClearPendingIRQ(LPTIM1_IRQn);
}
void prvStartTickInterruptTimer(void){
   HAL_LPTIM_TimeOut_Start_IT(&hlptim1, App_LPTIMER_MAX_PERIOD, App_LPTIMER_OS_TICK_INTERVAL_MS);

}
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime){
   HAL_LPTIM_TimeOut_Start_IT(&hlptim1, App_LPTIMER_MAX_PERIOD, App_LPTIMER_OS_TICK_INTERVAL_MS * xExpectedIdleTime); // Start the LPTIM1 timer to generate an interrupt after xExpectedIdleTime ticks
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
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
  /* Infinite loop */
  for(;;)
  {
      HAL_Delay(1000);
      osDelay(5000);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

