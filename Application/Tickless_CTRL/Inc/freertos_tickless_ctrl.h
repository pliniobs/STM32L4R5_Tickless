/*
 * NODE_ULP_Control.h
 *
 *  Created on: Jul 27, 2026
 *      Author: pliniobs
 */

#ifndef INC_NODE_ULP_CONTROL_H_
#define INC_NODE_ULP_CONTROL_H_

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "main.h"
#include "task.h"

const uint32_t kRTOSTickTimerFrequency_HZ = 32768U;                                                                              // LPTIM timer clock frequency [in Hz]
const uint16_t kRTOSTickTimerPrescaller = 32U;                                                                                   // LPTIM timer clock prescaler
const uint16_t kRTOSTickTimerPeriod = 0xFFFF;                                                                                    // LPTIM Timer maximum timeout period
const float kRTOSTickTimerTickValue_ms = (float)1.0 / (float)(kRTOSTickTimerFrequency_HZ / kRTOSTickTimerPrescaller) * 1000.0f;  // LPTIM timer maximum timeout period [in ms]

#define OS_TICK_TIMER_FREQUENCY_HZ 32768U                                                                           // The frequency of the timer used for the OS tick interrupt (HSE = 32768 kHz)
#define OS_TICK_TIMER_PRESCALER 32U                                                                                 // The prescaler value for the timer used for the OS tick interrupt
#define OS_TICK_TIMER_PERIOD (uint32_t)(OS_TICK_TIMER_FREQUENCY_HZ / OS_TICK_TIMER_PRESCALER / configTICK_RATE_HZ)  // The period value for the timer used for the OS tick interrupt
#define OS_TICK_MAX_PERIOD 0xFFFF                                                                                   // The maximum period value for the timer used for the OS tick interrupt

/**
 * @brief Calculate the LPTIM timeout value to reach the expected idle time.
 *
 * @param xExpectedIdleTime Time in miliseconds used to calculate the timeout value.
 * @retval Value of LPTIM timeout register.
 */
uint32_t prvTickTimerCalculatePeriod(TickType_t xExpectedIdleTime);

/**
 * @brief  Stop the RTOS tick interrupt timer.
 * @param  none.
 * @retval none.
 *
 */
void prvStopTickInterruptTimer(void);

/**
 * @brief  Start the RTOS tick interrupt timer with the default configTICK_RATE_HZ
 * 			configured in FreeRTOSConfig.h
 * @param  none.
 * @retval none.
 *
 */
void prvStartTickInterruptTimer(void);

/**
 * @brief  Start the RTOS tick interrupt timer with the expected idle tick time.
 * 			configured in FreeRTOSConfig.h
 * @param  xExpectedIdleTime -> Time interval to wake-up the microcontroller.
 * @retval none.
 *
 */
void prvSetWakeTimeInterrupt(TickType_t xExpectedIdleTime);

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
uint32_t ulGetExternalTime(void);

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
void prvEnterSleepMode(void);

#endif /* INC_NODE_ULP_CONTROL_H_ */
