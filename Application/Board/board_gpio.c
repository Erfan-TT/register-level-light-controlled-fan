#include "board_gpio.h"
#include "board_pins.h"
#include "gpio_driver.h"

static drv_status_t board_spi1_gpio_init(void);
static drv_status_t board_i2c1_gpio_init(void);
static drv_status_t board_usart1_gpio_init(void);
static drv_status_t board_usart2_gpio_init(void);
static drv_status_t board_tim1_gpio_init(void);
static drv_status_t board_flash_cs_gpio_init(void);


drv_status_t board_gpio_init(void){

	drv_status_t status;
	
	status = board_flash_cs_gpio_init();
	if(status != DRV_OK) return status;
	
	status = board_spi1_gpio_init();
	if(status != DRV_OK) return status;
	
	status = board_i2c1_gpio_init();
	if (status != DRV_OK) return status;

	status = board_usart1_gpio_init();
	if (status != DRV_OK) return status;

	status = board_usart2_gpio_init();
	if (status != DRV_OK) return status;

	status = board_tim1_gpio_init();
	if (status != DRV_OK) return status;

    return DRV_OK;
}


static drv_status_t board_flash_cs_gpio_init(void){
	
	const gpio_config_t config = {
		.port = BOARD_FLASH_CS_PORT,
		.pin_number = BOARD_FLASH_CS_PIN,
		.mode = gpio_mode_output,
		.output_type = gpio_push_pull,
		.pull = gpio_pull_none,
		.speed = gpio_speed_high,
		.alternate_function = 0U,
		.initial_output_high = true
};
	return gpio_init(&config);
}

/*
**********************************
					SPI
*/

static drv_status_t board_spi1_gpio_init(void){
	
	drv_status_t status;
	
	    /*
     * PB3 = SPI1_SCK, AF5.
     */
	
	gpio_config_t config = {
	
		.port = BOARD_SPI1_SCK_PORT,
		.pin_number = BOARD_SPI1_SCK_PIN,
		.mode = gpio_mode_alternate,
		.output_type = gpio_push_pull,
		.pull = gpio_pull_none,
		.speed = gpio_speed_very_high,
		.alternate_function = 5U,
		.initial_output_high = false
	};
	
	status = gpio_init(&config);
	if(status != DRV_OK) return status;
	
     /*
     * PB4 = SPI1_MISO, AF5.
     */
    config = (gpio_config_t)
    {
        .port                = BOARD_SPI1_MISO_PORT,
        .pin_number          = BOARD_SPI1_MISO_PIN,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_very_high,
        .alternate_function  = 5U,
        .initial_output_high = false
    };

    status = gpio_init(&config);

    if (status != DRV_OK)
    {
        return status;
    }

    /*
     * PB5 = SPI1_MOSI, AF5.
     */
    config = (gpio_config_t)
    {
        .port                = BOARD_SPI1_MOSI_PORT,
        .pin_number          = BOARD_SPI1_MOSI_PIN,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_very_high,
        .alternate_function  = 5U,
        .initial_output_high = false
    };
		
    return gpio_init(&config);
}


/*
**********************************
					I2C
*/

static drv_status_t board_i2c1_gpio_init(void)
{
    drv_status_t status;
    gpio_config_t config;

    /*
     * PB6 = I2C1_SCL, AF4.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOB,
        .pin_number          = 6U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_open_drain,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_high,
        .alternate_function  = 4U,
        .initial_output_high = false
    };

    status = gpio_init(&config);

    if (status != DRV_OK)
    {
        return status;
    }

    /*
     * PB7 = I2C1_SDA, AF4.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOB,
        .pin_number          = 7U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_open_drain,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_high,
        .alternate_function  = 4U,
        .initial_output_high = false
    };

    return gpio_init(&config);
}

/*
**********************************
					UART1
*/

static drv_status_t board_usart1_gpio_init(void)
{
    drv_status_t status;
    gpio_config_t config;

    /*
     * PA9 = USART1_TX, AF7.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOA,
        .pin_number          = 9U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_high,
        .alternate_function  = 7U,
        .initial_output_high = false
    };

    status = gpio_init(&config);

    if (status != DRV_OK)
    {
        return status;
    }

    /*
     * PA10 = USART1_RX, AF7.
     *
     * UART idle is high, so a pull-up helps keep RX in a defined
     * state if the external transmitter is disconnected.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOA,
        .pin_number          = 10U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_up,
        .speed               = gpio_speed_high,
        .alternate_function  = 7U,
        .initial_output_high = false
    };

    return gpio_init(&config);
}

/*
**********************************
					UART2
*/

static drv_status_t board_usart2_gpio_init(void)
{
    drv_status_t status;
    gpio_config_t config;

    /*
     * PA2 = USART2_TX, AF7.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOA,
        .pin_number          = 2U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_high,
        .alternate_function  = 7U,
        .initial_output_high = false
    };

    status = gpio_init(&config);

    if (status != DRV_OK)
    {
        return status;
    }

    /*
     * PA15 = USART2_RX, AF3.
     */
    config = (gpio_config_t)
    {
        .port                = GPIOA,
        .pin_number          = 15U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_up,
        .speed               = gpio_speed_high,
        .alternate_function  = 3U,
        .initial_output_high = false
    };

    return gpio_init(&config);
}


static drv_status_t board_tim1_gpio_init(void)
{
    const gpio_config_t config =
    {
        .port                = GPIOA,
        .pin_number          = 8U,
        .mode                = gpio_mode_alternate,
        .output_type         = gpio_push_pull,
        .pull                = gpio_pull_none,
        .speed               = gpio_speed_high,
        .alternate_function  = 1U,
        .initial_output_high = false
    };

    return gpio_init(&config);
}


