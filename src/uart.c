/**
 * @file uart.c
 * @brief Implementation of the UART driver, see uart.h for the API.
 *
 * @copyright MIT License, see the LICENSE file.
 */

#include "uart.h"

#include <stddef.h>

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

#ifndef F_CPU
#error "F_CPU must be defined by the compiler, for example -DF_CPU=16000000UL"
#endif

#if (UART_RX_BUFFER_SIZE < 2) || (UART_RX_BUFFER_SIZE > 128) ||                                    \
    ((UART_RX_BUFFER_SIZE & (UART_RX_BUFFER_SIZE - 1)) != 0)
#error "UART_RX_BUFFER_SIZE must be a power of two between 2 and 128"
#endif

/* Keeps an index inside the buffer, faster than a modulo because the size is a power of two. */
#define RX_MASK (UART_RX_BUFFER_SIZE - 1)

/*
 * Ring buffer with free-running 8-bit counters.
 *
 * rx_head is written only by the interrupt, rx_tail only by the main program.
 * Each one is a single byte, so it is always read and written in one
 * instruction and no cli()/sei() is needed. The number of waiting bytes is
 * rx_head - rx_tail, which stays correct when the counters wrap from 255 to 0.
 */
static volatile uint8_t rx_buffer[UART_RX_BUFFER_SIZE];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
static volatile uint8_t rx_errors;

ISR(USART_RX_vect) {
    /* UCSR0A must be read before UDR0, reading UDR0 clears the error flags. */
    uint8_t status = UCSR0A;
    uint8_t data = UDR0;

    if (status & (1 << FE0)) {
        rx_errors |= UART_ERROR_FRAME;
        return;
    }

    /* DOR0 means an earlier byte was lost. The current one is still valid. */
    if (status & (1 << DOR0)) {
        rx_errors |= UART_ERROR_OVERRUN;
    }

    uint8_t head = rx_head;

    /* Buffer full, the new byte is dropped instead of overwriting unread data. */
    if ((uint8_t)(head - rx_tail) >= UART_RX_BUFFER_SIZE) {
        rx_errors |= UART_ERROR_BUFFER_FULL;
        return;
    }

    rx_buffer[head & RX_MASK] = data;
    rx_head = head + 1;
}

bool uart_init(uint32_t baud, uint8_t high_speed) {
    uint8_t divider = (high_speed != 0) ? 8 : 16;

    /*
     * Rejects impossible speeds. F_CPU / 8 is a constant computed by the compiler,
     * and it also guarantees that divider * baud below cannot overflow 32 bits.
     */
    if (baud == 0 || baud > F_CPU / 8) {
        return false;
    }

    /*
     * UBRR = F_CPU / (divider * baud) - 1, rounded to the nearest integer.
     * Adding half of the denominator before dividing rounds instead of truncating.
     * Example at 16 MHz and 9600 bauds: 104.17 rounds to 104, so UBRR = 103.
     */
    uint32_t denominator = (uint32_t)divider * baud;
    uint32_t ubrr = (F_CPU + denominator / 2) / denominator;

    /* UBRR is a 12-bit register, so ubrr - 1 must fit between 0 and 4095. */
    if (ubrr == 0 || ubrr > 4096) {
        return false;
    }
    ubrr -= 1;

    /* Disables the UART and its interrupt while it is being reconfigured. */
    UCSR0B = 0;

    UBRR0H = (uint8_t)(ubrr >> 8);
    UBRR0L = (uint8_t)ubrr;

    /*
     * UCSR0A
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  RXC0    TXC0    UDRE0   FE0     DOR0    UPE0    U2X0    MPCM0
     * Only U2X0 (double speed) is set, the other bits are status flags.
     */
    UCSR0A = (high_speed != 0) ? (1 << U2X0) : 0;

    /*
     * UCSR0C
     *  bit 7    bit 6    bit 5   bit 4   bit 3   bit 2    bit 1    bit 0
     *  UMSEL01  UMSEL00  UPM01   UPM00   USBS0   UCSZ01   UCSZ00   UCPOL0
     * Asynchronous mode, no parity, 1 stop bit, 8 data bits (UCSZ01 and UCSZ00).
     */
    UCSR0C = (1 << UCSZ01) | (1 << UCSZ00);

    /* The reception interrupt is off, so the buffer can be reset safely. */
    rx_head = 0;
    rx_tail = 0;
    rx_errors = 0;

    /*
     * UCSR0B
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  RXCIE0  TXCIE0  UDRIE0  RXEN0   TXEN0   UCSZ02  RXB80   TXB80
     * Receiver, transmitter and reception interrupt enabled.
     */
    UCSR0B = (1 << RXEN0) | (1 << TXEN0) | (1 << RXCIE0);

    return true;
}

void uart_send_byte(uint8_t c) {
    /* UDRE0 = 1 when the transmit register can take a new byte. */
    while (!(UCSR0A & (1 << UDRE0))) {
    }
    UDR0 = c;
}

void uart_send_array(const uint8_t *c, uint16_t len) {
    if (c == NULL) {
        return;
    }
    while (len--) {
        uart_send_byte(*c++);
    }
}

void uart_send_string(const char *c) {
    if (c == NULL) {
        return;
    }
    while (*c != '\0') {
        uart_send_byte((uint8_t)*c++);
    }
}

uint16_t uart_read_count(void) {
    return (uint8_t)(rx_head - rx_tail);
}

uint8_t uart_read(void) {
    uint8_t tail = rx_tail;

    if (rx_head == tail) {
        return 0;
    }

    /* The byte is copied before moving rx_tail, so the interrupt cannot overwrite it. */
    uint8_t data = rx_buffer[tail & RX_MASK];
    rx_tail = tail + 1;

    return data;
}

uint8_t uart_get_errors(void) {
    uint8_t errors;

    /*
     * Reading and clearing must not be split by the interrupt, otherwise an
     * error set in between would be lost. ATOMIC_RESTORESTATE puts the
     * interrupt flag back as it was, instead of always enabling it like sei().
     */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        errors = rx_errors;
        rx_errors = 0;
    }

    return errors;
}
