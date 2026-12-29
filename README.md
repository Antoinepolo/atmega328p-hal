# atmega328p-hal

![Language](docs/badges/language.svg)
![Architecture](docs/badges/arch.svg)
![MCU](docs/badges/mcu.svg)
![Type](docs/badges/type.svg)
![PlatformIO](docs/badges/platformio.svg)
![Version](docs/badges/version.svg)
![License](docs/badges/license.svg)

A lightweight, register-level hardware abstraction layer for the **ATmega328P**, written in plain C.

The goal is simple. Get readable, reusable functions for the peripherals of the chip, without paying
for them in speed or memory like the Arduino core does. Every module stays close to the datasheet,
so the code is easy to follow next to it.

## Features

- **Zero overhead where it matters.** GPIO functions are `static inline`. With constant arguments,
  each call compiles to the exact same instruction as a direct register access.
- **No Arduino core.** Only `avr-libc` and the hardware registers.
- **One module per peripheral.** Include only what you need, unused code is removed at link time.
- **Documented API.** Every public function is documented with Doxygen comments in its header.
- **Tested on real hardware.** Each example runs on a bare ATmega328P on a breadboard.

## Modules

| Module | Header | Description | Status |
|---|---|---|---|
| GPIO | `gpio.h` | Pin direction, pull-up, write, toggle, read | ✅ Available |
| UART | `uart.h` | Serial communication with interrupt-driven RX buffer | ✅ Available |
| ADC | `adc.h` | 10-bit analog readings, reference selection, millivolt conversion | ✅ Available |
| External interrupts | `exti.h` | INT0, INT1 and pin change interrupts | ✅ Available |
| Timers | `timer0.h`, `timer1.h`, `timer2.h` | Periodic interrupts and PWM | 🚧 Planned |
| TWI (I²C) | `twi.h` | I²C master | 🚧 Planned |
| SPI | `spi.h` | SPI master | 🚧 Planned |
| EEPROM | `eeprom.h` | Non-volatile storage | 🚧 Planned |
| Watchdog | `wdt.h` | Automatic reset on program hang | 🚧 Planned |

## Quick start

```c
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
```

A pin is always given as its `PORTx` register and its bit number. The matching `DDRx` and `PINx`
registers are found automatically.

## Zero overhead, checked

Both functions below compile to the same machine code with `avr-gcc -Os`.

```c
void with_registers(void) {
    DDRB |= (1 << PB5);
    PORTB |= (1 << PB5);
}

void with_hal(void) {
    gpio_set_output(&PORTB, PB5);
    gpio_set_high(&PORTB, PB5);
}
```

```
sbi 0x04, 5    ; DDRB
sbi 0x05, 5    ; PORTB
ret
```

You can check it on your own build with `avr-objdump -d .pio/build/uno/firmware.elf`.

## Installation

### With PlatformIO

Add the repository to `lib_deps` in your `platformio.ini`.

```ini
[env:uno]
platform = atmelavr
board = uno
board_build.f_cpu = 16000000UL
lib_deps = https://github.com/Antoinepolo/atmega328p-hal.git
```

### Without PlatformIO

Copy the files of the `src/` folder into your project and add it to the include path. `F_CPU` must
be defined by the compiler (`-DF_CPU=16000000UL`).

## Hardware

The library is developed on a bare ATmega328P on a breadboard, without the Arduino bootloader.
**Typical setup**

- 16 MHz crystal with two 22 pF capacitors on XTAL1 and XTAL2 (pins 9 and 10)
- Low fuse set to `0xFF` (external crystal)
- 100 nF decoupling capacitors close to VCC and AVCC
- 10 kΩ pull-up resistor on RESET (pin 1)

It also runs on an Arduino Uno, which uses the same chip at the same frequency.

### Programming over ISP with a PICkit 5

| PICkit 5 (AVR mode) | ATmega328P |
|---|---|
| 2 VTG | 7 VCC |
| 3 GND | 8 GND |
| 4 MISO | 18 PB4 |
| 5 SCK | 19 PB5 |
| 6 RESET | 1 RESET |
| 7 MOSI | 17 PB3 |

```ini
board_upload.maximum_size = 32768
upload_protocol = custom
upload_command = avrdude -c pickit5_isp -p m328p -x vtarg=5.0 -U flash:w:$SOURCE:i
```

`-x vtarg=5.0` powers the chip from the PICkit. Remove it if the board has its own supply.

## Examples

Each folder of `examples/` is a complete PlatformIO project linked to the library.

| Example | Description |
|---|---|
| `gpio_blink` | Blinks an LED on PB0 |
| `gpio_button` | Lights an LED on PB0 while a button on PD2 is pressed |
| `uart_echo` | Sends back every byte received on the UART at 9600 bauds |
| `exti_int0` | Toggles an LED on PB0 each time a button on PD2 (INT0) is pressed |
| `adc_read` | Reads a potentiometer on ADC5 and sends the value on the UART |
| `exti_pcint` | Two buttons on PC0 and PC1 switch an LED on and off with a pin change interrupt |

```bash
cd examples/gpio_blink
pio run                  # build
pio run -t upload        # build and flash
```

## Documentation

The API is documented in the headers. To generate the HTML documentation with
[Doxygen](https://www.doxygen.nl), run from the repository root:

```bash
doxygen docs/Doxyfile
```

Then open `docs/html/index.html`.

## Project structure

```
atmega328p-hal/
├── src/                 # Library source (one header, and one .c if needed, per module)
├── examples/            # One PlatformIO project per example
├── docs/                # Doxygen configuration and generated documentation
├── library.json         # PlatformIO library manifest
├── platformio.ini       # Development environment used to build an example from the root
├── .clang-format        # Code style
├── CHANGELOG.md
└── LICENSE
```

## Roadmap

- [x] GPIO
- [x] UART
- [x] ADC
- [x] External interrupts
- [ ] Timers and PWM
- [ ] TWI (I²C), SPI
- [ ] EEPROM, watchdog, sleep modes

## License

Released under the [MIT License](LICENSE).

## Author

**Antoine Polo** · [antoinepolo.be](https://antoinepolo.be) · [GitHub](https://github.com/Antoinepolo)
