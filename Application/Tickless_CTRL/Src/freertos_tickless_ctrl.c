#include "freertos_tickless_ctrl.h"

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "main.h"
#include "math.h"
#include "stm32l4xx_hal_lptim.h"
#include "task.h"

/* Flag set from the tick interrupt to allow the sleep processing to know if
 * sleep mode was exited because of an tick interrupt or a different interrupt.
 */
static volatile uint8_t ucTickFlag = pdFALSE;

/* LPTIM clock configuration */
RCC_PeriphCLKInitTypeDef PeriphClkInit = {
    .PeriphClockSelection = RCC_PERIPHCLK_LPTIM1,
    .Lptim1ClockSelection = RCC_LPTIM1CLKSOURCE_LSE,
};

/* LPTIM timer configuration */
LPTIM_HandleTypeDef hlptim1 = {
    .Instance = LPTIM1,
    .Init.Clock.Source = LPTIM_CLOCKSOURCE_APBCLOCK_LPOSC,
    .Init.Clock.Prescaler = LPTIM_PRESCALER_DIV1,
    .Init.Trigger.Source = LPTIM_TRIGSOURCE_SOFTWARE,
    .Init.OutputPolarity = LPTIM_OUTPUTPOLARITY_HIGH,
    .Init.UpdateMode = LPTIM_UPDATE_IMMEDIATE,
    .Init.CounterSource = LPTIM_COUNTERSOURCE_INTERNAL,
    .Init.Input1Source = LPTIM_INPUT1SOURCE_GPIO,
    .Init.Input2Source = LPTIM_INPUT2SOURCE_GPIO,
};

/*
 * lptimTickPeriodValue determine lptim LPTIM counter tick value used to calculate the reload value based on the expected idle time provided by the RTOS.
 */
const float lptimTickPeriodValue = ((float)configTIMER_PRESCALLER / (float)configTIMER_INPUT_FREQUENCY) * 1000.0f;

/*
 * lptimDefaultReloadValue determine LPTIM reload value for the FreeRTOS default tick period value
 *  This value is based on the macro configTICK_RATE_HZ present in FreeRTOSConfig.h
 */
const uint32_t lptimDefaultReloadValue = (uint32_t)(((1000.0f / (float)configTICK_RATE_HZ) / lptimTickPeriodValue) + 0.5f);

/* Determine LPTIM maximum timeout register value to prevent timer overflow */
const uint32_t lptimMaxReloadValue = configTIMER_MAX_PERIOD - 10;

extern void SystemClock_Config(void);  // STM32 Cube HAL generated function to configure the system clock
extern void SYSCLKConfig_STOP(void);
/**
 * @brief FREERTOS weak function to manage the Tick Function.
 *
 */
void xPortSysTickHandler(void);

/**
 * @brief  Convert a desired time in miliseconds to timer timeout value.
 * @param[in]  timeValue_ms -> Time in miliseconds to convert in ticks period
 * @retval Timer timeout register value.
 */
uint32_t convertTimeToTicks(uint32_t timeValue_ms);

/**
 * @brief  Convert a timeout value to miliseconds.
 * @param[in]  timeoutValue -> Timeout register value.
 * @retval Equivalent time value in millisseconds.
 */
uint32_t convertTicksToTime(uint32_t timeoutValue);

/**
 * @brief  Hook function called the by the RTOS to configure the tick timer.
 * @param  none.
 * @retval none.
 */
void vPortSetupTimerInterrupt(void) {
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
    Error_Handler();
  }

  /* LPTIM1 clock enable */
  __HAL_RCC_LPTIM1_CLK_ENABLE();

  /* LPTIM1 interrupt Init */
  HAL_NVIC_SetPriority(LPTIM1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(LPTIM1_IRQn);

  if (HAL_LPTIM_Init(&hlptim1) != HAL_OK) {
    Error_Handler();
  }

  // Start the LPTIM with the default tick rate set on configTICK_RATE_HZ
  prvSetWakeTimeInterrupt(lptimDefaultReloadValue);

  __HAL_DBGMCU_FREEZE_LPTIM1();  // Stop the LPTIM1 while debugging
}

/**
 * @brief This function handles LPTIM1 global interrupt and manage the RTOS tick.
 */
void LPTIM1_IRQHandler(void) {
  HAL_LPTIM_IRQHandler(&hlptim1);

  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) {
    xPortSysTickHandler();  // Call the FreeRTOS tick handler to increment the tick count and perform context switching if necessary
    ucTickFlag = pdTRUE;
  }

  // Restart the LPTIM with the default tick rate set on configTICK_RATE_HZ
  prvSetWakeTimeInterrupt(lptimDefaultReloadValue);
}

void vPortSuppressTicksAndSleep(TickType_t xExpectedIdleTime) {
  uint32_t ulLowPowerTimeAfterSleep = 0;
  eSleepModeStatus eSleepStatus;
  uint32_t timerCounterValue = 0;
  uint32_t timerRemainingCounterValue = 0;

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

      timerCounterValue = convertTimeToTicks(xExpectedIdleTime);

      /* Check if the calculated tick value is greater than the maximum timer timeout value. */
      if (timerCounterValue > configTIMER_MAX_PERIOD)
        timerCounterValue = lptimMaxReloadValue;  // If true, set the timer to the maximum period.

      prvSetWakeTimeInterrupt(timerCounterValue);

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
      timerRemainingCounterValue = ulGetExternalTime();

      ulLowPowerTimeAfterSleep = convertTicksToTime(timerRemainingCounterValue);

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
  }

  /* Exit the critical section - it might be possible to do this immediately
     after the prvSleep() calls. */
  __enable_irq();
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
  SYSCLKConfig_STOP();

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
 * @brief  Start the RTOS tick interrupt timer with the expected idle tick time.
 * 			configured in FreeRTOSConfig.h
 * @param[in]  xExpectedIdleTime -> Time interval to wake-up the microcontroller.
 * @retval none.
 *
 */
void prvSetWakeTimeInterrupt(uint32_t timeoutValue) {
  HAL_LPTIM_TimeOut_Start_IT(&hlptim1, configTIMER_MAX_PERIOD, timeoutValue);  // Start the LPTIM1 timer to generate an interrupt after sleepInterval value
}

/**
 * @brief  Convert a desired time in miliseconds to timer timeout value.
 * @param[in]  timeValue_ms -> Time in miliseconds to convert in ticks period
 * @retval Timer timeout register value.
 */
uint32_t convertTimeToTicks(uint32_t timeValue_ms) {
  float timerCompareValue = timeValue_ms / lptimTickPeriodValue;  // Determine how many ticks to reach the sleepInterval
  uint32_t timerCompareValueInt = roundf(timerCompareValue);      // Calculate the integar part of the timer register
  return timerCompareValueInt;
}

/**
 * @brief  Convert a timeout value to miliseconds.
 * @param[in]  timeoutValue -> Timeout register value.
 * @retval Equivalent time value in millisseconds.
 */
uint32_t convertTicksToTime(uint32_t timeoutValue) {
  float timeValueMilliseconds = (float)(timeoutValue * lptimTickPeriodValue);
  uint32_t timeValueIntegerMilliseconds = roundf(timeValueMilliseconds);
  return timeValueIntegerMilliseconds;
}