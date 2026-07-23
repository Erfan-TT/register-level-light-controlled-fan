#include "clock_driver.h"
#include "stm32l4xx.h"


/*
 * These are boot-time loop limits, not calibrated time delays.
 *
 * The timebase does not exist yet, so clock initialization cannot use
 * delay_ms() or a millisecond timeout.
 *
 * LSE normally takes much longer to start than MSI or a system-clock switch.
 */
#define CLOCK_FAST_TIMEOUT_LOOPS    (1000000UL)
#define CLOCK_LSE_TIMEOUT_LOOPS     (16000000UL)


/*
 * Wait until:
 *
 *     (*reg & mask) == expected_value
 *
 * Returns:
 *     1U  condition reached
 *     0U  timeout occurred
 */
static uint8_t clock_wait_for_register(
    volatile uint32_t *reg,
    uint32_t mask,
    uint32_t expected_value,
    uint32_t timeout_loops)
{
    while (timeout_loops > 0UL)
    {
        if ((*reg & mask) == expected_value)
        {
            return 1U;
        }

        timeout_loops--;
    }

    return 0U;
}


/*
 * Enable access to the PWR registers.
 */
static void clock_enable_pwr_interface(void)
{
    /*
     * PWR is connected to APB1.
     *
     * Its register interface must be clocked before PWR->CR1 and
     * PWR->SR2 can be accessed reliably.
     */
    RCC->APB1ENR1 |= RCC_APB1ENR1_PWREN;

    /*
     * Read the register back.
     *
     * This makes sure that the clock-enable write has reached the
     * peripheral bus before the following PWR register access.
     */
    (void)RCC->APB1ENR1;
}


/*
 * Configure internal regulator voltage scaling.
 *
 * VOS = 01b selects Range 1.
 */
static clock_status_t clock_configure_voltage_scaling(void)
{
    uint32_t reg;

    reg = PWR->CR1;

    reg &= ~PWR_CR1_VOS;
    reg |= PWR_CR1_VOS_0;

    PWR->CR1 = reg;

    /*
     * VOSF remains set while the voltage-scaling transition is active.
     * Continue only after hardware clears it.
     */
    if (clock_wait_for_register(
            &PWR->SR2,
            PWR_SR2_VOSF,
            0UL,
            CLOCK_FAST_TIMEOUT_LOOPS) == 0U)
    {
        return CLOCK_STATUS_VOLTAGE_SCALING_TIMEOUT;
    }

    return CLOCK_STATUS_OK;
}


/*
 * Configure Flash for operation at 32 MHz.
 */
static clock_status_t clock_configure_flash(void)
{
    uint32_t reg;

    /*
     * Preserve cache and prefetch settings.
     * Change only the LATENCY field.
     */
    reg = FLASH->ACR;

    reg &= ~FLASH_ACR_LATENCY;
    reg |= FLASH_ACR_LATENCY_1WS;

    FLASH->ACR = reg;

    /*
     * Read back the field to verify that the new latency was accepted.
     */
    if ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_1WS)
    {
        return CLOCK_STATUS_FLASH_LATENCY_ERROR;
    }

    return CLOCK_STATUS_OK;
}


/*
 * Unlock the backup domain.
 *
 * RCC->BDCR, which controls LSE, belongs to the protected backup domain.
 */
static clock_status_t clock_enable_backup_access(void)
{
    PWR->CR1 |= PWR_CR1_DBP;

    if (clock_wait_for_register(
            &PWR->CR1,
            PWR_CR1_DBP,
            PWR_CR1_DBP,
            CLOCK_FAST_TIMEOUT_LOOPS) == 0U)
    {
        return CLOCK_STATUS_BACKUP_ACCESS_TIMEOUT;
    }

    return CLOCK_STATUS_OK;
}


/*
 * Start the external 32.768-kHz LSE oscillator.
 */
static clock_status_t clock_start_lse(void)
{
    uint32_t reg;

    /*
     * Do not restart LSE if it is already running.
     *
     * This also avoids unnecessarily disturbing the RTC or backup domain
     * if clock_init() is called again.
     */
    if ((RCC->BDCR & RCC_BDCR_LSERDY) == 0UL)
    {
        /*
         * Configure the LSE only when it is currently disabled.
         */
        if ((RCC->BDCR & RCC_BDCR_LSEON) == 0UL)
        {
            reg = RCC->BDCR;

            /*
             * LSEBYP = 0:
             *     use a crystal, not an externally supplied clock.
             *
             * LSEDRV = 00:
             *     low drive capability, matching the previous HAL setup.
             */
            reg &= ~RCC_BDCR_LSEBYP;
            reg &= ~RCC_BDCR_LSEDRV;

            reg |= RCC_BDCR_LSEON;

            RCC->BDCR = reg;
        }

        /*
         * Wait until the crystal oscillator becomes stable.
         */
        if (clock_wait_for_register(
                &RCC->BDCR,
                RCC_BDCR_LSERDY,
                RCC_BDCR_LSERDY,
                CLOCK_LSE_TIMEOUT_LOOPS) == 0U)
        {
            return CLOCK_STATUS_LSE_TIMEOUT;
        }
    }

    return CLOCK_STATUS_OK;
}


/*
 * Configure and start MSI at 32 MHz.
 */
