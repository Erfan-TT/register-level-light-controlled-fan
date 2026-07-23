# Light-Controlled Fan — Register-Level STM32L4 + FPGA

[![MCU](https://img.shields.io/badge/MCU-STM32L412-blue)](https://www.st.com/en/microcontrollers-microprocessors/stm32l412kb.html)
[![FPGA](https://img.shields.io/badge/FPGA-Cyclone%20IV%20EP4CE6-orange)](https://www.intel.com/content/www/us/en/products/details/fpga/cyclone/iv.html)
[![Firmware](https://img.shields.io/badge/firmware-C%20(bare--metal%2C%20register--level)-green)](Application)
[![HDL](https://img.shields.io/badge/HDL-VHDL-purple)](fpga)
[![Report](https://img.shields.io/badge/docs-report%20PDF-informational)](docs/Project_Report.pdf)
[![License](https://img.shields.io/badge/license-MIT-lightgrey)](LICENSE)

An automatic light-controlled DC fan with data logging, built **entirely at register level** — no HAL. A photoresistor is digitized by an external 16-bit ADC, the reading drives a PWM motor stage through an H-bridge, every sample is logged to external flash, and an FPGA plus a PC terminal act as command interfaces. Every STM32 peripheral (clock, GPIO, USART, SPI, I²C, timers) is configured directly through its registers using only CMSIS device definitions.

<p align="center">
  <img src="docs/images/demo.gif" alt="Fan responding to light" width="300"><br>
  <em>The fan speed automatically tracks the ambient light.</em>
</p>
<p align="center">
  <img src="docs/images/prototype.jpg" alt="Assembled prototype" width="460">
</p>

---

## Features

- **Register-level firmware** — custom drivers for RCC/clock, SysTick, GPIO, USART, SPI, I²C, and timers; CMSIS used only for device headers and Cortex-M support.
- **Analog sensing** — ADS1115 16-bit ADC over I²C reads a photoresistor divider.
- **Closed-loop actuation** — light level maps to a 20 kHz PWM duty that drives a DC motor through an L293D H-bridge on a dedicated 6 V supply.
- **Non-volatile logging** — every sample is written to an external W25Q32 SPI NOR flash with a framed, CRC-checked record format.
- **Two command interfaces** — an FPGA (four push-buttons over UART) and a PC serial terminal (text commands).
- **Custom FPGA UART transmitter** — a VHDL control-path / datapath design generating an 8E1 frame, verified in ModelSim and on a scope.
- **Full ADC error/noise analysis** — quantization, converter noise, offset, gain, INL, drift, and source loading, quantified against the datasheet.

## System architecture

| Block | Part | Interface (STM32) | Role |
|-------|------|-------------------|------|
| Microcontroller | STM32L412 | — (host) | Register-level main controller |
| Light sensor | Photoresistor + 100 kΩ divider | analog → ADS1115 AIN0 | Converts illumination to a voltage |
| ADC | ADS1115, 16-bit | I²C1 @ 100 kHz | Digitizes the sensor voltage |
| Flash | W25Q32BV, 4 MB SPI NOR | SPI1 @ 16 MHz | Stores logged samples |
| Motor driver | L293D dual H-bridge | TIM1 PWM (PA8) → enable | Power stage for the motor |
| Actuator | DC motor / fan (3–6 V) | via L293D outputs | Airflow |
| Motor supply | 4 × 1.5 V cells (6 V) | → L293D Vcc2 | Dedicated motor power |
| Command source | FPGA, Cyclone IV EP4CE6E22C8 (RZ301) | USART1 @ 115200 8E1 | Push-button commands |
| Terminal | PC serial terminal | USART2 @ 115200 8N1 | User interface / log dump |

The 32 MHz system clock comes from the internal MSI oscillator **disciplined by a 32.768 kHz LSE crystal** (MSI-PLL mode), giving crystal-grade accuracy without a fast external crystal.

<p align="center">
  <img src="docs/images/schematic.png" alt="System schematic" width="620">
</p>

## How it works

A super-loop: interrupts buffer incoming UART bytes and raise a 100 ms timer event; the main loop applies commands, then every 100 ms reads the ADC, logs it, and updates the motor.

| State | Behaviour | FPGA key | Terminal |
|-------|-----------|----------|----------|
| `IDLE` | Automatic: light above threshold → proportional PWM | KEY1 (A) | `RESET` |
| `ON` | Manual: fixed duty (default 80 %) | KEY2 (B) | `ON` |
| `OFF` | Motor off | KEY3 (C) | `OFF` |
| `READOUT` | Flush + dump flash log, then stream live samples | KEY4 (D) | `READOUT` |

**Terminal commands:** `ON`, `OFF`, `RESET`, `READOUT`, `STATUS`, `ADC`, `PWM <0-4095>`, `THRESH <0-4095>`, `HELP`.

```
> ADC
ADC=3051, V=2459        # bright room
> ADC
ADC=635, V=512          # sensor covered
> READOUT
src,seq,adc,state,crc_ok
FLASH,0,3024,IDLE,1
FLASH,1,3017,IDLE,1
...
```

<p align="center">
  <img src="docs/images/scope_frame_A.jpg" alt="UART frame on scope" width="300">
  <img src="docs/images/terminal_fpga_commands.png" alt="FPGA commands on terminal" width="240">
</p>

## Hardware & wiring

The motor is **not** driven by the MCU directly — the PWM only *enables* the L293D, which is powered from a separate 6 V pack so the motor's current and back-EMF stay off the logic supply.

| L293D pin | Connected to |
|-----------|--------------|
| 1 (EN 1,2) | PA8 / D9 (TIM1 PWM) |
| 2 (IN1) | +5 V (fixed direction) |
| 7 (IN2) | GND |
| 3, 6 (OUT1/2) | DC motor |
| 8 (Vcc2) | +6 V battery |
| 16 (Vcc1) | +5 V logic |
| 4, 5, 12, 13 | common GND (battery − too) |

The photoresistor forms a divider with a **100 kΩ** fixed resistor into ADS1115 AIN0; I²C SDA/SCL need external pull-ups (open-drain).

## Repository structure

```
Application/               register-level firmware (my code)
  Board/                   board_gpio, board_pins
  My_devices/              ADS1115, flash_log (W25Q32)
  My_drivers/              clock, gpio, uart, i2c, spi, timers, timebase, driver_status
  main.c, stm32l4xx_it.c, system_stm32l4xx.c
Core/                      CubeMX-generated headers / stubs
Drivers/CMSIS/             minimal CMSIS device + core headers (vendor)
MDK-ARM/                   Keil uVision project + startup_stm32l412xx.s
  light_controlled_fan.uvprojx
fpga/                      VHDL UART transmitter (control path + datapath)
docs/                      report + overview slides (PDF/TeX) + images
light_controlled_fan.ioc   STM32CubeMX project
```

## Building & flashing

```bash
git clone https://github.com/Erfan-TT/register-level-light-controlled-fan.git
```

- **STM32:** open `MDK-ARM/light_controlled_fan.uvprojx` in Keil MDK-ARM (µVision) and build; flash over ST-Link. The firmware uses only CMSIS device headers (bundled under `Drivers/CMSIS/`), no HAL. Target: STM32L412, 32 MHz, 1 flash wait state.
- **FPGA:** synthesize the VHDL in `fpga/` with Quartus for the Cyclone IV **EP4CE6E22C8**; pin assignment (clock PIN_23, keys PIN_88–91, reset PIN_25, TX PIN_142) follows the RZ301 board pin table.
- **Terminal:** any serial terminal at **115200 8N1** on the USART2 port.

## Results & documentation

- 📄 **Project report** — [`docs/Project_Report.pdf`](docs/Project_Report.pdf) — full design, register tables, and the ADS1115 error/noise analysis.
- 🖥️ **Slides** — [`docs/Project_Slides.pdf`](docs/Project_Slides.pdf) — a concise project-overview deck.
- Oscilloscope, terminal, and flash-dump captures in [`docs/images/`](docs/images).

**Engineering highlights:**
- Every peripheral brought up from its reference-manual register descriptions, with typed status returns and short, deterministic ISRs.
- A dedicated **ADC error budget** showing that after the 16→12-bit software rescale, quantization and noise are negligible and accuracy is set by gain error and — dominantly — the 100 kΩ divider's source loading against the ADC's ~6 MΩ input.
- A power-stage analysis of the L293D (dual supplies, Darlington drop, internal flyback diodes) and PWM-on-enable speed control.

## Datasheets & references

- [ADS1115 (Texas Instruments)](https://www.ti.com/lit/ds/symlink/ads1115.pdf)
- [L293D (Texas Instruments)](https://www.ti.com/lit/ds/symlink/l293d.pdf)
- [W25Q32 Serial NOR Flash (Winbond)](https://www.winbond.com/hq/product/code-storage-flash-memory/serial-nor-flash/)
- [STM32L412 (STMicroelectronics)](https://www.st.com/en/microcontrollers-microprocessors/stm32l412kb.html)
- [Cyclone IV FPGA (Intel/Altera)](https://www.intel.com/content/www/us/en/products/details/fpga/cyclone/iv.html)

## License

Code released under the [MIT License](LICENSE). Bundled CMSIS, startup, and linker files retain their original ST/ARM licenses. Datasheets are the property of their respective vendors and are linked, not redistributed.

## Author

**Erfan Taheri** — Electronics for Embedded Systems, Politecnico di Torino.
