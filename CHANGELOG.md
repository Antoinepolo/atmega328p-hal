# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project follows [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added

- `gpio` module with zero-overhead inline functions (output, input, pull-up,
  write, toggle, read).
- `uart` module with an interrupt-driven, lock-free reception buffer, polled
  transmission, rounded baud rate and error reporting (`uart_get_errors`).
- `gpio_blink`, `gpio_button` and `uart_echo` examples.
- Project skeleton (PlatformIO library manifest, Doxygen configuration,
  clang-format style, MIT license).
