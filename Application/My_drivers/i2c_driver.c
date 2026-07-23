#include "i2c_driver.h"
#include "timebase.h"

#include <stddef.h>

static bool g_i2c1_initialized = false;
static volatile i2c_error_t g_i2c1_last_error = I2C_ERROR_NONE;

static bool timeout_expired(uint32_t start_ms, uint32_t timeout_ms)
{
    if (timeout_ms == I2C_TIMEOUT_FOREVER)
    {
        return false;
    }

    return ((uint32_t)(timebase_millis() - start_ms) >= timeout_ms);
}

static void i2c1_enable_clock_and_reset(void)
{
    /* I2C1SEL = 00: use PCLK1 as the I2C1 kernel clock. */
    RCC->CCIPR &= ~RCC_CCIPR_I2C1SEL_Msk;

    RCC->APB1ENR1 |= RCC_APB1ENR1_I2C1EN;
    (void)RCC->APB1ENR1;

    RCC->APB1RSTR1 |= RCC_APB1RSTR1_I2C1RST;
    RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_I2C1RST;
}

static void i2c1_clear_flags(void) // CF : clear flag
{
    I2C1->ICR = I2C_ICR_NACKCF |
                I2C_ICR_STOPCF |
                I2C_ICR_BERRCF |
                I2C_ICR_ARLOCF |
                I2C_ICR_OVRCF  |
                I2C_ICR_TIMOUTCF;
}

static void i2c1_abort(void)
{
    if (((I2C1->ISR & I2C_ISR_BUSY) != 0U) &&
        ((I2C1->ISR & I2C_ISR_STOPF) == 0U))
    {
        I2C1->CR2 |= I2C_CR2_STOP;
    }

    i2c1_clear_flags();
}

static drv_status_t i2c1_check_error(void)
{
    uint32_t isr = I2C1->ISR;
    uint32_t clear = 0U;

    if ((isr & I2C_ISR_NACKF) != 0U)
    {
        g_i2c1_last_error = I2C_ERROR_NACK;
        clear = I2C_ICR_NACKCF;
    }
    else if ((isr & I2C_ISR_BERR) != 0U)
    {
        g_i2c1_last_error = I2C_ERROR_BUS;
        clear = I2C_ICR_BERRCF;
    }
    else if ((isr & I2C_ISR_ARLO) != 0U)
    {
        g_i2c1_last_error = I2C_ERROR_ARBITRATION_LOST;
        clear = I2C_ICR_ARLOCF;
    }
    else if ((isr & I2C_ISR_OVR) != 0U)
    {
        g_i2c1_last_error = I2C_ERROR_OVERRUN;
        clear = I2C_ICR_OVRCF;
    }
    else if ((isr & I2C_ISR_TIMEOUT) != 0U)
    {
        g_i2c1_last_error = I2C_ERROR_TIMEOUT;
        clear = I2C_ICR_TIMOUTCF;
    }
    else
    {
        return DRV_OK;
    }

    if ((isr & I2C_ISR_STOPF) != 0U)
    {
        clear |= I2C_ICR_STOPCF;
    }

    I2C1->ICR = clear;
    return DRV_ERROR;
}

static drv_status_t i2c1_wait_flag(uint32_t flag,
                                   uint32_t start_ms,
                                   uint32_t timeout_ms)
{
    drv_status_t status;

    while ((I2C1->ISR & flag) == 0U)
    {
        status = i2c1_check_error();

        if (status != DRV_OK)
        {
            i2c1_abort();
            return status;
        }

        if (timeout_expired(start_ms, timeout_ms))
        {
            g_i2c1_last_error = I2C_ERROR_TIMEOUT;
            i2c1_abort();
            return DRV_ERROR_TIMEOUT;
        }
    }

    return DRV_OK;
}

