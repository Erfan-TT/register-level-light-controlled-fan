#include "flash_log.h"
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include "main.h"

#include "board_pins.h"
#include "gpio_driver.h"
#include "spi_driver.h"
#include "uart_driver.h"


#define LOG_REC_SIZE          8U
#define LOG_MAGIC             0xAA
#define LOG_DUMMY             0xBB

#define flash_page_size       256U
#define flash_sector_size     4096U // smallest amount of bytes the flash erase at once
#define flash_total_size      0x00400000UL   // 4 MBytes for W25Q32BV


/* ---------------- Private state ---------------- */
static uint32_t g_wr_addr  = 0;
static uint16_t g_seq      = 0;
static uint8_t  g_page[flash_page_size];
static uint16_t g_page_off = 0;

/* ---------------- Private helpers ---------------- */
static uint8_t crc_xor(const uint8_t *p, uint8_t n)
{
    uint8_t c = 0;
    for (uint8_t i = 0; i < n; i++)
    {
        c ^= p[i];
    }
    return c;
}

// **********************MEMORY FUNCTIONS**************************
void flash_select(){
gpio_reset( BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN);
}

void flash_Deselect(){
gpio_set( BOARD_FLASH_CS_PORT, BOARD_FLASH_CS_PIN);
}
void flash_write_enable(){
uint8_t cmd = 0x06;
flash_select();
spi1_write( &cmd, 1, SPI_TIMEOUT_FOREVER);
flash_Deselect();
}


uint8_t flash_read_status(){

    uint8_t cmd = 0x05;
    uint8_t status = 0xFF;

    flash_select();
    spi1_write( &cmd, 1, SPI_TIMEOUT_FOREVER);
    spi1_read( &status, 1, SPI_TIMEOUT_FOREVER);
    flash_Deselect();

    return status;
}

void flash_wait_busy(){
	while(flash_read_status() & 0x01){}
}

void flash_sector_erase(uint32_t addr){

	    uint8_t tx[4];

    flash_write_enable();

    tx[0] = 0x20; /* Sector Erase 4KB */
    tx[1] = (uint8_t)(addr >> 16); // msb byte first
    tx[2] = (uint8_t)(addr >> 8);
    tx[3] = (uint8_t)(addr >> 0);

    flash_select();
    spi1_write( tx, 4, SPI_TIMEOUT_FOREVER);
    flash_Deselect();

    flash_wait_busy(); // wait until the flash erases.
}

void flash_page_program(uint32_t addr, uint8_t * data, uint16_t len){

 uint8_t hdr[4];

    if ((data == NULL) || (len == 0U))
        return;

    /* Must not cross 256-byte page boundary */
    if ((addr / flash_page_size) != ((addr + len - 1U) / flash_page_size))
        return;

    flash_write_enable();

    hdr[0] = 0x02; /* Page Program */
    hdr[1] = (uint8_t)(addr >> 16);
    hdr[2] = (uint8_t)(addr >> 8);
    hdr[3] = (uint8_t)(addr >> 0);

    flash_select();
    spi1_write( hdr, 4, SPI_TIMEOUT_FOREVER);
    spi1_write( (uint8_t *)data, len, SPI_TIMEOUT_FOREVER);
    flash_Deselect();

    flash_wait_busy();


}



void flash_read(uint32_t addr, uint8_t *buf, uint16_t len){
	
	    uint8_t hdr[4];

    if ((buf == NULL) || (len == 0U))
        return;

    hdr[0] = 0x03; /* Read Data */
    hdr[1] = (uint8_t)(addr >> 16);
    hdr[2] = (uint8_t)(addr >> 8);
    hdr[3] = (uint8_t)(addr >> 0);

    flash_select();
    spi1_write( hdr, 4, SPI_TIMEOUT_FOREVER);
    spi1_read( buf, len, SPI_TIMEOUT_FOREVER);
    flash_Deselect();
}


void Flash_ReadJEDEC(uint8_t *mfg, uint8_t *memtype, uint8_t *capacity)
{
    uint8_t cmd = 0x9F;
    uint8_t rx[3] = {0};

    flash_select();
    spi1_write( &cmd, 1, SPI_TIMEOUT_FOREVER);
    spi1_read( rx, 3, SPI_TIMEOUT_FOREVER);
    flash_Deselect();

    if (mfg)      *mfg      = rx[0];
    if (memtype)  *memtype  = rx[1];
    if (capacity) *capacity = rx[2];
}





// logging layer 

void FlashLog_Init(void)
{
    uint8_t mfg, mem, cap;
    Flash_ReadJEDEC(&mfg, &mem, &cap);

    memset(g_page, 0xFF, sizeof(g_page));
    g_wr_addr  = 0;
    g_seq      = 0;
    g_page_off = 0;
		char mmm[50];
		uint8_t n = snprintf(mmm,sizeof(mmm),"Flash JEDEC: %02X %02X %02X\r\n", mfg, mem, cap);
    uart_transmit(USART2, (uint8_t*)mmm, n, UART_TIMEOUT_FOREVER);
}

