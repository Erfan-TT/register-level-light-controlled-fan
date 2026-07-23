#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif


/*
 * SysTick interrupt frequency.
 *
 * 1000 interrupts per second means one interrupt every millisecond.
 */
#define TIMEBASE_TICK_FREQUENCY_HZ    (1000UL)


/*
 * Result values returned by the timebase driver.
 */
typedef enum
{
    TIMEBASE_STATUS_OK = 0,

    /*
     * The HCLK frequency obtained from the clock driver is invalid.
     */
    TIMEBASE_STATUS_INVALID_CLOCK,

    /*
     * The requested SysTick reload value cannot fit inside
     * SysTick's 24-bit LOAD register.
     */
    TIMEBASE_STATUS_RELOAD_OUT_OF_RANGE,

    /*
     * The value written into SysTick->LOAD could not be verified.
     */
    TIMEBASE_STATUS_RELOAD_VERIFY_ERROR,

    /*
     * The required SysTick control bits could not be verified.
     */
    TIMEBASE_STATUS_CONTROL_VERIFY_ERROR,

    /*
     * A delay was requested before timebase_init() was called.
     */
    TIMEBASE_STATUS_NOT_INITIALIZED

} timebase_status_t;


/*
 * Configure SysTick to generate one interrupt every millisecond.
 *
 * clock_init() must be called before this function.
 */
timebase_status_t timebase_init(void);


/*
 * Stop SysTick and clear the software millisecond counter.
 */
void timebase_deinit(void);


/*
 * Returns true after successful timebase initialization.
 */
bool timebase_is_initialized(void);


/*
 * Return the number of milliseconds elapsed since timebase_init().
 *
 * This counter wraps around after approximately 49.7 days.
 */
uint32_t timebase_millis(void);


/*
 * Return the number of milliseconds elapsed since start_time.
 *
 * Unsigned subtraction makes this function safe across uint32_t
 * counter wraparound.
 */
uint32_t timebase_elapsed_ms(uint32_t start_time);


/*
 * Return true when timeout_ms milliseconds have elapsed since start_time.
 *
 * A timeout value of zero expires immediately.
 */
bool timebase_timeout_expired(
    uint32_t start_time,
    uint32_t timeout_ms
);


/*
 * Block normal program execution for the requested number of milliseconds.
 *
 * Do not call this function:
 *
 * - Before timebase_init()
 * - While interrupts are disabled
 * - From an interrupt handler
 *
 * The delay depends on SysTick interrupts continuing to execute.
 */
timebase_status_t timebase_delay_ms(uint32_t milliseconds);


/*
 * Called by SysTick_Handler().
 *
 * Application code should not normally call this directly.
 */
void timebase_irq_handler(void);


#ifdef __cplusplus
}
#endif

#endif /* TIMEBASE_H */