/**
 * @file main.c
 * @brief Reads a potentiometer on ADC5 and sends the value on the UART.
 *
 * Every 250 ms, the average of 16 conversions (0 to 1023) and the matching
 * voltage in millivolts are sent at 9600 bauds. Open a serial monitor and
 * turn the potentiometer.
 *
 * Wiring
 * - Potentiometer ends -> 5 V and GND, wiper -> PC5 / ADC5 (pin 28)
 * - AVCC (pin 20) -> 5 V, 100 nF capacitor between AREF (pin 21) and GND
 * - USB-serial adapter TX -> PD0 (pin 2), RX -> PD1 (pin 3), GND -> GND
 */

#include <stdlib.h>

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>

#include "adc.h"
#include "uart.h"

int main(void) {
    char text[8];

    uart_init(9600, 0);
    adc_init();
    adc_pin_enable(ADC5_PIN);
    adc_pin_select(ADC5_PIN);
    sei();

    uart_send_string("atmega328p-hal ADC read\r\n");

    while (1) {
        uint16_t raw = adc_convert_average(16);
        uint16_t mv = adc_to_millivolts(raw, 5000);

        uart_send_string("raw ");
        uart_send_string(utoa(raw, text, 10));
        uart_send_string("  ");
        uart_send_string(utoa(mv, text, 10));
        uart_send_string(" mV\r\n");

        _delay_ms(250);
    }
}
