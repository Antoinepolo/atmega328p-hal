/**
 * @file adc.h
 * @brief 10-bit ADC driver for the ATmega328P.
 *
 * Conversions are started by software and the result is read by polling the
 * ADSC bit. No interrupt is used, so adc_convert() keeps working when
 * interrupts are disabled.
 *
 * The clock prescaler is chosen at compile time from F_CPU, so that the ADC
 * clock stays below 200 kHz as required for full 10-bit accuracy (125 kHz at
 * 16 MHz). A conversion then takes about 104 µs.
 *
 * The analog inputs ADC0 to ADC5 are the pins PC0 to PC5 (pins 23 to 28).
 * AVCC (pin 20) must be connected to VCC, with a 100 nF capacitor between
 * AREF (pin 21) and GND.
 *
 * @copyright MIT License, see the LICENSE file.
 */

#ifndef ATMEGA328P_HAL_ADC_H
#define ATMEGA328P_HAL_ADC_H

#include <stdbool.h>
#include <stdint.h>

#if !defined(__AVR_ATmega328P__)
#error "atmega328p-hal only supports the ATmega328P"
#endif

/**
 * @brief Voltage of the active reference, in volts, used by ADC_VOLT().
 *
 * Define it with the compiler (for example `-DADC_VREF_VOLTS=3.3`) if AVCC
 * is not 5 V, or set it to 1.1 when the internal reference is used.
 */
#ifndef ADC_VREF_VOLTS
#define ADC_VREF_VOLTS 5.0
#endif

/**
 * @brief Converts a raw ADC value to volts, as a float.
 *
 * Kept for compatibility. Floating point is slow and large on an 8-bit AVR,
 * so adc_to_millivolts() is usually a better choice.
 */
#define ADC_VOLT(x) ((x) * (ADC_VREF_VOLTS / 1024.0))

/**
 * @brief Inputs of the ADC multiplexer, to use with adc_pin_select().
 *
 * The values match the MUX3 to MUX0 bits of ADMUX. ADC0 to ADC5 are the pins
 * PC0 to PC5. ADC6 and ADC7 only exist on the TQFP and QFN packages, not on
 * the DIP-28 one.
 */
enum {
    ADC0_PIN = 0,         /**< PC0, pin 23 */
    ADC1_PIN = 1,         /**< PC1, pin 24 */
    ADC2_PIN = 2,         /**< PC2, pin 25 */
    ADC3_PIN = 3,         /**< PC3, pin 26 */
    ADC4_PIN = 4,         /**< PC4, pin 27 */
    ADC5_PIN = 5,         /**< PC5, pin 28 */
    ADC6_PIN = 6,         /**< ADC6, TQFP and QFN packages only */
    ADC7_PIN = 7,         /**< ADC7, TQFP and QFN packages only */
    ADC8_TEMPERATURE = 8, /**< Internal temperature sensor, needs the 1.1 V reference */
    ADC_1V1 = 14,         /**< Internal 1.1 V bandgap voltage */
    ADC_GND = 15          /**< Ground, reads 0 */
};

/** @brief Reference voltage of the ADC, matching the REFS1 and REFS0 bits of ADMUX. */
typedef enum {
    ADC_REF_AREF = 0,        /**< 00, external voltage on the AREF pin */
    ADC_REF_AVCC = 1,        /**< 01, AVCC, with a capacitor between AREF and GND */
    ADC_REF_INTERNAL_1V1 = 3 /**< 11, internal 1.1 V reference */
} adc_reference_t;

/**
 * @brief Enables the ADC with AVCC as reference and ADC0 selected.
 *
 * The result is right-adjusted (values from 0 to 1023).
 */
void adc_init(void);

/**
 * @brief Disables the digital input buffer of an analog pin.
 *
 * The ADC works without it, but an analog voltage on a digital input wastes
 * current, especially when it sits around VCC / 2. The pin then always reads
 * 0 in PINC.
 *
 * @param pin ADC0_PIN to ADC5_PIN. Other values are ignored, ADC6 and ADC7
 *            have no digital input.
 */
void adc_pin_enable(uint8_t pin);

/**
 * @brief Enables again the digital input buffer of a pin.
 *
 * @param pin ADC0_PIN to ADC5_PIN. Other values are ignored.
 */
void adc_pin_disable(uint8_t pin);

/**
 * @brief Selects the input measured by the next conversions.
 *
 * After switching to ADC_1V1 or ADC8_TEMPERATURE, the first conversion can
 * be inaccurate and should be discarded.
 *
 * @param source One of ADC0_PIN to ADC7_PIN, ADC8_TEMPERATURE, ADC_1V1 or ADC_GND.
 * @return true on success, false if the value is not a valid input. The
 *         selection is left unchanged in that case.
 */
bool adc_pin_select(uint8_t source);

/**
 * @brief Selects the reference voltage of the ADC.
 *
 * The first conversion after a change of reference is inaccurate, so this
 * function runs one and discards it.
 *
 * @warning Never select ADC_REF_AVCC or ADC_REF_INTERNAL_1V1 while an external
 *          voltage is applied to the AREF pin, this shorts the internal
 *          reference to it.
 *
 * @param reference ADC_REF_AREF, ADC_REF_AVCC or ADC_REF_INTERNAL_1V1.
 */
void adc_set_reference(adc_reference_t reference);

/**
 * @brief Runs one conversion on the selected input and returns the result.
 *
 * Blocks for the duration of the conversion, about 104 µs at 16 MHz.
 *
 * @return Value between 0 and 1023, equal to Vin * 1024 / Vref.
 */
uint16_t adc_convert(void);

/**
 * @brief Runs several conversions and returns their rounded average.
 *
 * Averaging reduces the noise of the measurement. Blocks for samples times
 * the duration of one conversion, about 1.7 ms for 16 samples at 16 MHz.
 *
 * @param samples Number of conversions, from 1 to 255. 0 is treated as 1.
 * @return Average value between 0 and 1023.
 */
uint16_t adc_convert_average(uint8_t samples);

/**
 * @brief Converts a raw ADC value to millivolts with integer arithmetic only.
 *
 * @param raw     Value returned by adc_convert().
 * @param vref_mv Reference voltage in millivolts, for example 5000 or 1100.
 * @return Measured voltage in millivolts.
 */
uint16_t adc_to_millivolts(uint16_t raw, uint16_t vref_mv);

#endif /* ATMEGA328P_HAL_ADC_H */
