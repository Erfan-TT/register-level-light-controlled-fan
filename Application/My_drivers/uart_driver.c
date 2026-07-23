#include "uart_driver.h"
#include "timebase.h"

#include <stddef.h>
#include <string.h>

#define UART_INIT_TIMEOUT_MS 10U

typedef struct
{
    volatile uint16_t rx_head;
    volatile uint16_t rx_tail;
    uint8_t rx_buffer[UART_RX_BUFFER_SIZE];
    bool initialized;
} uart_state_t;

static uart_state_t g_uart1_state;
static uart_state_t g_uart2_state;

static uart_state_t *uart_get_state(USART_TypeDef *uart)
{
    if (uart == USART1)
    {
        return &g_uart1_state;
    }

    if (uart == USART2)
    {
        return &g_uart2_state;
    }

    return NULL;
}

static IRQn_Type uart_get_irqn(USART_TypeDef *uart)
{
    return (uart == USART1) ? USART1_IRQn : USART2_IRQn;
}

static void uart_enable_clock_and_reset(USART_TypeDef *uart)
{
    if (uart == USART1)
    {
        /* USART1 clock source = PCLK2. */
        RCC->CCIPR &= ~RCC_CCIPR_USART1SEL_Msk;
        RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
        RCC->APB2RSTR |= RCC_APB2RSTR_USART1RST;
        RCC->APB2RSTR &= ~RCC_APB2RSTR_USART1RST;
    }
    else
    {
        /* USART2 clock source = PCLK1. */
        RCC->CCIPR &= ~RCC_CCIPR_USART2SEL_Msk;
        RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
        RCC->APB1RSTR1 |= RCC_APB1RSTR1_USART2RST;
        RCC->APB1RSTR1 &= ~RCC_APB1RSTR1_USART2RST;
    }
}

static bool timeout_expired(uint32_t start_ms, uint32_t timeout_ms)
{
    if (timeout_ms == UART_TIMEOUT_FOREVER)
    {
        return false;
    }

    return ((uint32_t)(timebase_millis() - start_ms) >= timeout_ms);
}

static uint16_t ring_next(uint16_t index)
{
    index++;

    if (index >= UART_RX_BUFFER_SIZE)
    {
        index = 0U;
    }

    return index;
}

static void uart_clear_errors(USART_TypeDef *uart, uint32_t isr)
{
    uint32_t clear = 0U;

    if ((isr & USART_ISR_PE) != 0U)
    {
        clear |= USART_ICR_PECF;
    }

    if ((isr & USART_ISR_FE) != 0U)
    {
        clear |= USART_ICR_FECF;
    }

    if ((isr & USART_ISR_NE) != 0U)
    {
        clear |= USART_ICR_NCF;
    }

    if ((isr & USART_ISR_ORE) != 0U)
    {
        clear |= USART_ICR_ORECF;
    }

    if (clear != 0U)
    {
        uart->ICR = clear;
    }
}

drv_status_t uart_init(USART_TypeDef *uart, const uart_config_t *config)
{
    uart_state_t *state;
    uint32_t cr1;
    uint32_t brr;
    uint32_t start_ms;
    IRQn_Type irqn;

    if ((config == NULL) ||
        ((uart != USART1) && (uart != USART2)) ||
        (config->peripheral_clock_hz == 0U) ||
        (config->baud_rate == 0U) ||
        (config->irq_priority >= (1U << __NVIC_PRIO_BITS)))
    {
        return DRV_ERROR_PARAM;
    }

    if ((config->parity != DRV_UART_PARITY_NONE) &&
        (config->parity != DRV_UART_PARITY_EVEN) &&
        (config->parity != DRV_UART_PARITY_ODD))
    {
        return DRV_ERROR_PARAM;
    }

    brr = (config->peripheral_clock_hz + (config->baud_rate / 2U)) /
          config->baud_rate;

    if ((brr == 0U) || (brr > 0xFFFFU))
    {
        return DRV_ERROR_PARAM;
    }

    state = uart_get_state(uart);
    irqn = uart_get_irqn(uart);

    NVIC_DisableIRQ(irqn);
    uart_enable_clock_and_reset(uart);

    uart->CR1 = 0U;
    uart->CR2 = 0U;  /* One stop bit. */
    uart->CR3 = 0U;
    uart->BRR = brr; /* Oversampling by 16. */

    cr1 = USART_CR1_TE | USART_CR1_RE;

    if (config->parity != DRV_UART_PARITY_NONE)
    {
        /* Nine-bit USART word = 8 data bits plus the parity bit. */
        cr1 |= USART_CR1_M0 | USART_CR1_PCE;

        if (config->parity == DRV_UART_PARITY_ODD)
        {
            cr1 |= USART_CR1_PS;
        }
    }

    uart->ICR = USART_ICR_PECF |
                USART_ICR_FECF |
                USART_ICR_NCF  |
                USART_ICR_ORECF|
                USART_ICR_TCCF;

    uart->CR1 = cr1 | USART_CR1_UE;

    start_ms = timebase_millis();

    while ((uart->ISR & (USART_ISR_TEACK | USART_ISR_REACK)) !=
           (USART_ISR_TEACK | USART_ISR_REACK))
    {
        if (timeout_expired(start_ms, UART_INIT_TIMEOUT_MS))
        {
            uart->CR1 &= ~USART_CR1_UE;
            return DRV_ERROR_TIMEOUT;
        }
    }

    state->rx_head = 0U;
    state->rx_tail = 0U;
    state->initialized = true;

    NVIC_SetPriority(irqn, config->irq_priority);
    NVIC_ClearPendingIRQ(irqn);

    uart->CR1 |= USART_CR1_PEIE | USART_CR1_RXNEIE;
    uart->CR3 |= USART_CR3_EIE;
    NVIC_EnableIRQ(irqn);

    return DRV_OK;
}

