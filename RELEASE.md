## HamLab Pico WinKeyer 1.0.0 · DL2DBG

One firmware for four hardware stages, from a bare USB Pico to an Iambic paddle keyer with OLED and shaped sine sidetone.

**Hardware:** original Raspberry Pi Pico (RP2040, 2 MiB). For a first test, disconnect the radio. Hold BOOTSEL while connecting USB and copy **hamlab-pico-winkeyer-1.0.0.uf2** to **RPI-RP2**. TX starts disabled.

**First test:** open the second USB serial port, press Enter, type `cw status`, then `cw send "TEST"`. The onboard LED follows the Morse code.

- WinKey-compatible subset, manual paddle break-in and selectable DTR/RTS bridge
- Separate USB shell, protocol trace and JSON status
- Optional OLED on GP4/GP5 and local audio master with PWM carrier shutdown
- Iambic A/B, local settings, watchdog and isolated output design

**Limits:** GP16 PTT is for bridge mode. Restart after break-in depends on host software. Data-only USB loss with continuous external power and the radio-side isolator timings have not been independently verified.

[English guide](https://github.com/ukagit/pico-zephyr-winkeyer/blob/v1.0.0/README.md) · [Deutsche Anleitung](https://github.com/ukagit/pico-zephyr-winkeyer/blob/v1.0.0/README.de.md) · [License](https://github.com/ukagit/pico-zephyr-winkeyer/blob/v1.0.0/LICENSE)
