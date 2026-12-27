/**
 * @file main.c
 * @brief Two buttons on PC0 and PC1 control an LED on PB0 with a pin change interrupt.
 *
 * Both pins belong to PORTC, so they share the vector PCINT1_vect. The
 * interrupt triggers on any change, so the routine reads the pins to know
 * which button is pressed. PC0 turns the LED on, PC1 turns it off.
 *
 * Wiring
 * - PB0 (pin 14) -> 330 ohm resistor -> LED anode, LED cathode -> GND
 * - PC0 (pin 23) -> push button -> GND
 * - PC1 (pin 24) -> push button -> GND
 * - 100 nF capacitor between each button pin and GND for hardware debouncing
 */

#include <avr/interrupt.h>
#include <avr/io.h>

#include "exti.h"
#include "gpio.h"

ISR(PCINT1_vect) {
    /* The buttons pull the pins low when pressed. */
    if (!gpio_read(&PORTC, PC0)) {
        gpio_set_high(&PORTB, PB0);
    }
    if (!gpio_read(&PORTC, PC1)) {
        gpio_set_low(&PORTB, PB0);
    }
}

int main(void) {
    gpio_set_output(&PORTB, PB0);
    gpio_set_input_pullup(&PORTC, PC0);
    gpio_set_input_pullup(&PORTC, PC1);

    exti_pcint_enable(&PORTC, PC0);
    exti_pcint_enable(&PORTC, PC1);
    sei();

    while (1) {
    }
}
