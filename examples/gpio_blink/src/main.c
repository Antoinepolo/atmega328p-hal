/**
 * @file main.c
 * @brief Blinks an LED on PB0 every 500 ms.
 *
 * Wiring
 * - PB0 (pin 14) -> 330 ohm resistor -> LED anode, LED cathode -> GND
 */

#include <avr/io.h>
#include <util/delay.h>

#include "gpio.h"

int main(void) {
    gpio_set_output(&PORTB, PB0);

    while (1) {
        gpio_toggle(&PORTB, PB0);
        _delay_ms(500);
    }
}
