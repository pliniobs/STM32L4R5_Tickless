/**
 * @file driver_gpio.h
 * @brief Abstraction driver for GPIOs.
 *
 * This module provides a simplified interface for configuring and
 * manipulating GPIOs using the STM32Cube HAL.
 *
 * @author Plinio Barbosa da Silva
 * @date 04/08/2026
 */
#ifndef DRIVER_GPIO_H
#define DRIVER_GPIO_H

#include <stdint.h>

#include "stm32l4xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Configures the direction of a GPIO pin.
 *
 * Configures the specified GPIO pin as a digital output.
 *
 * The GPIO peripheral clock associated with the selected port must
 * be enabled before calling this function.
 *
 * @param[in] gpioPort Pointer to the GPIO peripheral instance.
 *                  Examples: GPIOA, GPIOB, GPIOC.
 * @param[in] gpioPinNumber Specifies the GPIO pin number to be configured.
 *                     This parameter can be any value in range 0 -> 15.
 *
 * @note Output pins are configured as push-pull outputs with low speed
 *       and no pull resistor enabled.
 *
 *
 * @remarks MISRA Compliance:
 * - The caller shall ensure that gpioPort is a valid pointer to a GPIO
 *   peripheral instance.
 * - The caller shall provide a valid gpioPinNumber value supported by the
 *   target device.
 * - The GPIO peripheral clock shall be enabled before invoking this
 *   function.
 * - This function accesses hardware registers through STM32Cube HAL
 *   services and therefore produces side effects on the target hardware.
 * - No runtime parameter validation is performed. Input parameter
 *   verification is the responsibility of the caller.
 *
 * @warning Any previous configuration of the selected pin is overwritten.
 */
void gpioSetPinModeInput(GPIO_TypeDef* gpioPort,
                         uint8_t gpioPinNumber);

/**
 * @brief Configures the direction of a GPIO pin.
 *
 * Configures the specified GPIO pin as a digital input.
 *
 * The GPIO peripheral clock associated with the selected port must
 * be enabled before calling this function.
 *
 * @param[in] gpioPort Pointer to the GPIO peripheral instance.
 *                  Examples: GPIOA, GPIOB, GPIOC.
 * @param[in] gpioPinNumber Specifies the GPIO pin number to be configured.
 *                     This parameter can be any value in range 0 -> 15.
 *
 * @note Input pins are configured with no pull resistor enabled.
 *
 *
 * @remarks MISRA Compliance:
 * - The caller shall ensure that gpioPort is a valid pointer to a GPIO
 *   peripheral instance.
 * - The caller shall provide a valid gpioPinNumber value supported by the
 *   target device.
 * - The GPIO peripheral clock shall be enabled before invoking this
 *   function.
 * - This function accesses hardware registers through STM32Cube HAL
 *   services and therefore produces side effects on the target hardware.
 * - No runtime parameter validation is performed. Input parameter
 *   verification is the responsibility of the caller.
 *
 * @warning Any previous configuration of the selected pin is overwritten.
 */
void gpioSetPinModeOutput(GPIO_TypeDef* gpioPort,
                          uint8_t gpioPinNumber);

/**
 * @brief Reads the logical state of a GPIO pin.
 *
 * Returns the current logic level present on the specified GPIO pin.
 *
 * @param[in] GPIOx Pointer to the GPIO peripheral instance.
 * @param[in] gpioPinNumber Specifies the GPIO pin number to be configured.
 *                     This parameter can be any value in range 0 -> 15.
 *
 * @retval 0 The pin is at a low logic level.
 * @retval 1 The pin is at a high logic level.
 *
 * @note The return value is compatible with uint8_t-based application logic.
 *
 * @remarks MISRA Compliance:
 * - The caller shall ensure that GPIOx is a valid pointer.
 * - The caller shall ensure that GPIO_Pin identifies a valid GPIO pin.
 * - This function performs a direct hardware read operation through
 *   STM32Cube HAL services.
 * - The returned value reflects the instantaneous state of the input
 *   signal and may change asynchronously due to external events.
 * - No runtime parameter validation is performed.
 */
uint8_t gpioReadPin(GPIO_TypeDef* GPIOx, uint16_t gpioPinNumber);

/**
 * @brief Writes a logical value to a GPIO pin.
 *
 * Sets or clears the specified GPIO output pin according to the
 * value provided.
 *
 * @param[in] GPIOx Pointer to the GPIO peripheral instance.
 * @param[in] gpioPinNumber Specifies the GPIO pin number to be configured.
 *                     This parameter can be any value in range 0 -> 15.
 * @param[in] gpioValue Logical value to be written:
 *                  - 0: Sets the pin to a low logic level.
 *                  - Non-zero: Sets the pin to a high logic level.
 *
 * @note The pin should be configured as an output before calling
 *       this function.
 *
 * @remarks MISRA Compliance:
 * - The caller shall ensure that GPIOx is a valid pointer.
 * - The caller shall ensure that GPIO_Pin identifies a valid GPIO pin.
 * - Any non-zero value supplied through the value parameter is treated
 *   as a logical HIGH level.
 * - This function modifies hardware registers via STM32Cube HAL and
 *   therefore has hardware side effects.
 * - No runtime parameter validation is performed.
 * - The caller is responsible for ensuring correct synchronization if
 *   the same GPIO resource is accessed from multiple execution contexts
 *   (tasks, interrupts, or threads).
 *
 * @warning Writing to a pin not configured as an output may lead to
 *          unexpected system behavior.
 */
void gpioWritePin(GPIO_TypeDef* GPIOx,
                  uint16_t gpioPinNumber,
                  uint8_t gpioValue);

#ifdef __cplusplus
}
#endif

#endif /* APP_H */
