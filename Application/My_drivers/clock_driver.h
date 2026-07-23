#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>
/*
 * Fixed clock-tree configuration:
 *
 * LSE    = 32.768 kHz external crystal
 * MSI    = 32 MHz
 * SYSCLK = 32 MHz
 * HCLK   = 32 MHz
 * PCLK1  = 32 MHz
 * PCLK2  = 32 MHz
 *
 * APB1 timer clock = 32 MHz
 * APB2 timer clock = 32 MHz
 */

#define CLOCK_LSE_HZ              (32768UL)

#define CLOCK_SYSCLK_HZ           (32000000UL)
#define CLOCK_HCLK_HZ             (32000000UL)
#define CLOCK_PCLK1_HZ            (32000000UL)
#define CLOCK_PCLK2_HZ            (32000000UL)

#define CLOCK_APB1_TIMER_HZ       (32000000UL)
#define CLOCK_APB2_TIMER_HZ       (32000000UL)

/*
 * Clock-driver result.
 *
 * The detailed error values make debugging the boot sequence easier.
 */
typedef enum
{
    CLOCK_STATUS_OK = 0,

    CLOCK_STATUS_VOLTAGE_SCALING_TIMEOUT,
    CLOCK_STATUS_FLASH_LATENCY_ERROR,
    CLOCK_STATUS_BACKUP_ACCESS_TIMEOUT,
    CLOCK_STATUS_LSE_TIMEOUT,
    CLOCK_STATUS_MSI_TIMEOUT,
    CLOCK_STATUS_SYSCLK_SWITCH_TIMEOUT,
    CLOCK_STATUS_FREQUENCY_VERIFY_ERROR

} clock_status_t;


/*
 * Configure the complete system clock tree.
 *
 * This function:
 *  1. Enables the PWR peripheral clock.
 *  2. Selects voltage scaling Range 1.
 *  3. Sets Flash latency to one wait state.
 *  4. Enables access to the backup domain.
 *  5. Starts the external 32.768-kHz LSE crystal.
 *  6. Configures MSI for 32 MHz.
 *  7. Sets AHB, APB1, and APB2 prescalers to divide-by-one.
 *  8. Selects MSI as SYSCLK.
 *  9. Enables MSI automatic calibration from LSE.
 * 10. Updates the CMSIS SystemCoreClock variable.
 */
clock_status_t clock_init(void);


/*
 * Clock-frequency getters.
 *
 * Peripheral drivers can use these functions when calculating baud rates,
 * timer periods, SPI divisors, and other timing values.
 */
uint32_t clock_get_sysclk_hz(void);
uint32_t clock_get_hclk_hz(void);
uint32_t clock_get_pclk1_hz(void);
uint32_t clock_get_pclk2_hz(void);

uint32_t clock_get_apb1_timer_hz(void);
uint32_t clock_get_apb2_timer_hz(void);

#endif /* CLOCK_H */