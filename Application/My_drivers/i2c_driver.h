#ifndef I2C_DRIVER_H
#define I2C_DRIVER_H

#include "stm32l4xx.h"
#include "driver_status.h"

#include <stdbool.h>
#include <stdint.h>

/* Project configuration: PCLK1 = 32 MHz, I2C1 bus ˜ 100 kHz. */
#define I2C1_TIMING_100KHZ_32MHZ   0x00B17CB4UL
#define I2C_TIMEOUT_FOREVER        UINT32_MAX
#define I2C_MAX_TRANSFER_SIZE      255U

typedef enum
{
    I2C_ERROR_NONE = 0U,
    I2C_ERROR_NACK,
    I2C_ERROR_BUS,
    I2C_ERROR_ARBITRATION_LOST,
    I2C_ERROR_OVERRUN,
    I2C_ERROR_TIMEOUT
} i2c_error_t;

/* PB6 = SCL and PB7 = SDA must already be configured as AF4 open-drain. */
drv_status_t i2c1_init(void);

bool i2c1_is_busy(void);

/* All addresses passed to this driver are normal, unshifted 7-bit addresses. */
drv_status_t i2c1_probe(uint8_t address_7bit,
                        uint32_t timeout_ms);

drv_status_t i2c1_write(uint8_t address_7bit,
                        const uint8_t *data,
                        uint16_t length,
                        uint32_t timeout_ms);

drv_status_t i2c1_read(uint8_t address_7bit,
                       uint8_t *data,
                       uint16_t length,
                       uint32_t timeout_ms);

/* Write followed by a repeated START and a read. */
drv_status_t i2c1_write_read(uint8_t address_7bit,
                             const uint8_t *write_data,
                             uint16_t write_length,
                             uint8_t *read_data,
                             uint16_t read_length,
                             uint32_t timeout_ms);

i2c_error_t i2c1_get_last_error(void);
void i2c1_clear_last_error(void);

#endif /* I2C_DRIVER_H */