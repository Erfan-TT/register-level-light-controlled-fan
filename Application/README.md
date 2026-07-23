# Application — register-level STM32 firmware

All the code written for this project (the CubeMX/Keil `Core/` and `Drivers/CMSIS/` folders are vendor-generated). Everything here talks to the hardware **directly through registers**; CMSIS is used only for device definitions.

## Layering

```
main.c                        super-loop + state machine (IDLE / ON / OFF / READOUT)
  └─ My_devices/              device layers, built on the generic bus drivers
       ADS1115  (I2C)   flash_log (SPI, W25Q32)
  └─ My_drivers/              generic register-level peripheral drivers
       clock  timebase  gpio  uart  i2c  spi  timers
  └─ Board/                   pin assignment for this board
```

Interrupts only *buffer* data and raise flags; the super-loop does the work. Each init returns a typed `drv_status_t`, so clock/bus/parameter failures are distinguishable.

## `My_drivers/` — generic peripheral drivers

| File | Peripheral / job |
|------|------------------|
| `clock_driver` | MSI @ 32 MHz disciplined by the 32.768 kHz LSE (MSI-PLL); bus prescalers |
| `timebase` | SysTick 1 ms tick used by all bus timeouts |
| `gpio_driver` | Generic pin init (mode, AF, speed, pull, safe ordering) |
| `uart_driver` | USART1 (FPGA, 8E1) + USART2 (terminal, 8N1); IRQ RX into a ring buffer, polled TX |
| `i2c_driver` | I2C1 (STM32L4 v2): TIMINGR, CR2-driven transfers, repeated-START read |
| `spi_driver` | SPI1 full-duplex mode 0 @ 16 MHz; software chip-select |
| `timers_driver` | TIM1 → 20 kHz motor PWM; TIM2 → 100 ms sample tick |
| `driver_status` | Shared `drv_status_t` return codes |

## `My_devices/` — device layers

| File | Device |
|------|--------|
| `ADS1115` | 16-bit ADC over I2C: config, raw/mV/12-bit reads (photoresistor) |
| `flash_log` | W25Q32 SPI NOR: low-level commands + a buffered, CRC-checked ring log |

## `Board/`

| File | Job |
|------|-----|
| `board_gpio` | Applies the project pin assignment (PWM, UARTs, SPI, I2C, flash CS) |
| `board_pins` | Pin/port definitions |

## Top-level files

| File | Job |
|------|-----|
| `main.c` | Init sequence, the super-loop, the state machine, terminal commands |
| `stm32l4xx_it.c` | Interrupt vectors → call into the driver handlers (USART RX, TIM2) |
| `system_stm32l4xx.c` | CMSIS system startup (kept minimal) |

See the [root README](../README.md) for the system overview, wiring, and results.
