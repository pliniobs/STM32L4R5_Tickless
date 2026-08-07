/*
 * NODE_ULP_Control.h
 *
 *  Created on: Jul 27, 2026
 *      Author: pliniobs
 */

#ifndef FREERTOS_ULP_CTRL_H_
#define FREERTOS_ULP_CTRL_H_

#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "main.h"
#include "task.h"

/**
 * @brief Input clock frequency supplied to the LPTIM peripheral.
 *
 * Defines the clock frequency, in Hertz, used as the reference for all
 * timeout and period calculations performed by the tickless idle
 * implementation.
 *
 * The configured value shall match the effective clock frequency
 * delivered to the LPTIM peripheral after clock source selection.
 *
 * @note Current implementation assumes LSE clock source operation.
 *
 * @remarks MISRA Compliance:
 * - Value shall be greater than zero.
 * - Value shall accurately reflect the hardware clock configuration.
 * - Incorrect values will result in timing inaccuracies throughout
 *   the tickless idle operation.
 * - Intended for compile-time configuration only.
 */
#define configTIMER_INPUT_FREQUENCY (32768U)

/**
 * @brief LPTIM clock prescaler factor.
 *
 * Defines the division factor applied to the timer input clock before
 * incrementing the LPTIM counter.
 *
 * This value directly affects timer resolution and maximum timeout
 * duration.
 *
 * @remarks MISRA Compliance:
 * - Value shall match the effective LPTIM peripheral configuration.
 * - Value shall be greater than zero.
 * - Changes require validation of all timeout calculations.
 * - Intended for compile-time configuration only.
 */
#define configTIMER_PRESCALLER (1U)

/**
 * @brief Maximum reload value supported by the LPTIM peripheral.
 *
 * Defines the maximum period register value that can be programmed in
 * the timer hardware.
 *
 * This value is used to prevent timeout calculations from exceeding the
 * hardware capabilities of the target device.
 *
 * @remarks MISRA Compliance:
 * - Value shall match the target hardware specification.
 * - The configured value shall not exceed the timer register width.
 * - Intended for compile-time configuration only.
 */
#define configTIMER_MAX_PERIOD (0xFFFFU)

/**
 * @brief Safety margin applied to the maximum LPTIM reload value.
 *
 * Reserves a small number of timer counts below the maximum value
 * supported by the LPTIM peripheral.
 *
 * This margin prevents edge conditions that could lead to timer
 * overflow, reload value saturation, or loss of time accuracy when
 * calculating the remaining sleep time after wake-up from STOP mode.
 *
 * @note The configured margin reduces the maximum achievable timeout
 *       period by a small amount in exchange for improved robustness.
 *
 * @remarks MISRA Compliance:
 * - The value shall be greater than zero.
 * - The value shall be significantly smaller than
 *   configTIMER_MAX_PERIOD.
 * - Modifications require verification of timeout calculations and
 *   low-power timing accuracy.
 * - Intended for compile-time configuration only.
 */
#define configTIMER_RELOAD_SAFETY_MARGIN (10U)

/**
 * @brief Stops the RTOS tick timer.
 *
 * Disables the LPTIM timeout mechanism responsible for generating the
 * FreeRTOS system tick interrupt.
 *
 * @retval None.
 *
 * @remarks MISRA Compliance:
 * - Produces side effects on hardware registers.
 * - The caller shall ensure that stopping the timer will not compromise
 *   system timing requirements.
 * - No status verification is performed after stopping the timer.
 */
void prvStopTickInterruptTimer(void);

/**
 * @brief Programs the next wake-up interrupt.
 *
 * Configures the low-power timer timeout period used to wake the MCU
 * from low-power operation.
 *
 * @param[in] timeoutValue
 *            Timer reload value used to generate the wake-up event.
 *
 * @retval None.
 *
 * @remarks MISRA Compliance:
 * - The caller shall provide a timeoutValue within the supported timer
 *   range.
 * - This function accesses hardware registers through STM32 HAL services.
 * - No runtime parameter validation is performed.
 *
 * @warning Invalid timeout values may prevent expected wake-up behavior.
 */
void prvSetWakeTimeInterrupt(uint32_t timeoutValue);

/**
 * @brief Returns the current LPTIM counter value.
 *
 * Reads the current counter value of the low-power timer used by the
 * tickless idle mechanism.
 *
 * @retval uint32_t Current LPTIM counter value.
 *
 * @remarks MISRA Compliance:
 * - Accesses hardware registers through STM32 HAL services.
 * - Returned value may change asynchronously due to timer operation.
 * - No synchronization mechanism is applied.
 */
uint32_t ulGetExternalTime(void);

/**
 * @brief Places the microcontroller into STOP1 low-power mode.
 *
 * Suspends the HAL time base, clears pending wake-up conditions and
 * enters STOP1 mode using a Wait-For-Interrupt instruction.
 *
 * After wake-up, the system clock is restored and the HAL tick is resumed.
 *
 * @retval None.
 *
 * @note Wake-up may occur due to LPTIM interrupts or any other enabled
 *       interrupt source.
 *
 * @remarks MISRA Compliance:
 * - Produces side effects on power-management hardware registers.
 * - The system clock is reconfigured after wake-up.
 * - The caller shall ensure that entering STOP mode is safe for the
 *   current application state.
 * - No verification of wake-up source is performed.
 *
 * @warning Peripheral states may require reinitialization after wake-up.
 */
void prvEnterSleepMode(void);

#endif /* INC_NODE_ULP_CONTROL_H_ */
