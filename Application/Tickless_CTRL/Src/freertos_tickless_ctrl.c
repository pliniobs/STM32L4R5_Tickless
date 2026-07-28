#include "freertos_tickless_ctrl.h"

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "main.h"
#include "math.h"
#include "task.h"

LPTIM_HandleTypeDef hlptim1;  // LPTIM Timer Handler

extern void SystemClock_Config(void);  // STM32 Cube HAL generated function to configure the system clock
void xPortSysTickHandler(void);        // FREERTOS weak function to manage the Tick Function.

/* Flag set from the tick interrupt to allow the sleep processing to know if
 * sleep mode was exited because of an tick interrupt or a different interrupt.
 */
static volatile uint8_t ucTickFlag = pdFALSE;

/**
 * @brief  Hook function called the by the RTOS to configure the tick timer.
 * @param  none.
 * @retval none.
 */
void vPortSetupTimerInterrupt(void) {
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_LPTIM1;
  PeriphClkInit.Lptim1ClockSelection = RCC_LPTIM1CLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    Error_Handler();
  }

  /* LPTIM1 clock enable */
  __HAL_RCC_LPTIM1_CLK_ENABLE();

  /* LPTIM1 interrupt Init */
  HAL_NVIC_SetPriority(LPTIM1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(LPTIM1_IRQn);

  hlptim1.Instance = LPTIM1;
  hlptim1.Init.Clock.Source = LPTIM_CLOCKSOURCE_APBCLOCK_LPOSC;
  hlptim1.Init.Clock.Prescaler = LPTIM_PRESCALER_DIV32;
  hlptim1.Init.Trigger.Source = LPTIM_TRIGSOURCE_SOFTWARE;
  hlptim1.Init.OutputPolarity = LPTIM_OUTPUTPOLARITY_HIGH;
  hlptim1.Init.UpdateMode = LPTIM_UPDATE_IMMEDIATE;
  hlptim1.Init.CounterSource = LPTIM_COUNTERSOURCE_INTERNAL;
  hlptim1.Init.Input1Source = LPTIM_INPUT1SOURCE_GPIO;
  hlptim1.Init.Input2Source = LPTIM_INPUT2SOURCE_GPIO;
  if (HAL_LPTIM_Init(&hlptim1) != HAL_OK) {
    Error_Handler();
  }

  __HAL_DBGMCU_FREEZE_LPTIM1();  // Stop the LPTIM1 while debugging

  prvStartTickInterruptTimer();  // Start the LPTIM1 timer to generate an interrupt every OS_TICK_TIMER_PERIOD ticks
}

/**
 * @brief This function handles LPTIM1 global interrupt and manage the RTOS tick.
 */
void LPTIM1_IRQHandler(void) {
  HAL_LPTIM_IRQHandler(&hlptim1);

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
    __asm("NOP");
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

    /* Restart the timer that is generating the tick interrupt. */
    prvStartTickInterruptTimer();
  }
}

/**
 * @brief  Place the microcontroller in a low-power state.
 *
 * @param  none.
 * @retval none.
 *
 * @note: Actions performed by this function includes (in order):
 * 			1 -> Stop the STM32 HAL tick timer and clear the pending interrupt (if necessary).
 * 			2 -> Place the microcontroller on low-power state.
 * 			3 -> Reconfigure the microcontroller clock (if necessary).
 * 			4 -> Restart the STM32 HAL tick timer.
 *
 */
void prvEnterSleepMode(void) {
  HAL_SuspendTick();
  NVIC_ClearPendingIRQ(TIM6_DAC_IRQn);          // Clear the pending interrupt for TIM6 to avoid immediate wakeup from STOP mode
  HAL_PWREx_EnterSTOP1Mode(PWR_STOPENTRY_WFI);  // Enter STOP1 mode, will wake on LPTIM interrupt or any other enabled interrupt

  /* Reconfigure the system clock */
  // NODE_ClockReconfig();

  HAL_ResumeTick();
}

/**
 * @brief  Return the remaining time before the wake-up time reach the timeout value.
 * @param  none.
 * @retval uint32_t Duration (in milliseconds) spent in low-power mode before a wake-up event.
 *
 * @note 	The microcontroller may wake-up from low-power mode earlier than
 * 			expected idle time due to an event or interrupt. This function returns the
 * 			time, in milliseconds, that the microcontroller remained in the
 * 			low-power state.
 */
uint32_t ulGetExternalTime(void) {
  return HAL_LPTIM_ReadCounter(&hlptim1);
}

/**
 * @brief  Stop the RTOS tick interrupt timer.
 * @param  none.
 * @retval none.
 *
 */
void prvStopTickInterruptTimer(void) {
  HAL_LPTIM_TimeOut_Stop_IT(&hlptim1);  // Stop the LPTIM1 timer that is generating the tick interrupt
}

/**
 * @brief  Start the RTOS tick interrupt timer with the default configTICK_RATE_HZ
 * 			configured in FreeRTOSConfig.h
 * @param  none.
 * @retval none.
 *
 */
void prvStartTickInterruptTimer(void) {
  HAL_LPTIM_TimeOut_Start_IT(&hlptim1, OS_TICK_TIMER_PERIOD, OS_TICK_TIMER_PERIOD);
}

/**
 * @brief  Start the RTOS tick interrupt timer with the expected idle tick time.
 * 			configured in FreeRTOSConfig.h
 * @param  xExpectedIdleTime -> Time interval to wake-up the microcontroller.
 * @retval none.
 *
 */
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime) {
  HAL_LPTIM_TimeOut_Start_IT(&hlptim1, OS_TICK_TIMER_PERIOD, OS_TICK_TIMER_PERIOD * xExpectedIdleTime);  // Start the LPTIM1 timer to generate an interrupt after xExpectedIdleTime ticks
}