drv_status_t uart_transmit(USART_TypeDef *uart,
                           const uint8_t *data,
                           uint16_t length,
                           uint32_t timeout_ms)
{
    uart_state_t *state = uart_get_state(uart);
    uint32_t start_ms;
    uint16_t i;

    if ((state == NULL) || !state->initialized ||
        ((data == NULL) && (length != 0U)))
    {
        return DRV_ERROR_PARAM;
    }

    start_ms = timebase_millis();

    for (i = 0U; i < length; i++)
    {
        while ((uart->ISR & USART_ISR_TXE) == 0U)
        {
            if (timeout_expired(start_ms, timeout_ms))
            {
                return DRV_ERROR_TIMEOUT;
            }
        }

        uart->TDR = data[i];
    }

    while ((uart->ISR & USART_ISR_TC) == 0U)
    {
        if (timeout_expired(start_ms, timeout_ms))
        {
            return DRV_ERROR_TIMEOUT;
        }
    }

    return DRV_OK;
}

drv_status_t uart_transmit_string(USART_TypeDef *uart,
                                  const char *string,
                                  uint32_t timeout_ms)
{
    size_t length;

    if (string == NULL)
    {
        return DRV_ERROR_PARAM;
    }

    length = strlen(string);

    if (length > UINT16_MAX)
    {
        return DRV_ERROR_PARAM;
    }

    return uart_transmit(uart,
                         (const uint8_t *)string,
                         (uint16_t)length,
                         timeout_ms);
}

uint16_t uart_rx_available(USART_TypeDef *uart)
{
    uart_state_t *state = uart_get_state(uart);

    if ((state == NULL) || !state->initialized)
    {
        return 0U;
    }

    if (state->rx_head >= state->rx_tail)
    {
        return (uint16_t)(state->rx_head - state->rx_tail);
    }

    return (uint16_t)(UART_RX_BUFFER_SIZE - state->rx_tail + state->rx_head);
}

bool uart_read_byte(USART_TypeDef *uart, uint8_t *data)
{
    uart_state_t *state = uart_get_state(uart);

    if ((state == NULL) || !state->initialized || (data == NULL))
    {
        return false;
    }

    if (state->rx_head == state->rx_tail) // it means we have read all the received bytes
    {
        return false;
    }

    *data = state->rx_buffer[state->rx_tail];
    state->rx_tail = ring_next(state->rx_tail);

    return true;
}

void uart_irq_handler(USART_TypeDef *uart)
{
    uart_state_t *state = uart_get_state(uart);
    uint32_t isr;

    if ((state == NULL) || !state->initialized)
    {
        return;
    }

    isr = uart->ISR;

    if ((isr & USART_ISR_RXNE) != 0U)
    {
        uint8_t byte = (uint8_t)uart->RDR;
        uint16_t next = ring_next(state->rx_head);

        /* Discard bytes with parity, framing, or noise errors. 
			*Also if we read to the tail position ( one full ring was written and not read) we discard. */
			
        if ((isr & (USART_ISR_PE | USART_ISR_FE | USART_ISR_NE)) == 0U)
        {
            if (next != state->rx_tail)
            {
                state->rx_buffer[state->rx_head] = byte;
                state->rx_head = next;
            }
        }
    }

    uart_clear_errors(uart, isr);
}