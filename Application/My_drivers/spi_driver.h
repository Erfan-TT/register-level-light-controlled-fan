#ifndef SPI_DRIVER_H
#define SPI_DRIVER_H

#include "stm32l4xx.h"
#include "driver_status.h"

#include <stdint.h>

/*
 * SPI1 configuration used by this project:
 *
 *     Controller/master mode
 *     Full-duplex, two-line operation
 *     8-bit data frames
 *     SPI mode 0: CPOL = 0, CPHA = 0
 *     MSB first
 *     Software-controlled chip select
 *     PCLK2 / 2
 *
 * With PCLK2 = 32 MHz, the SPI clock is 16 MHz.
 * PB3/PB4/PB5 and the flash CS pin are configured in board_gpio.c.
 */
#define SPI1_CLOCK_FREQUENCY_HZ 16000000UL
#define SPI_TIMEOUT_FOREVER     UINT32_MAX

/* Configure and enable SPI1 with the fixed project settings above. */
drv_status_t spi1_init(void);

/*
 * Perform a full-duplex SPI transfer.
 *
 * For every transmitted byte, one byte is also received:
 *
 * - tx_data may be NULL to transmit 0xFF dummy bytes.
 * - rx_data may be NULL when received bytes should be discarded.
 * - At least one of tx_data or rx_data must be non-NULL when length > 0.
 *
 * Chip select is not controlled by this function.
 */
drv_status_t spi1_transfer(const uint8_t *tx_data,
                           uint8_t *rx_data,
                           uint16_t length,
                           uint32_t timeout_ms);

/* Transmit bytes and discard the simultaneously received bytes. */
drv_status_t spi1_write(const uint8_t *data,
                        uint16_t length,
                        uint32_t timeout_ms);

/* Receive bytes while transmitting 0xFF dummy bytes to generate the clock. */
drv_status_t spi1_read(uint8_t *data,
                       uint16_t length,
                       uint32_t timeout_ms);

#endif /* SPI_DRIVER_H */