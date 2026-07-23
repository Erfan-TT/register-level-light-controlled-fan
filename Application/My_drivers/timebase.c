#include "timebase.h"

#include "clock_driver.h"
#include "stm32l4xx.h"


/*
 * Number of milliseconds elapsed since initialization.
 *
 * volatile is required because:
 *
 * - Normal program code reads this variable.
 * - SysTick_Handler modifies it asynchronously.
 */
static volatile uint32_t g_millisecond_ticks = 0UL;


/*
 * Records whether SysTick was configured successfully.
 *
 * This is also volatile because it is read by the SysTick interrupt handler.
 */
static volatile bool g_timebase_initialized = false;


/*
 * Configure Cortex-M4 SysTick for a one-millisecond interrupt.
 */
timebase_status_t timebase_init(void)
{
    uint32_t hclk_hz;
    uint32_t ticks_per_interrupt;
    uint32_t reload_value;
    uint32_t lowest_priority;
    uint32_t required_control_bits;

    /*
     * Stop SysTick before changing its configuration.
     *
     * Clearing CTRL disables:
     *
     * - The SysTick counter
     * - The SysTick interrupt
     * - The selected clock source
     */
    SysTick->CTRL = 0UL;

    g_timebase_initialized = false;
    g_millisecond_ticks = 0UL;


    /*
     * Obtain the processor/AHB clock from our clock driver.
     *
     * In the current clock configuration:
     *
     * HCLK = 32,000,000 Hz
     */
    hclk_hz = clock_get_hclk_hz();

    if (hclk_hz == 0UL)
    {
        return TIMEBASE_STATUS_INVALID_CLOCK;
    }


    /*
     * We want exactly 1000 interrupts per second.
     *
     * At 32 MHz:
     *
     * ticks_per_interrupt
     *     = 32,000,000 / 1000
     *     = 32,000
     */
    if ((hclk_hz % TIMEBASE_TICK_FREQUENCY_HZ) != 0UL)
    {
        /*
         * The selected clock cannot produce an exact one-millisecond
         * tick using an integer SysTick reload value.
         */
        return TIMEBASE_STATUS_INVALID_CLOCK;
    }

    ticks_per_interrupt =
        hclk_hz / TIMEBASE_TICK_FREQUENCY_HZ;

    if (ticks_per_interrupt == 0UL)
    {
        return TIMEBASE_STATUS_INVALID_CLOCK;
    }


    /*
     * SysTick counts from LOAD down to zero.
     *
     * Therefore, the number of counter ticks is LOAD + 1.
     *
     * For 32,000 ticks:
     *
     * LOAD = 32,000 - 1
     *      = 31,999
     */
    reload_value = ticks_per_interrupt - 1UL;


    /*
     * SysTick LOAD is only 24 bits wide.
     *
     * The maximum allowed reload value is:
     *
     * 0x00FFFFFF = 16,777,215
     */
    if (reload_value > SysTick_LOAD_RELOAD_Msk)
    {
        return TIMEBASE_STATUS_RELOAD_OUT_OF_RANGE;
    }


    /*
     * Write the reload value.
     *
     * At 32 MHz, this writes 31,999.
     */
    SysTick->LOAD = reload_value;


    /*
     * Verify the LOAD register.
     *
     * Mask the value because only the lower 24 bits are implemented.
     */
    if ((SysTick->LOAD & SysTick_LOAD_RELOAD_Msk) != reload_value)
    {
        SysTick->LOAD = 0UL;

        return TIMEBASE_STATUS_RELOAD_VERIFY_ERROR;
    }


    /*
     * Writing any value to VAL clears:
     *
     * - The current counter value
     * - The COUNTFLAG bit
     *
     * The counter begins from LOAD after SysTick is enabled.
     */
    SysTick->VAL = 0UL;


    /*
     * Give SysTick the lowest available interrupt priority.
     *
     * STM32L412 implements four priority bits:
     *
     * __NVIC_PRIO_BITS = 4
     *
     * Therefore, the usable priority values are 0 through 15.
     *
     * 0  = highest priority
     * 15 = lowest priority
     */
    lowest_priority = (1UL << __NVIC_PRIO_BITS) - 1UL;

    NVIC_SetPriority(SysTick_IRQn, lowest_priority);


    /*
     * Mark the timebase ready before enabling SysTick.
     *
     * This ensures that even the first interrupt is accepted by
     * timebase_irq_handler().
     */
    g_timebase_initialized = true;


    /*
     * Configure and start SysTick:
     *
     * CLKSOURCE = 1
     *     Use the processor clock, HCLK.
     *
     * TICKINT = 1
     *     Generate a SysTick exception when the counter reaches zero.
     *
     * ENABLE = 1
     *     Start the counter.
     */
    required_control_bits =
        SysTick_CTRL_CLKSOURCE_Msk |
        SysTick_CTRL_TICKINT_Msk   |
        SysTick_CTRL_ENABLE_Msk;

    SysTick->CTRL = required_control_bits;


    /*
     * Verify that the required control bits were accepted.
     *
     * SysTick->CTRL also contains COUNTFLAG, so only check the
     * configuration bits that we wrote.
     */
    if ((SysTick->CTRL & required_control_bits) != required_control_bits)
    {
        SysTick->CTRL = 0UL;
        SysTick->LOAD = 0UL;
        SysTick->VAL  = 0UL;

        g_timebase_initialized = false;
        g_millisecond_ticks = 0UL;

        return TIMEBASE_STATUS_CONTROL_VERIFY_ERROR;
    }

    return TIMEBASE_STATUS_OK;
}


