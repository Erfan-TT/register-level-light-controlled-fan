#include "spi_driver.h"
#include "timebase.h"

#include <stdbool.h>
#include <stddef.h>

#define SPI_DUMMY_BYTE 0xFFU

static bool g_spi1_initialized = false;

static bool spi_timeout_expired(uint32_t start_ms, uint32_t timeout_ms)
{
    if (timeout_ms == SPI_TIMEOUT_FOREVER)
    {
        return false;
    }

    return ((uint32_t)(timebase_millis() - start_ms) >= timeout_ms);
}

static void spi1_enable_clock_and_reset(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SPI1EN;
    (void)RCC->APB2ENR;

    RCC->APB2RSTR |= RCC_APB2RSTR_SPI1RST; // reseting the peripheral
    RCC->APB2RSTR &= ~RCC_APB2RSTR_SPI1RST; // clearing the reset bit
}

static void spi1_clear_overrun(void)
{
    volatile uint8_t received_data;
    volatile uint32_t status;

    if ((SPI1->SR & SPI_SR_OVR) != 0U)
    {
        /* OVR is cleared by reading DR and then reading SR. */
        received_data = *(__IO uint8_t *)&SPI1->DR;
        status = SPI1->SR;

        (void)received_data;
        (void)status;
    }
}

drv_status_t spi1_init(void)
{
    spi1_enable_clock_and_reset();

    /* Keep SPI disabled while CR1, CR2 and BR are configured. */
    SPI1->CR1 = 0U;
    SPI1->CR2 = 0U;

    /*
     * CR1:
     *
     * MSTR = 1: controller/master mode
     * BR   = 000: PCLK2 divided by 2
     * CPOL = 0 and CPHA = 0: SPI mode 0 which is clock polarity low, idle low, and clock phase zero, means sample at first edge ( rising edge here)
     * SSM  = 1: NSS is managed by software, software system manage
     * SSI  = 1: internal NSS stays high, preventing mode fault
     * LSBFIRST = 0: MSB is transmitted first
     * RXONLY/BIDIMODE/CRCEN = 0: full duplex, two lines, no CRC
     */
    SPI1->CR1 = SPI_CR1_MSTR |
                SPI_CR1_SSM  |
                SPI_CR1_SSI;

    /*
     * CR2:
     *
     * DS = 0111: 8-bit data frames
     * FRXTH = 1: RXNE becomes set when at least one byte is available
     * Interrupts and DMA are not used by this project.
     * Hardware NSS output and NSS pulse mode remain disabled because
     * the flash CS pin is controlled as an ordinary GPIO.
     */
    SPI1->CR2 = (7UL << SPI_CR2_DS_Pos) |
                SPI_CR2_FRXTH;

    /* CRC is disabled, but keep the reset-compatible polynomial value. */
    SPI1->CRCPR = 7U;

    spi1_clear_overrun();

    SPI1->CR1 |= SPI_CR1_SPE;
    g_spi1_initialized = true;

    return DRV_OK;
}

drv_status_t spi1_transfer(const uint8_t *tx_data,
                           uint8_t *rx_data,
                           uint16_t length,
                           uint32_t timeout_ms)
{
    uint32_t start_ms;
    uint16_t index;
    uint8_t transmitted_byte;
    uint8_t received_byte;

    if (!g_spi1_initialized)
    {
        return DRV_ERROR;
    }

    if ((length > 0U) && (tx_data == NULL) && (rx_data == NULL))
    {
        return DRV_ERROR_PARAM;
    }

    if (length == 0U)
    {
        return DRV_OK;
    }

    spi1_clear_overrun();
    start_ms = timebase_millis();

    for (index = 0U; index < length; index++)
    {
        transmitted_byte =
            (tx_data != NULL) ? tx_data[index] : SPI_DUMMY_BYTE;

        /* Wait until the transmit FIFO can accept one byte. */
        while ((SPI1->SR & SPI_SR_TXE) == 0U)
        {
            if (spi_timeout_expired(start_ms, timeout_ms))
            {
                return DRV_ERROR_TIMEOUT;
            }
        }

        /*
         * Use an 8-bit access because SPI1 is configured for 8-bit frames.
         * Writing DR starts clocking this byte on MOSI/SCK.
         */
        *(__IO uint8_t *)&SPI1->DR = transmitted_byte;

        /* Every transmitted byte simultaneously receives one byte. */
        while ((SPI1->SR & SPI_SR_RXNE) == 0U)
        {
            if (spi_timeout_expired(start_ms, timeout_ms))
            {
                spi1_clear_overrun();
                return DRV_ERROR_TIMEOUT;
            }
        }

        received_byte = *(__IO uint8_t *)&SPI1->DR;

        if (rx_data != NULL)
        {
            rx_data[index] = received_byte;
        }
    }

    /* Wait until the final bit has physically left the SCK/MOSI pins. */
    while ((SPI1->SR & SPI_SR_BSY) != 0U)
    {
        if (spi_timeout_expired(start_ms, timeout_ms))
        {
            return DRV_ERROR_TIMEOUT;
        }
    }

    return DRV_OK;
}

drv_status_t spi1_write(const uint8_t *data,
                        uint16_t length,
                        uint32_t timeout_ms)
{
    if ((data == NULL) && (length != 0U))
    {
        return DRV_ERROR_PARAM;
    }

    return spi1_transfer(data, NULL, length, timeout_ms);
}

drv_status_t spi1_read(uint8_t *data,
                       uint16_t length,
                       uint32_t timeout_ms)
{
    if ((data == NULL) && (length != 0U))
    {
        return DRV_ERROR_PARAM;
    }

    return spi1_transfer(NULL, data, length, timeout_ms);
}