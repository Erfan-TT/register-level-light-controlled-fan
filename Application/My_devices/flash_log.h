#ifndef __flash_log_H
#define __flash_log_H
#include <stdint.h>



/* -------- Low-level flash -------- */
void     flash_select(void);   // sets the gpio pin connected to the CS pin of the flash to low ( RESET ) ( selecting it )
void     flash_Deselect(void); 
uint8_t  flash_read_status(void);
void     flash_wait_busy(void);
void     flash_write_enable(void);
void     Flash_ReadJEDEC(uint8_t *mfg, uint8_t *memtype, uint8_t *capacity);
void     flash_sector_erase(uint32_t addr);
void     flash_page_program(uint32_t addr, uint8_t *data, uint16_t len);
void     flash_read(uint32_t addr, uint8_t *buf, uint16_t len);

/* -------- Simple logger -------- */
void     FlashLog_Init(void);
void     FlashLog_Reset(void);
void     FlashLog_Append(uint16_t adc, uint8_t state);
void     FlashLog_Flush(void);
void     FlashLog_DumpUART(void);

/* -------- Helpers -------- */
uint32_t FlashLog_GetWriteAddress(void);
uint16_t FlashLog_GetSequence(void);




#endif