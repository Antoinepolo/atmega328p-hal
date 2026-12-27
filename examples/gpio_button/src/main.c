/**
 * @file main.c
 * @brief Lights an LED on PB0 while a button on PD2 is pressed.
 *
 * The button uses the internal pull-up, so PD2 reads 1 when released and 0
 * when pressed.
 *
 * Wiring
 * - PB0 (pin 14) -> 330 ohm resistor -> LED anode, LED cathode -> GND
 * - PD2 (pin 4) -> push button -> GND
 * - Optional hardware debounce with a 100 nF capacitor between PD2 and GND
 */

#include <avr/io.h>

#include "gpio.h"

int main(void) {
    gpio_set_output(&PORTB, PB0);
    gpio_set_input_pullup(&PORTD, PD2);

    while (1) {
        bool pressed = !gpio_read(&PORTD, PD2);
        gpio_write(&PORTB, PB0, pressed);
    }
}
