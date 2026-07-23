#ifndef BOARD_PINS_H
#define BOARD_PINS_H

#include "stm32l4xx.h"


/*
SPI1 SCK  = PB3
SPI1 MISO = PB4
SPI1 MOSI = PB5
SPI CS    = PA11
I2C1 SCL  = PB6
I2C1 SDA  = PB7

UART2_RX = PA15, AF3
UART2_TX = 
*/
/*
 * W25Q32 SPI flash
 */
#define BOARD_FLASH_CS_PORT       GPIOA
#define BOARD_FLASH_CS_PIN        11U

#define BOARD_SPI1_SCK_PORT       GPIOB
#define BOARD_SPI1_SCK_PIN        3U

#define BOARD_SPI1_MISO_PORT      GPIOB
#define BOARD_SPI1_MISO_PIN       4U

#define BOARD_SPI1_MOSI_PORT      GPIOB
#define BOARD_SPI1_MOSI_PIN       5U

/*
 * ADS1115 I2C
 */
#define BOARD_I2C1_SCL_PORT       GPIOB
#define BOARD_I2C1_SCL_PIN        6U

#define BOARD_I2C1_SDA_PORT       GPIOB
#define BOARD_I2C1_SDA_PIN        7U

/*
* USART2
* PA15 = USART2_RX, AF3.
*/

#endif