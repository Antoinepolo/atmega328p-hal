/**
 * @file exti.h
 * @brief Zero-overhead configuration of the external interrupts of the ATmega328P.
 *
 * Two kinds of external interrupts are available.
 *
 * - **INT0 and INT1** are tied to PD2 (pin 4) and PD3 (pin 5). Each one has
 *   its own interrupt vector and can trigger on a low level, any change, a
 *   falling edge or a rising edge.
 * - **Pin change interrupts (PCINT)** exist on almost every pin, but they
 *   trigger on any change only and are grouped by port. All the enabled pins
 *   of a port share a single interrupt vector, so the interrupt routine has to
 *   read the pins to find out which one changed.
 *
 * | Port  | Interrupt vector | Pins          |
 * |-------|------------------|---------------|
 * | PORTB | `PCINT0_vect`    | PB0 to PB7    |
 * | PORTC | `PCINT1_vect`    | PC0 to PC6    |
 * | PORTD | `PCINT2_vect`    | PD0 to PD7    |
 *
 * This module only configures the hardware. The interrupt routine is written
 * in the application with the ISR() macro, for example `ISR(INT0_vect)`, so
 * that no time is lost calling a function through a pointer.
 *
 * Every function is `static inline`. With constant arguments, each call
 * compiles to the same instructions as a direct register access.
 *
 * The pins must also be configured as inputs, for example with
 * gpio_set_input_pullup(), and global interrupts enabled with sei().
 *
 * @copyright MIT License, see the LICENSE file.
 */

#ifndef ATMEGA328P_HAL_EXTI_H
#define ATMEGA328P_HAL_EXTI_H

#include <avr/io.h>
#include <stdint.h>

#if !defined(__AVR_ATmega328P__)
#error "atmega328p-hal only supports the ATmega328P"
#endif

/** @brief External interrupt line. */
typedef enum {
    EXTI_INT0 = 0, /**< INT0 on PD2 (pin 4), vector `INT0_vect`. */
    EXTI_INT1 = 1  /**< INT1 on PD3 (pin 5), vector `INT1_vect`. */
} exti_line_t;

/**
 * @brief Event that triggers INT0 or INT1.
 *
 * The values match the two ISCn1 and ISCn0 bits of EICRA.
 */
typedef enum {
    EXTI_LOW_LEVEL = 0,  /**< 00, repeatedly while the pin is low. */
    EXTI_ANY_CHANGE = 1, /**< 01, on every change of the pin. */
    EXTI_FALLING = 2,    /**< 10, when the pin goes from high to low. */
    EXTI_RISING = 3      /**< 11, when the pin goes from low to high. */
} exti_sense_t;

/* ------------------------------------------------------------------------- */
/* INT0 and INT1                                                              */
/* ------------------------------------------------------------------------- */

/**
 * @brief Configures INT0 or INT1 and enables it.
 *
 * The interrupt is disabled while its trigger is changed, and its pending
 * flag is cleared before it is enabled again. A change of configuration
 * cannot cause a false interrupt that way.
 *
 * @param line  EXTI_INT0 or EXTI_INT1.
 * @param sense Event that triggers the interrupt.
 */
static inline void exti_init(exti_line_t line, exti_sense_t sense) {
    /* EIMSK, INT0 is bit 0 and INT1 is bit 1. */
    EIMSK &= ~(1 << line);

    /*
     * EICRA
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  -       -       -       -       ISC11   ISC10   ISC01   ISC00
     * Each line uses 2 bits, at position 0 for INT0 and 2 for INT1. The two
     * bits are cleared first, then the new value is written.
     */
    EICRA = (EICRA & ~(0b11 << (2 * line))) | (sense << (2 * line));

    /* EIFR, a pending flag is cleared by writing a 1 to it. */
    EIFR = (1 << line);

    EIMSK |= (1 << line);
}

/**
 * @brief Enables INT0 or INT1, with the trigger set by exti_init().
 *
 * @param line EXTI_INT0 or EXTI_INT1.
 */
static inline void exti_enable(exti_line_t line) {
    EIMSK |= (1 << line);
}

/**
 * @brief Disables INT0 or INT1. Its configuration is kept.
 *
 * @param line EXTI_INT0 or EXTI_INT1.
 */
static inline void exti_disable(exti_line_t line) {
    EIMSK &= ~(1 << line);
}

/**
 * @brief Clears the pending flag of INT0 or INT1.
 *
 * Useful before enabling the interrupt again, to forget an event that
 * happened while it was disabled.
 *
 * @param line EXTI_INT0 or EXTI_INT1.
 */
static inline void exti_clear_flag(exti_line_t line) {
    /* Written with = and not |=, writing a 1 clears the flag and a 0 has no effect. */
    EIFR = (1 << line);
}

/* ------------------------------------------------------------------------- */
/* Pin change interrupts                                                      */
/* ------------------------------------------------------------------------- */

/**
 * @brief Group of pin change interrupts of a port.
 *
 * @param port PORTx register (&PORTB, &PORTC or &PORTD).
 * @return 0 for PORTB, 1 for PORTC, 2 for PORTD. This is the bit number in
 *         PCICR and PCIFR.
 */
static inline uint8_t exti_pcint_group(volatile uint8_t *port) {
    if (port == &PORTB) {
        return 0;
    }
    if (port == &PORTC) {
        return 1;
    }
    return 2;
}

/**
 * @brief PCMSKx register of a port, which selects the pins of the group.
 *
 * @param port PORTx register (&PORTB, &PORTC or &PORTD).
 * @return &PCMSK0 for PORTB, &PCMSK1 for PORTC, &PCMSK2 for PORTD.
 */
static inline volatile uint8_t *exti_pcint_mask(volatile uint8_t *port) {
    if (port == &PORTB) {
        return &PCMSK0;
    }
    if (port == &PORTC) {
        return &PCMSK1;
    }
    return &PCMSK2;
}

/**
 * @brief Enables the pin change interrupt of a pin.
 *
 * The interrupt vector depends on the port, see the table at the top of
 * this file.
 *
 * @param port PORTx register of the pin (&PORTB, &PORTC or &PORTD).
 * @param pin  Bit number of the pin.
 */
static inline void exti_pcint_enable(volatile uint8_t *port, uint8_t pin) {
    uint8_t group = exti_pcint_group(port);

    *exti_pcint_mask(port) |= (1 << pin);

    /* Clears an old pending flag of the group, then enables the group. */
    PCIFR = (1 << group);
    PCICR |= (1 << group);
}

/**
 * @brief Disables the pin change interrupt of a pin.
 *
 * The whole group is disabled when no pin of the port is left enabled.
 *
 * @param port PORTx register of the pin (&PORTB, &PORTC or &PORTD).
 * @param pin  Bit number of the pin.
 */
static inline void exti_pcint_disable(volatile uint8_t *port, uint8_t pin) {
    volatile uint8_t *mask = exti_pcint_mask(port);

    *mask &= ~(1 << pin);

    if (*mask == 0) {
        PCICR &= ~(1 << exti_pcint_group(port));
    }
}

/**
 * @brief Clears the pending flag of the pin change group of a port.
 *
 * @param port PORTx register (&PORTB, &PORTC or &PORTD).
 */
static inline void exti_pcint_clear_flag(volatile uint8_t *port) {
    PCIFR = (1 << exti_pcint_group(port));
}

#endif /* ATMEGA328P_HAL_EXTI_H */
