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

// LPTIM timer clock frequency [in Hz]
#define configTIMER_INPUT_FREQUENCY 32768U
// LPTIM timer clock prescaler
#define configTIMER_PRESCALLER 1U
// LPTIM Timer maximum timeout period
#define configTIMER_MAX_PERIOD 0xFFFF

/**
 * @brief Calculate the LPTIM timeout value to reach the expected idle time.
 *
 * @param[in] xExpectedIdleTime Time in miliseconds used to calculate the timeout value.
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
 * @brief  Start the RTOS tick interrupt timer with the expected idle tick time.
 * 			configured in FreeRTOSConfig.h
 * @param[in]  xExpectedIdleTime -> Time interval to wake-up the microcontroller.
 * @retval none.
 *
 */
void prvSetWakeTimeInterrupt(uint32_t sleepInterval);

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
