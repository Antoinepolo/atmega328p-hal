/**
 * @file adc.c
 * @brief Implementation of the ADC driver, see adc.h for the API.
 *
 * @copyright MIT License, see the LICENSE file.
 */

#include "adc.h"

#include <avr/io.h>

#ifndef F_CPU
#error "F_CPU must be defined by the compiler, for example -DF_CPU=16000000UL"
#endif

/*
 * ADC clock prescaler, chosen at compile time.
 *
 * The ADC needs a clock below 200 kHz for its full 10-bit accuracy. The
 * smallest divider that keeps F_CPU / divider under that limit is selected,
 * which gives the fastest accurate conversions (128 at 16 MHz, so 125 kHz).
 * ADC_PRESCALER holds the value of the ADPS2 to ADPS0 bits of ADCSRA.
 */
#define ADC_MAX_CLOCK 200000UL

#if (F_CPU / 2) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b001
#elif (F_CPU / 4) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b010
#elif (F_CPU / 8) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b011
#elif (F_CPU / 16) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b100
#elif (F_CPU / 32) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b101
#elif (F_CPU / 64) <= ADC_MAX_CLOCK
#define ADC_PRESCALER 0b110
#else
#define ADC_PRESCALER 0b111
#endif

void adc_init(void) {
    /*
     * ADMUX
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  REFS1   REFS0   ADLAR   -       MUX3    MUX2    MUX1    MUX0
     * AVCC as reference (REFS1:0 = 01), result right-adjusted, ADC0 selected.
     */
    ADMUX = (ADC_REF_AVCC << REFS0);

    /*
     * ADCSRA
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  ADEN    ADSC    ADATE   ADIF    ADIE    ADPS2   ADPS1   ADPS0
     * ADC enabled with the prescaler above. ADIF is written to 1 to clear an
     * old flag, the interrupt and the automatic trigger stay off.
     */
    ADCSRA = (1 << ADEN) | (1 << ADIF) | (ADC_PRESCALER << ADPS0);
}

void adc_pin_enable(uint8_t pin) {
    /*
     * DIDR0
     *  bit 7   bit 6   bit 5   bit 4   bit 3   bit 2   bit 1   bit 0
     *  -       -       ADC5D   ADC4D   ADC3D   ADC2D   ADC1D   ADC0D
     * Only ADC0 to ADC5 have a digital input to turn off.
     */
    if (pin > ADC5_PIN) {
        return;
    }
    DIDR0 |= (1 << pin);
}

void adc_pin_disable(uint8_t pin) {
    if (pin > ADC5_PIN) {
        return;
    }
    DIDR0 &= ~(1 << pin);
}

bool adc_pin_select(uint8_t source) {
    /* Values 9 to 13 are reserved, and MUX3:0 only has 4 bits. */
    if (source > ADC_GND || (source > ADC8_TEMPERATURE && source < ADC_1V1)) {
        return false;
    }

    /* Replaces MUX3:0 in a single write, without touching the reference and the alignment. */
    ADMUX = (ADMUX & 0xF0) | source;
    return true;
}

void adc_set_reference(adc_reference_t reference) {
    /* Replaces REFS1:0 in a single write, without touching the alignment and the input. */
    ADMUX = (ADMUX & 0x3F) | ((uint8_t)reference << REFS0);

    /* The first conversion after a change of reference is inaccurate, so it is discarded. */
    (void)adc_convert();
}

uint16_t adc_convert(void) {
    /* ADSC = 1 starts the conversion, the hardware clears it when the result is ready. */
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) {
    }

    /*
     * The 16-bit ADC register makes the compiler read ADCL before ADCH, as
     * required by the datasheet, so both halves come from the same conversion.
     */
    return ADC;
}

uint16_t adc_convert_average(uint8_t samples) {
    if (samples == 0) {
        samples = 1;
    }

    /* 255 * 1023 does not fit in 16 bits, so the sum needs 32 bits. */
    uint32_t sum = 0;
    for (uint8_t i = 0; i < samples; i++) {
        sum += adc_convert();
    }

    /* Adding half of the divisor before dividing rounds instead of truncating. */
    return (uint16_t)((sum + samples / 2) / samples);
}

uint16_t adc_to_millivolts(uint16_t raw, uint16_t vref_mv) {
    /*
     * Vin = ADC * Vref / 1024. The product needs 32 bits (1023 * 5000 does
     * not fit in 16), and dividing by 1024 is a shift by 10.
     */
    return (uint16_t)(((uint32_t)raw * vref_mv) >> 10);
}