/*
 * Stop and reset the timebase.
 */
void timebase_deinit(void)
{
    /*
     * Stop the counter and disable its interrupt.
     */
    SysTick->CTRL = 0UL;

    /*
     * Clear reload and current-counter values.
     */
    SysTick->LOAD = 0UL;
    SysTick->VAL  = 0UL;

    g_millisecond_ticks = 0UL;
    g_timebase_initialized = false;
}


/*
 * Check whether initialization was completed successfully.
 */
bool timebase_is_initialized(void)
{
    return g_timebase_initialized;
}


/*
 * Return the current millisecond count.
 */
uint32_t timebase_millis(void)
{
    /*
     * A naturally aligned 32-bit read is atomic on Cortex-M4.
     *
     * No interrupt disabling is needed for this read.
     */
    return g_millisecond_ticks;
}


/*
 * Calculate elapsed time using unsigned subtraction.
 */
uint32_t timebase_elapsed_ms(uint32_t start_time)
{
    /*
     * This remains valid if g_millisecond_ticks wraps from
     * 0xFFFFFFFF back to zero.
     */
    return (uint32_t)(timebase_millis() - start_time);
}


/*
 * Check whether a timeout has expired.
 */
bool timebase_timeout_expired(
    uint32_t start_time,
    uint32_t timeout_ms)
{
    return timebase_elapsed_ms(start_time) >= timeout_ms;
}


/*
 * Perform a blocking millisecond delay.
 */
timebase_status_t timebase_delay_ms(uint32_t milliseconds)
{
    uint32_t start_time;

    if (!g_timebase_initialized)
    {
        return TIMEBASE_STATUS_NOT_INITIALIZED;
    }

    /*
     * A zero-millisecond delay requires no waiting.
     */
    if (milliseconds == 0UL)
    {
        return TIMEBASE_STATUS_OK;
    }

    start_time = timebase_millis();

    while (timebase_elapsed_ms(start_time) < milliseconds)
    {
        /*
         * SysTick interrupts continue updating g_millisecond_ticks.
         *
         * __NOP() prevents this from being an entirely empty loop and
         * is convenient while initially debugging the driver.
         */
        __NOP();
    }

    return TIMEBASE_STATUS_OK;
}


/*
 * Called once for every SysTick interrupt.
 */
void timebase_irq_handler(void)
{
    if (g_timebase_initialized)
    {
        g_millisecond_ticks++;
    }
}