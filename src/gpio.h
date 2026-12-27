/**
 * @file gpio.h
 * @brief Zero-overhead GPIO functions for the ATmega328P.
 *
 * Every function in this module is `static inline` and lives in this header,
 * so there is no gpio.c. When the port and the pin are compile-time constants
 * and optimisation is enabled (-Os, the PlatformIO default), each call compiles
 * to the same instructions as a direct register access, usually a single
 * `sbi` or `cbi`.
 *
 * A pin is identified by its PORTx register and its bit number, for example
 * `gpio_set_high(&PORTB, PB5)`. The matching DDRx and PINx registers are found
 * from PORTx, because the three registers of a port follow each other in the
 * I/O space (PINx, then DDRx, then PORTx).
 *
 * @copyright MIT License, see the LICENSE file.
 */

#ifndef ATMEGA328P_HAL_GPIO_H
#define ATMEGA328P_HAL_GPIO_H

#include <avr/io.h>
#include <stdbool.h>
#include <stdint.h>

#if !defined(__AVR_ATmega328P__)
#error "atmega328p-hal only supports the ATmega328P"
#endif

/** @brief DDRx register of a port, one address below PORTx. */
#define GPIO_DDR(port) (*((port) - 1))

/** @brief PINx register of a port, two addresses below PORTx. */
#define GPIO_PIN(port) (*((port) - 2))

/**
 * @brief Configures a pin as an output.
 *
 * The output level is not changed. Call gpio_set_high() or gpio_set_low()
 * before this function to choose the level the pin starts with.
 *
 * @param port PORTx register of the pin (&PORTB, &PORTC or &PORTD).
 * @param pin  Bit number of the pin (PB0 to PB7, PC0 to PC6, PD0 to PD7).
 */
static inline void gpio_set_output(volatile uint8_t *port, uint8_t pin) {
    GPIO_DDR(port) |= (1 << pin);
}

/**
 * @brief Configures a pin as a floating input, without pull-up.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 */
static inline void gpio_set_input(volatile uint8_t *port, uint8_t pin) {
    GPIO_DDR(port) &= ~(1 << pin);
    *port &= ~(1 << pin);
}

/**
 * @brief Configures a pin as an input with the internal pull-up enabled.
 *
 * The pin reads 1 when nothing drives it, which suits a button wired
 * between the pin and GND.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 */
static inline void gpio_set_input_pullup(volatile uint8_t *port, uint8_t pin) {
    GPIO_DDR(port) &= ~(1 << pin);
    *port |= (1 << pin);
}

/**
 * @brief Drives an output pin high.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 */
static inline void gpio_set_high(volatile uint8_t *port, uint8_t pin) {
    *port |= (1 << pin);
}

/**
 * @brief Drives an output pin low.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 */
static inline void gpio_set_low(volatile uint8_t *port, uint8_t pin) {
    *port &= ~(1 << pin);
}

/**
 * @brief Drives an output pin to the given level.
 *
 * @param port  PORTx register of the pin.
 * @param pin   Bit number of the pin.
 * @param level true for high, false for low.
 */
static inline void gpio_write(volatile uint8_t *port, uint8_t pin, bool level) {
    if (level) {
        gpio_set_high(port, pin);
    } else {
        gpio_set_low(port, pin);
    }
}

/**
 * @brief Inverts the level of an output pin.
 *
 * Writing a 1 to a bit of PINx toggles the matching bit of PORTx in hardware.
 * The register is written with `=` and not `|=`, because a read-modify-write
 * would also write back a 1 for every pin that currently reads high, and
 * toggle those pins as well.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 */
static inline void gpio_toggle(volatile uint8_t *port, uint8_t pin) {
    GPIO_PIN(port) = (1 << pin);
}

/**
 * @brief Reads the level of a pin.
 *
 * Works for inputs and outputs, since PINx always reflects the real level
 * present on the pin.
 *
 * @param port PORTx register of the pin.
 * @param pin  Bit number of the pin.
 * @return true if the pin is high, false if it is low.
 */
static inline bool gpio_read(volatile uint8_t *port, uint8_t pin) {
    return (GPIO_PIN(port) & (1 << pin)) != 0;
}

#endif /* ATMEGA328P_HAL_GPIO_H */
