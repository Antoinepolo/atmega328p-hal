/**
 * @file uart.h
 * @brief Interrupt-driven UART driver (USART0) for the ATmega328P.
 *
 * Reception runs in the background. An interrupt stores every incoming byte
 * in a ring buffer, so no byte is lost while the main program is busy.
 * Transmission is blocking and polls the UDRE0 flag, which lets the hardware
 * send frames back to back and keeps working when interrupts are disabled.
 *
 * The frame format is fixed to 8 data bits, no parity and 1 stop bit (8N1).
 * The pins are PD0 (RXD, pin 2) and PD1 (TXD, pin 3).
 *
 * Global interrupts must be enabled with sei() after uart_init(), otherwise
 * nothing is received.
 *
 * @copyright MIT License, see the LICENSE file.
 */

#ifndef ATMEGA328P_HAL_UART_H
#define ATMEGA328P_HAL_UART_H

#include <stdbool.h>
#include <stdint.h>

#if !defined(__AVR_ATmega328P__)
#error "atmega328p-hal only supports the ATmega328P"
#endif

/**
 * @brief Size of the reception buffer, in bytes.
 *
 * Must be a power of two between 2 and 128. Define it with the compiler
 * (for example `-DUART_RX_BUFFER_SIZE=128`) to change the default value.
 */
#ifndef UART_RX_BUFFER_SIZE
#define UART_RX_BUFFER_SIZE 64
#endif

/** @brief A byte arrived with a wrong stop bit and was discarded. */
#define UART_ERROR_FRAME (1 << 0)

/** @brief The hardware lost a byte because the interrupt was delayed too long. */
#define UART_ERROR_OVERRUN (1 << 1)

/** @brief The reception buffer was full and an incoming byte was discarded. */
#define UART_ERROR_BUFFER_FULL (1 << 2)

/**
 * @brief Initializes the UART in 8N1 mode and enables the reception interrupt.
 *
 * The baud rate register is rounded to the nearest value, which gives the
 * smallest possible speed error. At 16 MHz, 115200 bauds needs
 * `high_speed = 1` to stay within the tolerance of most receivers.
 *
 * Calling it again reconfigures the UART and empties the reception buffer.
 *
 * @param baud       Baud rate, for example 9600 or 115200.
 * @param high_speed 0 for normal speed (divider 16), any other value for
 *                   double speed (divider 8, U2X0 bit).
 * @return true on success, false if the baud rate cannot be reached with
 *         F_CPU. The UART is left disabled in that case.
 */
bool uart_init(uint32_t baud, uint8_t high_speed);

/**
 * @brief Sends one byte.
 *
 * Waits until the transmit register is free, then hands the byte over to
 * the hardware and returns while it is being sent.
 *
 * @param c Byte to send.
 */
void uart_send_byte(uint8_t c);

/**
 * @brief Sends an array of bytes.
 *
 * @param c   Bytes to send. Nothing is sent if it is NULL.
 * @param len Number of bytes to send.
 */
void uart_send_array(const uint8_t *c, uint16_t len);

/**
 * @brief Sends a character string, without its terminating '\0'.
 *
 * @param c String terminated by '\0'. Nothing is sent if it is NULL.
 */
void uart_send_string(const char *c);

/**
 * @brief Returns the number of received bytes waiting to be read.
 *
 * @return Number of bytes in the reception buffer.
 */
uint16_t uart_read_count(void);

/**
 * @brief Reads the oldest received byte and removes it from the buffer.
 *
 * @return The byte read, or 0 if the buffer is empty.
 * @note A received 0x00 byte also returns 0. Check uart_read_count() first
 *       to tell the two cases apart.
 */
uint8_t uart_read(void);

/**
 * @brief Returns the reception errors seen since the last call, then clears them.
 *
 * @return Combination of UART_ERROR_FRAME, UART_ERROR_OVERRUN and
 *         UART_ERROR_BUFFER_FULL, or 0 if everything went fine.
 */
uint8_t uart_get_errors(void);

#endif /* ATMEGA328P_HAL_UART_H */
