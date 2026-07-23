#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include "../../Drivers/CMSIS/Device/ST/STM32L4xx/Include/stm32l4xx.h"
#include "../../Drivers/CMSIS/Device/ST/STM32L4xx/Include/stm32l412xx.h"
#include "driver_status.h"

#include <stdint.h>
#include <stdbool.h>

// THESE are in the stm32l4xx.h
// typedef struct
// {
//   __IO uint32_t MODER;       /*!< GPIO port mode register,               Address offset: 0x00      */
//   __IO uint32_t OTYPER;      /*!< GPIO port output type register,        Address offset: 0x04      */
//   __IO uint32_t OSPEEDR;     /*!< GPIO port output speed register,       Address offset: 0x08      */
//   __IO uint32_t PUPDR;       /*!< GPIO port pull-up/pull-down register,  Address offset: 0x0C      */
//   __IO uint32_t IDR;         /*!< GPIO port input data register,         Address offset: 0x10      */
//   __IO uint32_t ODR;         /*!< GPIO port output data register,        Address offset: 0x14      */
//   __IO uint32_t BSRR;        /*!< GPIO port bit set/reset  register,     Address offset: 0x18      */
//   __IO uint32_t LCKR;        /*!< GPIO port configuration lock register, Address offset: 0x1C      */
//   __IO uint32_t AFR[2];      /*!< GPIO alternate function registers,     Address offset: 0x20-0x24 */
//   __IO uint32_t BRR;         /*!< GPIO Bit Reset register,               Address offset: 0x28      */

// } GPIO_TypeDef;

/*
 * Values intentionally match the STM32 GPIOx_MODER register encoding:
 *
 * 00 = input
 * 01 = general-purpose output
 * 10 = alternate function
 * 11 = analog
 */

 typedef enum {
    gpio_mode_input = 0U,
    gpio_mode_output = 1U,
    gpio_mode_alternate = 2U,
    gpio_mode_analog = 3U
 } gpio_mode_t;

/*
 * Values match GPIOx_OTYPER:
 *
 * 0 = push-pull
 * 1 = open-drain
 */

typedef enum{
    gpio_push_pull = 0U,
    gpio_open_drain = 1U
} gpio_output_type_t;


/*
 * Values match GPIOx_PUPDR:
 *
 * 00 = no pull resistor
 * 01 = pull-up
 * 10 = pull-down
 */

typedef enum{
    gpio_pull_none = 0U,
    gpio_pull_up = 1U,
    gpio_pull_down = 2U
} gpio_pull_t;


/*
 * Values match GPIOx_OSPEEDR:
 *
 * The precise frequencies depend on the STM32 device and supply voltage.
 */

 typedef enum{
    gpio_speed_low = 0U,
    gpio_speed_medium = 1U,
    gpio_speed_high = 2U,
    gpio_speed_very_high = 3U,
 } gpio_speed_t;
 
/*
 * Complete configuration for one GPIO pin.
 */
 typedef struct{
    GPIO_TypeDef * port;
    uint8_t pin_number;
    gpio_mode_t mode;
    gpio_output_type_t output_type;
    gpio_pull_t pull;
    gpio_speed_t speed;
    
    uint8_t alternate_function; // selects the type of the peripheral the pin is going to connect with, it supports up to 16 AFs, therefore 4 bits to select among them for each pin.
    bool initial_output_high; // the initial set / reset state of the gpio pin.
 } gpio_config_t;

 /*
 * configure one gpio pin.
 */
 drv_status_t gpio_init(const gpio_config_t * config);

 /*
 * Drive one gpio pin high.
 */
 drv_status_t gpio_set(GPIO_TypeDef * port, uint8_t pin_number);

 /*
 * Drive one gpio pin low.
 */
 drv_status_t gpio_reset(GPIO_TypeDef * port, uint8_t pin_number);


 /*
 * Write a gpio pin
 */
 void gpio_write(GPIO_TypeDef * port, uint8_t pin, bool high);


 /*
 * Read a gpio pin
 */
 bool gpio_read(GPIO_TypeDef * port, uint8_t pin);



#endif