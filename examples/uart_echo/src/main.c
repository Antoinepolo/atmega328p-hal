/**
 * @file main.c
 * @brief Sends back every byte received on the UART, at 9600 bauds.
 *
 * Open a serial monitor at 9600 bauds (8N1) and type something, each
 * character comes back. Reception errors are reported in the monitor.
 *
 * Wiring with a USB-serial adapter (5 V logic)
 * - Adapter TX -> PD0 / RXD (pin 2)
 * - Adapter RX -> PD1 / TXD (pin 3)
 * - Adapter GND -> GND
 */

#include <avr/interrupt.h>
#include <avr/io.h>

#include "uart.h"

int main(void) {
    uart_init(9600, 0);
    sei();

    uart_send_string("atmega328p-hal UART echo\r\n");

    while (1) {
        if (uart_read_count() > 0) {
            uart_send_byte(uart_read());
        }

        if (uart_get_errors() != 0) {
            uart_send_string("\r\n[reception error]\r\n");
        }
    }
}
