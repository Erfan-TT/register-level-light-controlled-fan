#ifndef __ADS1115_H
#define __ADS1115_H

#include "main.h"
#include <stdint.h>
#include "driver_status.h"

/*
ADS1115 Config register 16 bits :

Bit 15      OS // if the ADS is configures as single shot, by writing 1 to this bit, we start a conversion, and when reading it, if its zero it means its busy, and if its 1 it means the conversion is complete
Bits 14:12  MUX // we need it to be 100b ( A0 compared to GND )
Bits 11:9   PGA // we need 001 ( +- 4.096 volt full scale range, as we have 3.3 voltage divider, ( vdd = 3.3 )
Bit 8       MODE // equal to 1, single shot mode 
Bits 7:5    DR // data rate, lower data rate, slower but cleaner reading, higher data rate, faster but noisier. taking the middle, 100, 128 SPS, sample per second.
Bit 4       COMP_MODE 
Bit 3       COMP_POL
Bit 2       COMP_LAT
Bits 1:0    COMP_QUE // set to 11b, disable the comparator.

*/

#define ADS1115_I2C_ADDRESS         (0x48U) // ADS1115_ADDR_GND

/* Registers */
#define ADS1115_REG_CONVERSION  0x00
#define ADS1115_REG_CONFIG      0x01
#define ADS1115_REG_LO_THRESH   0x02
#define ADS1115_REG_HI_THRESH   0x03

/* Config bits */
#define ADS1115_OS_START        0x8000

#define ADS1115_MUX_AIN0_AIN1   0x0000
#define ADS1115_MUX_AIN0_AIN3   0x1000
#define ADS1115_MUX_AIN1_AIN3   0x2000
#define ADS1115_MUX_AIN2_AIN3   0x3000
#define ADS1115_MUX_AIN0_GND    0x4000
#define ADS1115_MUX_AIN1_GND    0x5000
#define ADS1115_MUX_AIN2_GND    0x6000
#define ADS1115_MUX_AIN3_GND    0x7000

#define ADS1115_PGA_6_144       0x0000
#define ADS1115_PGA_4_096       0x0200
#define ADS1115_PGA_2_048       0x0400
#define ADS1115_PGA_1_024       0x0600
#define ADS1115_PGA_0_512       0x0800
#define ADS1115_PGA_0_256       0x0A00

#define ADS1115_MODE_CONT       0x0000
#define ADS1115_MODE_SINGLE     0x0100

#define ADS1115_DR_8SPS         0x0000
#define ADS1115_DR_16SPS        0x0020
#define ADS1115_DR_32SPS        0x0040
#define ADS1115_DR_64SPS        0x0060
#define ADS1115_DR_128SPS       0x0080
#define ADS1115_DR_250SPS       0x00A0
#define ADS1115_DR_475SPS       0x00C0
#define ADS1115_DR_860SPS       0x00E0

#define ADS1115_COMP_DISABLE    0x0003

#define ADS1115_TIMEOUT_MS      100


drv_status_t ADS1115_Init();
drv_status_t ADS1115_ReadRaw(int16_t *raw);
drv_status_t ADS1115_ReadMilliVolts(uint16_t *mv);
drv_status_t ADS1115_Read12Bit(uint16_t *adc12);
drv_status_t ADS1115_Read_Both_MV_12Bit(uint16_t* mv, uint16_t* v12);


#endif