static drv_status_t i2c1_wait_bus_free(uint32_t start_ms,
                                       uint32_t timeout_ms)
{
    while ((I2C1->ISR & I2C_ISR_BUSY) != 0U)
    {
        if (timeout_expired(start_ms, timeout_ms))
        {
            g_i2c1_last_error = I2C_ERROR_TIMEOUT;
            return DRV_ERROR_TIMEOUT;
        }
    }

    return DRV_OK;
}

static uint32_t i2c1_cr2_value(uint8_t address_7bit,
                               uint16_t length,
                               bool read,
                               bool autoend)
{
    uint32_t value;

    value = (((uint32_t)address_7bit << 1U) & I2C_CR2_SADD_Msk); // the slave address
    value |= ((uint32_t)length << I2C_CR2_NBYTES_Pos); // number of bytes

    if (read)
    {
        value |= I2C_CR2_RD_WRN;
    }

    if (autoend)
    {
        value |= I2C_CR2_AUTOEND; // autoend, set one if want to put stop bit automatically after each NBYTES read or write.
    }

    return value;
}

static void i2c1_start(uint8_t address_7bit, // sets the CR2 register
                       uint16_t length,
                       bool read,
                       bool autoend)
{
    I2C1->CR2 = i2c1_cr2_value(address_7bit,
                               length,
                               read,
                               autoend) |
                I2C_CR2_START;
}

static drv_status_t i2c1_write_bytes(const uint8_t *data,
                                     uint16_t length,
                                     uint32_t start_ms,
                                     uint32_t timeout_ms)
{
    uint16_t i;
    drv_status_t status;

    for (i = 0U; i < length; i++)
    {
        status = i2c1_wait_flag(I2C_ISR_TXIS,
                                start_ms,
                                timeout_ms);

        if (status != DRV_OK)
        {
            return status;
        }

        I2C1->TXDR = data[i];
    }

    return DRV_OK;
}

static drv_status_t i2c1_read_bytes(uint8_t *data,
                                    uint16_t length,
                                    uint32_t start_ms,
                                    uint32_t timeout_ms)
{
    uint16_t i;
    drv_status_t status;

    for (i = 0U; i < length; i++)
    {
        status = i2c1_wait_flag(I2C_ISR_RXNE,
                                start_ms,
                                timeout_ms);

        if (status != DRV_OK)
        {
            return status;
        }

        data[i] = (uint8_t)I2C1->RXDR;
    }

    return DRV_OK;
}

static drv_status_t i2c1_finish(uint32_t start_ms, // waits to see the stop bit on the data bus, which will be detected as a flag stopF
                                uint32_t timeout_ms)
{
    drv_status_t status;

    status = i2c1_wait_flag(I2C_ISR_STOPF,
                            start_ms,
                            timeout_ms);

    if (status == DRV_OK)
    {
        I2C1->ICR = I2C_ICR_STOPCF; // clearing the flag stopf
    }

    return status;
}

static bool i2c1_parameters_valid(uint8_t address_7bit,
                                  const void *data,
                                  uint16_t length)
{
    return g_i2c1_initialized &&
           (address_7bit <= 0x7FU) &&
           (data != NULL) &&
           (length > 0U) &&
           (length <= I2C_MAX_TRANSFER_SIZE);
}

drv_status_t i2c1_init(void)
{
    i2c1_enable_clock_and_reset();

    I2C1->CR1 = 0U;   /* PE disabled while configuring. */
    I2C1->CR2 = 0U;
    I2C1->OAR1 = 0U;
    I2C1->OAR2 = 0U;
    I2C1->TIMINGR = I2C1_TIMING_100KHZ_32MHZ;
    I2C1->TIMEOUTR = 0U;

    /* ANFOFF = 0 enables the analog filter; DNF = 0 disables digital filter. */
    i2c1_clear_flags();
    I2C1->CR1 |= I2C_CR1_PE;

    if ((I2C1->CR1 & I2C_CR1_PE) == 0U)
    {
        return DRV_ERROR;
    }

    g_i2c1_last_error = I2C_ERROR_NONE;
    g_i2c1_initialized = true;

    return DRV_OK;
}

