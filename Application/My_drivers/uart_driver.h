#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include "stm32l4xx.h"
#include "driver_status.h"

#include <stdbool.h>
#include <stdint.h>

/*
 * This project uses 8 payload bits and one stop bit on both UARTs.
 * USART1 adds parity for the FPGA; USART2 does not use parity.
 */
typedef enum
{
    DRV_UART_PARITY_NONE = 0U,
    DRV_UART_PARITY_EVEN,
    DRV_UART_PARITY_ODD
} uart_parity_t;

typedef struct
{
    uint32_t peripheral_clock_hz;
    uint32_t baud_rate;
    uart_parity_t parity;
    uint8_t irq_priority;
} uart_config_t;

#ifndef UART_RX_BUFFER_SIZE
#define UART_RX_BUFFER_SIZE 64U
#endif

#define UART_TIMEOUT_FOREVER UINT32_MAX

drv_status_t uart_init(USART_TypeDef *uart, const uart_config_t *config);

drv_status_t uart_transmit(USART_TypeDef *uart,
                           const uint8_t *data,
                           uint16_t length,
                           uint32_t timeout_ms);

drv_status_t uart_transmit_string(USART_TypeDef *uart,
                                  const char *string,
                                  uint32_t timeout_ms);

uint16_t uart_rx_available(USART_TypeDef *uart);
bool uart_read_byte(USART_TypeDef *uart, uint8_t *data);

void uart_irq_handler(USART_TypeDef *uart);

#endif