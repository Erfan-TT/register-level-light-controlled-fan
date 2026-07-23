#ifndef TIMERS_DRIVER_H
#define TIMERS_DRIVER_H

#include "stm32l4xx.h"
#include "driver_status.h"

#include <stdbool.h>
#include <stdint.h>

/*
 * Project timer configuration with a 32 MHz timer clock:
 *
 * TIM1 channel 1:
 *     PSC = 15, ARR = 99
 *     PWM frequency = 32 MHz / (15 + 1) / (99 + 1) = 20 kHz
 *
 * TIM2:
 *     PSC = 31999, ARR = 99
 *     Update period = (31999 + 1) * (99 + 1) / 32 MHz = 100 ms
 */
#define TIM1_PWM_FREQUENCY_HZ   20000U
#define TIM1_PWM_ARR_VALUE      99U
#define TIM2_PERIOD_MS          100U

/* TIM1 channel 1 PWM on PA8, which is configured as AF1 in board_gpio.c. */
drv_status_t tim1_pwm_init(void);
void tim1_pwm_start(void);
void tim1_pwm_stop(void);
void tim1_pwm_set_compare(uint16_t compare);
uint16_t tim1_pwm_get_compare(void);
uint16_t tim1_pwm_get_arr(void);

/* TIM2 update interrupt every 100 ms. */
drv_status_t tim2_periodic_init(uint8_t irq_priority);
void tim2_periodic_start(void);
void tim2_periodic_stop(void);

/*
 * Returns true once for a pending TIM2 update event and clears that event.
 * Several interrupts can collapse into one event if main is busy for too long,
 * matching the old g_sample_due flag behavior.
 */
bool tim2_periodic_take_event(void);

/* Called from TIM2_IRQHandler() in stm32l4xx_it.c. */
void tim2_irq_handler(void);

#endif /* TIMERS_DRIVER_H */