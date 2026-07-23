#include "ADS1115.h"
#include <stdint.h>
#include "timebase.h"
#include "driver_status.h"
#include "i2c_driver.h"

uint16_t ADS1115_ReadConfig();
volatile drv_status_t statuss = DRV_OK;
volatile uint32_t err = 0;
/*
 * For PGA = ±4.096 V:
 * 1 bit = 4.096 V / 32768 = 0.000125 V = 125 uV
 *
 * If ADS1115 is powered from 3.3 V and your sensor divider is also 3.3 V:
 * max useful raw value around 3.3 V = 3.3 / 0.000125 = 26400
 */
#define ADS1115_LSB_UV          125U
#define ADS1115_SENSOR_VREF_MV  3300U
#define ADS1115_RAW_AT_3V3      26400U

static drv_status_t ADS1115_WriteRegister(
    uint8_t reg,
    uint16_t value)
{
    uint8_t data[3];

    data[0] = reg;
    data[1] = (uint8_t)(value >> 8);
    data[2] = (uint8_t)value;

    return i2c1_write(
        ADS1115_I2C_ADDRESS,
        data,
        3U,
        100U
    );
}


static drv_status_t ADS1115_ReadRegister(
    uint8_t reg,
    uint16_t *value)
{
    uint8_t data[2];
    drv_status_t status;

    if (value == NULL)
    {
        return DRV_ERROR_PARAM;
    }

    status = i2c1_write_read(
        ADS1115_I2C_ADDRESS,
        &reg,
        1U,
        data,
        2U,
        100U
    );

    if (status != DRV_OK)
    {
        return status;
    }

    *value = ((uint16_t)data[0] << 8U) |
             (uint16_t)data[1];

    return DRV_OK;
}

drv_status_t ADS1115_Init(void)
{
    uint16_t config;
    drv_status_t status;

    status = i2c1_probe(
        ADS1115_I2C_ADDRESS,
        100U
    );

    if (status != DRV_OK)
    {
        return status;
    }

    config =
        ADS1115_OS_START     |
        ADS1115_MUX_AIN0_GND |
        ADS1115_PGA_4_096    |
        ADS1115_MODE_CONT    |
        ADS1115_DR_128SPS    |
        ADS1115_COMP_DISABLE;

    status = ADS1115_WriteRegister(
        ADS1115_REG_CONFIG,
        config
    );

    if (status != DRV_OK)
    {
        return status;
    }
    /*
     * Wait for first conversion.
     * At 128 SPS, one conversion takes about 7.8 ms.
     */
   // HAL_Delay(10); // only for the first conversion to be sure its done
    /*
     * At 128 SPS, one conversion takes approximately 7.8 ms.
     */
    (void)timebase_delay_ms(10U);

    return DRV_OK;
}

drv_status_t ADS1115_ReadRaw(int16_t *raw)
{
    uint16_t reg_value;

     drv_status_t status = ADS1115_ReadRegister(ADS1115_REG_CONVERSION, &reg_value);

    if (status != DRV_OK)
    {
        return status;
    }

    *raw = (int16_t)reg_value;

    return DRV_OK;
}

drv_status_t ADS1115_ReadMilliVolts(uint16_t *mv)
{
    int16_t raw;

    drv_status_t status = ADS1115_ReadRaw(&raw);

    if (status != DRV_OK)
    {
        return status;
    }

    if (raw < 0)
    {
        raw = 0;
    }

    /*
     * millivolts = raw * 125 uV / 1000
     */
    uint32_t mv32 = ((uint32_t)raw * ADS1115_LSB_UV) / 1000U;

    if (mv32 > 3300U)
    {
        mv32 = 3300U;
    }

    *mv = (uint16_t)mv32;

    return DRV_OK;
}

drv_status_t ADS1115_Read12Bit(uint16_t *adc12)
{
    int16_t raw;

    drv_status_t status = ADS1115_ReadRaw(&raw);

    if (status != DRV_OK)
    {
        return status;
    }

    if (raw < 0)
    {
        raw = 0;
    }

    /*
     * Clamp at the expected 3.3 V max.
     * raw at 3.3 V is about 26400 with PGA ±4.096 V.
     */
    if ((uint16_t)raw > ADS1115_RAW_AT_3V3)
    {
        raw = ADS1115_RAW_AT_3V3;
    }

    /*
     * Convert ADS1115 raw value to STM32-like 12-bit value:
     * 0 V   -> 0
     * 3.3 V -> 4095
     */
    uint32_t scaled = ((uint32_t)raw * 4095U) / ADS1115_RAW_AT_3V3;

    *adc12 = (uint16_t)scaled;

    return DRV_OK;
}

drv_status_t ADS1115_Read_Both_MV_12Bit(uint16_t* mv, uint16_t* v12){
	
	if(mv == NULL || v12 == NULL) return DRV_ERROR_PARAM;

		int16_t raw;
	
	   drv_status_t status = ADS1115_ReadRaw(&raw);

    if (status != DRV_OK)
    {
        return status;
    }

    if (raw < 0)
    {
        raw = 0;
    }
		
    uint32_t mv32 = ((uint32_t)raw * ADS1115_LSB_UV) / 1000U;

    if (mv32 > 3300U)
    {
        mv32 = 3300U;
    }

   *mv  = (uint16_t)mv32;
		
    if ((uint16_t)raw > ADS1115_RAW_AT_3V3)
    {
        raw = ADS1115_RAW_AT_3V3;
    }

    uint32_t scaled = ((uint32_t)raw * 4095U) / ADS1115_RAW_AT_3V3;

    *v12 = (uint16_t)scaled;	
		
		
	return DRV_OK;
}