bool i2c1_is_busy(void)
{
    return ((I2C1->ISR & I2C_ISR_BUSY) != 0U);
}

drv_status_t i2c1_probe(uint8_t address_7bit,
                        uint32_t timeout_ms)
{
    uint32_t start_ms;
    drv_status_t status;

    if (!g_i2c1_initialized || (address_7bit > 0x7FU))
    {
        return DRV_ERROR_PARAM;
    }

    start_ms = timebase_millis();
    g_i2c1_last_error = I2C_ERROR_NONE;

    status = i2c1_wait_bus_free(start_ms, timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    i2c1_clear_flags();
    i2c1_start(address_7bit, 0U, false, true);

    return i2c1_finish(start_ms, timeout_ms);
}

drv_status_t i2c1_write(uint8_t address_7bit,
                        const uint8_t *data,
                        uint16_t length,
                        uint32_t timeout_ms)
{
    uint32_t start_ms;
    drv_status_t status;

    if (!i2c1_parameters_valid(address_7bit, data, length))
    {
        return DRV_ERROR_PARAM;
    }

    start_ms = timebase_millis();
    g_i2c1_last_error = I2C_ERROR_NONE;

    status = i2c1_wait_bus_free(start_ms, timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    i2c1_clear_flags();
    i2c1_start(address_7bit, length, false, true);

    status = i2c1_write_bytes(data, length, start_ms, timeout_ms);

    return (status == DRV_OK) ?
           i2c1_finish(start_ms, timeout_ms) : status;
}

drv_status_t i2c1_read(uint8_t address_7bit,
                       uint8_t *data,
                       uint16_t length,
                       uint32_t timeout_ms)
{
    uint32_t start_ms;
    drv_status_t status;

    if (!i2c1_parameters_valid(address_7bit, data, length))
    {
        return DRV_ERROR_PARAM;
    }

    start_ms = timebase_millis();
    g_i2c1_last_error = I2C_ERROR_NONE;

    status = i2c1_wait_bus_free(start_ms, timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    i2c1_clear_flags();
    i2c1_start(address_7bit, length, true, true);

    status = i2c1_read_bytes(data, length, start_ms, timeout_ms);

    return (status == DRV_OK) ?
           i2c1_finish(start_ms, timeout_ms) : status;
}

drv_status_t i2c1_write_read(uint8_t address_7bit,
                             const uint8_t *write_data,
                             uint16_t write_length,
                             uint8_t *read_data,
                             uint16_t read_length,
                             uint32_t timeout_ms)
{
    uint32_t start_ms;
    drv_status_t status;

    if (!i2c1_parameters_valid(address_7bit,
                               write_data,
                               write_length) ||
        (read_data == NULL) ||
        (read_length == 0U) ||
        (read_length > I2C_MAX_TRANSFER_SIZE))
    {
        return DRV_ERROR_PARAM;
    }

    start_ms = timebase_millis();
    g_i2c1_last_error = I2C_ERROR_NONE;

    status = i2c1_wait_bus_free(start_ms, timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    i2c1_clear_flags();

    /* Write phase without AUTOEND, so TC allows a repeated START. */
    i2c1_start(address_7bit, write_length, false, false);
    status = i2c1_write_bytes(write_data,
                              write_length,
                              start_ms,
                              timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    status = i2c1_wait_flag(I2C_ISR_TC, start_ms, timeout_ms);

    if (status != DRV_OK)
    {
        return status;
    }

    /* Repeated START, read phase, then automatic STOP. */
    i2c1_start(address_7bit, read_length, true, true);
    status = i2c1_read_bytes(read_data,
                             read_length,
                             start_ms,
                             timeout_ms);

    return (status == DRV_OK) ?
           i2c1_finish(start_ms, timeout_ms) : status;
}

i2c_error_t i2c1_get_last_error(void)
{
    return g_i2c1_last_error;
}

void i2c1_clear_last_error(void)
{
    g_i2c1_last_error = I2C_ERROR_NONE;
}