#include "gpio_driver.h"


#include <stddef.h>

 static drv_status_t gpio_enable_port_clock(GPIO_TypeDef * port){
    uint32_t enable_bit;

    if(port == GPIOA) enable_bit = RCC_AHB2ENR_GPIOAEN;
    else if(port == GPIOB) enable_bit = RCC_AHB2ENR_GPIOBEN;
    else if(port == GPIOC) enable_bit = RCC_AHB2ENR_GPIOCEN;
    else return DRV_ERROR;

    RCC->AHB2ENR |= enable_bit;
    (void) RCC->AHB2ENR; // reading it back to make sure the clock enable write has reached the peripheral before accessing the gpio registers.

    return DRV_OK;
 }



 drv_status_t gpio_init(const gpio_config_t * config){

    drv_status_t status;

    uint32_t pin;
    uint32_t mode_shift;
    uint32_t mode_mask;
    uint32_t alternative_index;
    uint32_t alternative_shift;
    uint32_t alternative_mask;

    if(config == NULL) return DRV_ERROR_PARAM;

    if(config->pin_number > 15U) return DRV_ERROR_PARAM;

    if(config->alternate_function > 15U) return DRV_ERROR_PARAM;

    /*
     * Validate enum values too.
     *
     * C permits casting arbitrary integers into enum types,
     * so validation is still useful.
     */
    if ((uint32_t)config->mode > (uint32_t)gpio_mode_analog)        return DRV_ERROR_PARAM;

    if ((uint32_t)config->output_type > (uint32_t)gpio_open_drain)  return DRV_ERROR_PARAM;

    if ((uint32_t)config->pull > (uint32_t)gpio_pull_down)          return DRV_ERROR_PARAM;
    
    if ((uint32_t)config->speed > (uint32_t)gpio_speed_very_high)   return DRV_ERROR_PARAM;

    status = gpio_enable_port_clock(config->port);

    if(status != DRV_OK) return status;

    pin =(uint32_t) config->pin_number;

    mode_shift = pin * 2U; // each pin has 2 bits mode 
    mode_mask = 3UL << (mode_shift); // becomes 000 ... 11 .. 000 which later becomes negated ~ and ANDed with the mode register MODER.
    
    /*
     * If the pin will become an output, establish its output state
     * before changing MODER to output mode.
     *
     * This prevents a brief unwanted output glitch.
     *
     * It is particularly important for chip-select pins:
     * the W25Q32 CS pin should remain high while being configured.
     */


     if(config-> mode == gpio_mode_output){

        if(config->initial_output_high)     config->port->BSRR = 1UL << pin; // sets the pin (high)
        else                                config->port->BSRR = 1UL <<(pin + 16U); // resets the pin (low)

     }

     /*
     * Configure the output type, 0 push pull, 1 open drain
     */

    config->port->OTYPER = (config->port->OTYPER & ~(1UL << pin)) | ((uint32_t)config->output_type << pin); 

    /*
    * Configure output speed
    */
    
    config->port->OSPEEDR = (config->port->OSPEEDR & ~mode_mask) | ((uint32_t)config->speed << mode_shift);

    /*
    * Configure output pull up / pull down bit in the PUPDR
    */

    config->port->PUPDR = (config->port->PUPDR & ~(1UL << pin)) | ((uint32_t) config->pull << pin); 

   /*
     * Configure the alternate-function field.
     *
     * AFR[0] controls pins 0 through 7.
     * AFR[1] controls pins 8 through 15.
     *
     * Each pin has a four-bit AF field.
     */

     alternative_index = pin >> 3U; // divided by 8, it is maximum 15, so 4 bit, after this the msb indicates which AFR we are going to change.
     alternative_shift = (pin & 0x7UL) * 4U; // MODULUS 8 ( the reminder after division by 8 )takes only the 3 lsb's (if between 0 to 7, its the same, if its between 8 to 15, pin - 8).

     alternative_mask = 0xFUL << alternative_shift; // we need 4 bits

     config->port->AFR[alternative_index] = ( config->port->AFR[alternative_index] & ~(alternative_mask)) | ((uint32_t) config->alternate_function << alternative_shift);

       /*
     * Set MODER last.
     *
     * The pin does not enter its final output or alternate-function mode
     * until all supporting configuration has already been prepared.
     */

     config->port->MODER = (config->port->MODER & ~mode_mask) | ((uint32_t)config->mode << mode_shift);

     return DRV_OK;

 }


  drv_status_t gpio_set(GPIO_TypeDef * port, uint8_t pin_number){

    if(port == NULL) return DRV_ERROR_PARAM;

    port->BSRR = 1UL << pin_number;
		return DRV_OK;
  }

  drv_status_t gpio_reset(GPIO_TypeDef * port, uint8_t pin_number){

    if(port == NULL) return DRV_ERROR_PARAM;

    port->BSRR = 1UL << ((uint32_t) pin_number + 16U);
		return DRV_OK;
  }



  void gpio_write(GPIO_TypeDef * port, uint8_t pin, bool high){

    if(high){
        gpio_set(port, pin);
    } else {
        gpio_reset(port, pin);
    }
  }


/*
 * Read a gpio pin
 */
 bool gpio_read(GPIO_TypeDef * port, uint8_t pin){

     return ( port->IDR & (1UL << pin)) != 0U ;

 }