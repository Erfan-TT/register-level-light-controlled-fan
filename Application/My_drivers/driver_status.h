#ifndef DRIVER_STATUS_H
#define DRIVER_STATUS_H

typedef enum
{
    DRV_OK = 0,
    DRV_ERROR_PARAM,
    DRV_ERROR_TIMEOUT,
    DRV_ERROR_NACK,
    DRV_ERROR_BUS,
    DRV_ERROR_ARBITRATION, // when multiple masters in the I2C for instance, not used in this project.
    DRV_ERROR_OVERRUN, // Data was not read fast enough, and was overwritten. Can happen in UART< and other peripherals.
    DRV_ERROR_BUSY, // the peripheral is already busy.
    DRV_ERROR // general error
} drv_status_t;

#endif