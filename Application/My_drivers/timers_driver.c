#include "timers_driver.h"

#define TIM1_PRESCALER_VALUE   15U
#define TIM2_PRESCALER_VALUE   31999U
#define TIM2_ARR_VALUE         99U

static volatile bool g_tim2_event_pending = false;

static void tim1_enable_clock_and_reset(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    RCC->APB2RSTR |= RCC_APB2RSTR_TIM1RST;
    RCC->APB2RSTR &= ~RCC_APB2RSTR_TIM1RST;
}

static void tim2_enable_clock_and_reset(void)
{
    RCC->APB1ENR1 |= RCC_APB1ENR1_TIM2EN;
    (void)RCC->APB1ENR1;

    RCC->APB1RSTR1 |= RCC_APB1RSTR1_TIM2RST;
    RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_TIM2RST;
}

drv_status_t tim1_pwm_init(void)
{
    tim1_enable_clock_and_reset();

    /*
     * Edge-aligned, up-counting, continuous operation.
     * ARPE remains disabled to match the old HAL configuration.
     */
    TIM1->CR1 = 0U;
    TIM1->CR2 = 0U;
    TIM1->SMCR = 0U;
    TIM1->DIER = 0U;

    TIM1->PSC = TIM1_PRESCALER_VALUE;
    TIM1->ARR = TIM1_PWM_ARR_VALUE;
    TIM1->RCR = 0U;
    TIM1->CCR1 = 0U;

    /*
     * Channel 1 is an output.
     * OC1M = 110: PWM mode 1.
     * OC1PE = 1: compare changes take effect cleanly on an update event.
     */
    TIM1->CCMR1 = TIM_CCMR1_OC1M_1 |
                  TIM_CCMR1_OC1M_2 |
                  TIM_CCMR1_OC1PE;

    /*
     * Channel 1 output starts disabled.
     * CC1P = 0 means active-high polarity.
     * Complementary output is not used.
     */
    TIM1->CCER = 0U;

    /*
     * No dead time, break input, lock, or automatic output enable.
     * MOE is enabled later by tim1_pwm_start().
     */
    TIM1->BDTR = 0U;

    /* Load PSC and the preloaded compare value into the active registers. */
    TIM1->EGR = TIM_EGR_UG;
    TIM1->SR = 0U;
    TIM1->CNT = 0U;

    return DRV_OK;
}

void tim1_pwm_start(void)
{
    /* Enable channel 1, advanced-timer main output, and the counter. */
    TIM1->CCER |= TIM_CCER_CC1E;
    TIM1->BDTR |= TIM_BDTR_MOE;
    TIM1->CR1 |= TIM_CR1_CEN;
}

void tim1_pwm_stop(void)
{
    TIM1->CR1 &= ~TIM_CR1_CEN;
    TIM1->CCER &= ~TIM_CCER_CC1E;
    TIM1->BDTR &= ~TIM_BDTR_MOE;
}

void tim1_pwm_set_compare(uint16_t compare)
{
    uint16_t arr = (uint16_t)TIM1->ARR;

    if (compare > arr)
    {
        compare = arr;
    }

    TIM1->CCR1 = compare;
}

uint16_t tim1_pwm_get_compare(void)
{
    return (uint16_t)TIM1->CCR1;
}

uint16_t tim1_pwm_get_arr(void)
{
    return (uint16_t)TIM1->ARR;
}

drv_status_t tim2_periodic_init(uint8_t irq_priority)
{
    if (irq_priority >= (1U << __NVIC_PRIO_BITS))
    {
        return DRV_ERROR_PARAM;
    }

    NVIC_DisableIRQ(TIM2_IRQn);
    tim2_enable_clock_and_reset();

    /* Edge-aligned, up-counting timer using the internal APB1 timer clock. */
    TIM2->CR1 = 0U;
    TIM2->CR2 = 0U;
    TIM2->SMCR = 0U;
    TIM2->DIER = 0U;

    TIM2->PSC = TIM2_PRESCALER_VALUE;
    TIM2->ARR = TIM2_ARR_VALUE;
    TIM2->CNT = 0U;

    /* Load PSC/ARR now. UG also sets UIF, so clear the status afterward. */
    TIM2->EGR = TIM_EGR_UG;
    TIM2->SR = 0U;

    g_tim2_event_pending = false;

    NVIC_SetPriority(TIM2_IRQn, irq_priority);
    NVIC_ClearPendingIRQ(TIM2_IRQn);

    return DRV_OK;
}

void tim2_periodic_start(void)
{
    g_tim2_event_pending = false;

    TIM2->CNT = 0U;
    TIM2->SR &= ~TIM_SR_UIF;
    NVIC_ClearPendingIRQ(TIM2_IRQn);

    TIM2->DIER |= TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 |= TIM_CR1_CEN;
}

void tim2_periodic_stop(void)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;
    TIM2->DIER &= ~TIM_DIER_UIE;

    NVIC_DisableIRQ(TIM2_IRQn);
    NVIC_ClearPendingIRQ(TIM2_IRQn);

    TIM2->SR &= ~TIM_SR_UIF;
    g_tim2_event_pending = false;
}

bool tim2_periodic_take_event(void)
{
    bool event_pending;
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    event_pending = g_tim2_event_pending;
    g_tim2_event_pending = false;

    if (primask == 0U)
    {
        __enable_irq();
    }

    return event_pending;
}

void tim2_irq_handler(void)
{
    if ((TIM2->SR & TIM_SR_UIF) != 0U)
    {
        /* Clear the update flag, then notify the application. */
        TIM2->SR &= ~TIM_SR_UIF;
        g_tim2_event_pending = true;
    }
}