static clock_status_t clock_start_msi_32mhz(void)
{
    uint32_t reg;

    /*
     * The previous HAL configuration used:
     *
     *     MSICalibrationValue = 0
     *
     * Therefore, clear the software trimming field.
     */
    RCC->ICSCR &= ~RCC_ICSCR_MSITRIM;

    reg = RCC->CR;

    /*
     * MSIRGSEL = 1:
     *     use the MSIRANGE field in RCC->CR.
     *
     * MSIRANGE = 10:
     *     select 32 MHz.
     *
     * MSION = 1:
     *     enable MSI.
     */
    reg |= RCC_CR_MSIRGSEL;

    reg &= ~RCC_CR_MSIRANGE;
    reg |= RCC_CR_MSIRANGE_10;

    reg |= RCC_CR_MSION;

    RCC->CR = reg;

    /*
     * Wait until MSI reports that it is ready.
     */
    if (clock_wait_for_register(
            &RCC->CR,
            RCC_CR_MSIRDY,
            RCC_CR_MSIRDY,
            CLOCK_FAST_TIMEOUT_LOOPS) == 0U)
    {
        return CLOCK_STATUS_MSI_TIMEOUT;
    }

    return CLOCK_STATUS_OK;
}


/*
 * Configure the AHB and APB prescalers.
 */
static void clock_configure_bus_prescalers(void)
{
    uint32_t reg;

    reg = RCC->CFGR;

    reg &= ~(RCC_CFGR_HPRE  |
             RCC_CFGR_PPRE1 |
             RCC_CFGR_PPRE2);

    /*
     * AHB:
     *     HCLK = SYSCLK / 1
     *
     * APB1:
     *     PCLK1 = HCLK / 1
     *
     * APB2:
     *     PCLK2 = HCLK / 1
     */
    reg |= RCC_CFGR_HPRE_DIV1;
    reg |= RCC_CFGR_PPRE1_DIV1;
    reg |= RCC_CFGR_PPRE2_DIV1;

    RCC->CFGR = reg;
}


/*
 * Select MSI as the system-clock source.
 */
static clock_status_t clock_select_msi_as_sysclk(void)
{
    uint32_t reg;

    reg = RCC->CFGR;

    reg &= ~RCC_CFGR_SW;
    reg |= RCC_CFGR_SW_MSI;

    RCC->CFGR = reg;

    /*
     * SW is the requested clock.
     * SWS is the clock source that hardware is actually using.
     */
    if (clock_wait_for_register(
            &RCC->CFGR,
            RCC_CFGR_SWS,
            RCC_CFGR_SWS_MSI,
            CLOCK_FAST_TIMEOUT_LOOPS) == 0U)
    {
        return CLOCK_STATUS_SYSCLK_SWITCH_TIMEOUT;
    }

    return CLOCK_STATUS_OK;
}


/*
 * Enable automatic MSI calibration using LSE.
 */
static void clock_enable_msi_lse_calibration(void)
{
    /*
     * This is called "MSI PLL mode" in the register description.
     *
     * It does not enable the main system PLL. It enables automatic
     * calibration of MSI using the accurate LSE reference.
     */
    RCC->CR |= RCC_CR_MSIPLLEN;
}


clock_status_t clock_init(void)
{
    clock_status_t status;

    /*
     * PWR registers must be accessible before configuring voltage scaling
     * or unlocking the backup domain.
     */
    clock_enable_pwr_interface();


    /*
     * Configure the regulator for 32-MHz operation.
     */
    status = clock_configure_voltage_scaling();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }


    /*
     * Configure Flash before increasing the CPU clock.
     *
     * At reset, MSI normally runs at a lower frequency. Changing MSI to
     * 32 MHz before setting Flash latency could make Flash accesses unsafe.
     */
    status = clock_configure_flash();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }


    /*
     * Unlock and start the LSE oscillator.
     */
    status = clock_enable_backup_access();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }

    status = clock_start_lse();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }


    /*
     * Configure MSI for 32 MHz.
     */
    status = clock_start_msi_32mhz();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }


    /*
     * Configure all buses before selecting the final system clock.
     */
    clock_configure_bus_prescalers();


    /*
     * Make MSI the system-clock source.
     */
    status = clock_select_msi_as_sysclk();

    if (status != CLOCK_STATUS_OK)
    {
        return status;
    }


    /*
     * LSE is now ready, so it can be used as MSI's calibration reference.
     */
    clock_enable_msi_lse_calibration();


    /*
     * Update the standard CMSIS software variable.
     *
     * system_stm32l4xx.c provides SystemCoreClock and
     * SystemCoreClockUpdate().
     */
    SystemCoreClockUpdate();

    if (SystemCoreClock != CLOCK_HCLK_HZ)
    {
        return CLOCK_STATUS_FREQUENCY_VERIFY_ERROR;
    }

    return CLOCK_STATUS_OK;
}


uint32_t clock_get_sysclk_hz(void)
{
    return CLOCK_SYSCLK_HZ;
}


uint32_t clock_get_hclk_hz(void)
{
    return CLOCK_HCLK_HZ;
}


uint32_t clock_get_pclk1_hz(void)
{
    return CLOCK_PCLK1_HZ;
}


uint32_t clock_get_pclk2_hz(void)
{
    return CLOCK_PCLK2_HZ;
}


uint32_t clock_get_apb1_timer_hz(void)
{
    /*
     * Because APB1 is divided by one, its timer clock is equal to PCLK1.
     *
     * If the APB1 prescaler is later changed to DIV2 or greater, STM32
     * timer-clock multiplication rules must be handled here.
     */
    return CLOCK_APB1_TIMER_HZ;
}


uint32_t clock_get_apb2_timer_hz(void)
{
    /*
     * Because APB2 is divided by one, its timer clock is equal to PCLK2.
     */
    return CLOCK_APB2_TIMER_HZ;
}