void FlashLog_Reset(void)
{
    flash_sector_erase(0);

    memset(g_page, 0xFF, sizeof(g_page));
    g_wr_addr  = 0;
    g_seq      = 0;
    g_page_off = 0;
		char s[50] = "# flash log reset\r\n";
		uart_transmit( USART2, (uint8_t*)s, (uint16_t)strlen(s), UART_TIMEOUT_FOREVER);
    
}



void FlashLog_Flush(void) // flush the page , whatever inside of it, into the memory.
{
    if (g_page_off == 0U)
        return;

    uint16_t remaining = g_page_off;
    uint16_t src_off   = 0;

    while (remaining > 0U)
    {
        /* erase sector when entering a new 4KB sector */
        if ((g_wr_addr % flash_sector_size) == 0U)
        {
            flash_sector_erase(g_wr_addr);
        }

        uint16_t page_space = flash_page_size - (uint16_t)(g_wr_addr % flash_page_size);
        uint16_t chunk = (remaining < page_space) ? remaining : page_space;

        flash_page_program(g_wr_addr, &g_page[src_off], chunk);

        g_wr_addr  += chunk;
        src_off    += chunk;
        remaining  -= chunk;

        if (g_wr_addr >= (flash_total_size - flash_page_size))
        {
            FlashLog_Reset();
            return;
        }
    }

    memset(g_page, 0xFF, sizeof(g_page));
    g_page_off = 0;
}

void FlashLog_Append(uint16_t adc, uint8_t state)
{
    uint8_t rec[LOG_REC_SIZE];

    rec[0] = LOG_MAGIC;
    rec[1] = (uint8_t)(g_seq & 0xFF);
    rec[2] = (uint8_t)((g_seq >> 8) & 0xFF);
    rec[3] = (uint8_t)(adc & 0xFF);
    rec[4] = (uint8_t)((adc >> 8) & 0xFF);
    rec[5] = state;
    rec[6] = crc_xor(rec, 6);
    rec[7] = LOG_DUMMY;

    if ((g_page_off + LOG_REC_SIZE) > flash_page_size)
    {
        FlashLog_Flush();
    }

    memcpy(&g_page[g_page_off], rec, LOG_REC_SIZE);
    g_page_off += LOG_REC_SIZE;
    g_seq++;

    if (g_page_off == flash_page_size)
    {
        FlashLog_Flush();
    }
}


/* ---------------- Log record ----------------
   8 bytes:
   [0] MAGIC
   [1] SEQ_L
   [2] SEQ_H
   [3] ADC_L
   [4] ADC_H
   [5] STATE
   [6] CRCxor
   [7] DUMMY
*/

void FlashLog_DumpUART(void)
{
    uint8_t rec[LOG_REC_SIZE];
    uint32_t addr = 0;

    /* flush RAM buffer first so latest samples are included */
    FlashLog_Flush();
		char ss[50] = "src,seq,adc,state,crc_ok\r\n";
    uart_transmit(USART2, (uint8_t *)ss, (uint16_t) strlen(ss), SPI_TIMEOUT_FOREVER);

    while ((addr + LOG_REC_SIZE) <= g_wr_addr)
    {
        uint16_t seq;
        uint16_t adc;
        uint8_t  state;
        uint8_t  crc_ok;
				char statee[20];
        flash_read(addr, rec, LOG_REC_SIZE);
        addr += LOG_REC_SIZE;

        if (rec[0] != LOG_MAGIC)
        {
            continue;
        }

        seq   = (uint16_t)rec[1] | ((uint16_t)rec[2] << 8);
        adc   = (uint16_t)rec[3] | ((uint16_t)rec[4] << 8);
        state = rec[5];
				
				switch(state) {
					case 0:
						snprintf(statee, sizeof(statee), "IDLE");
						break;
					case 1:
						snprintf(statee, sizeof(statee), "ON");
						break;
					case 2: 
						snprintf(statee, sizeof(statee), "READOUT");
						break;
					case 3: 
						snprintf(statee, sizeof(statee), "OFF");
						break;
					default: 
						snprintf(statee, sizeof(statee), "error");
					
				}
        crc_ok = (crc_xor(rec, 6) == rec[6]) ? 1U : 0U;
			snprintf(ss,sizeof(ss),"FLASH,%u,%u,%s,%u\r\n", seq, adc, statee, crc_ok);
			uart_transmit(USART2, (uint8_t *)ss, (uint16_t) strlen(ss), SPI_TIMEOUT_FOREVER);
			}

				snprintf(ss,sizeof(ss),"# dump_done\r\n");    
				uart_transmit(USART2, (uint8_t *)ss, (uint16_t) strlen(ss), SPI_TIMEOUT_FOREVER);
}


uint32_t FlashLog_GetWriteAddress(void)
{
    return g_wr_addr;
}

uint16_t FlashLog_GetSequence(void)
{
    return g_seq;
}

