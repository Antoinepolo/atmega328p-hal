/**
 * @file main.c
 * @brief Toggles an LED on PB0 each time a button on PD2 (INT0) is pressed.
 *
 * The button uses the internal pull-up, so pressing it pulls PD2 low and the
 * interrupt triggers on the falling edge. The main loop does nothing, all the
 * work is done in the interrupt.
 *
 * Wiring
 * - PB0 (pin 14) -> 330 ohm resistor -> LED anode, LED cathode -> GND
 * - PD2 / INT0 (pin 4) -> push button -> GND
 * - 100 nF capacitor between PD2 and GND for hardware debouncing
 */

#include <avr/interrupt.h>
#include <avr/io.h>

#include "exti.h"
#include "gpio.h"

ISR(INT0_vect) {
    gpio_toggle(&PORTB, PB0);
}

int main(void) {
    gpio_set_output(&PORTB, PB0);
    gpio_set_input_pullup(&PORTD, PD2);

    exti_init(EXTI_INT0, EXTI_FALLING);
    sei();

    while (1) {
    }
}
