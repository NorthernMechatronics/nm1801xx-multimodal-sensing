/**
 * Copyright (C) 2023 Bosch Sensortec GmbH. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include <am_mcu_apollo.h>
#include <am_util.h>
#include <am_bsp.h>

#include "bme68x.h"
#include "bme68x_hal.h"

/******************************************************************************/
/*!                 Macro definitions                                         */
/*! BME68X shuttle board ID */
#define BME68X_SHUTTLE_ID  0x93
#define BME68X_IOM_MODULE  (1)

/******************************************************************************/
/*!                Static variable definition                                 */
static void    *iom_handle;
static uint8_t dev_addr;

static am_hal_iom_config_t iom_i2c_config =
{
    .eInterfaceMode  = AM_HAL_IOM_I2C_MODE,
    .ui32ClockFreq   = AM_HAL_IOM_400KHZ,
};

/******************************************************************************/
/*!                User interface functions                                   */

/*!
 * I2C read function map to COINES platform
 */
BME68X_INTF_RET_TYPE bme68x_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    am_hal_iom_transfer_t  transaction;
    uint8_t device_addr = *(uint8_t*)intf_ptr;

    transaction.uPeerInfo.ui32I2CDevAddr = device_addr;
    transaction.ui8Priority = 1;
    transaction.eDirection = AM_HAL_IOM_RX;
    transaction.ui32InstrLen = 1;
    transaction.ui32Instr = reg_addr;
    transaction.ui32NumBytes = len;
    transaction.pui32RxBuffer = (uint32_t *)reg_data;
    transaction.ui8RepeatCount = 0;
    transaction.ui32PauseCondition = 0;
    transaction.ui32StatusSetClr = 0;
    transaction.bContinue = false;

    return am_hal_iom_blocking_transfer(iom_handle, &transaction);
}

/*!
 * I2C write function map to COINES platform
 */
BME68X_INTF_RET_TYPE bme68x_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    am_hal_iom_transfer_t  transaction;
    uint8_t device_addr = *(uint8_t*)intf_ptr;

    transaction.uPeerInfo.ui32I2CDevAddr = device_addr;
    transaction.ui8Priority = 1;
    transaction.eDirection = AM_HAL_IOM_TX;
    transaction.ui32InstrLen = 1;
    transaction.ui32Instr = reg_addr;
    transaction.ui32NumBytes = len;
    transaction.pui32TxBuffer = (uint32_t *)reg_data;
    transaction.ui8RepeatCount = 0;
    transaction.ui32PauseCondition = 0;
    transaction.ui32StatusSetClr = 0;
    transaction.bContinue = false;

    return am_hal_iom_blocking_transfer(iom_handle, &transaction);
}

/*!
 * SPI read function map to COINES platform
 */
BME68X_INTF_RET_TYPE bme68x_spi_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    uint8_t device_addr = *(uint8_t*)intf_ptr;

    (void)intf_ptr;

    return 0;
}

/*!
 * SPI write function map to COINES platform
 */
BME68X_INTF_RET_TYPE bme68x_spi_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    uint8_t device_addr = *(uint8_t*)intf_ptr;

    (void)intf_ptr;

    return 0;
}

/*!
 * Delay function map to COINES platform
 */
void bme68x_delay_us(uint32_t period, void *intf_ptr)
{
    (void)intf_ptr;
    am_util_delay_us(period);
}

void bme68x_check_rslt(const char api_name[], int8_t rslt)
{
    switch (rslt)
    {
        case BME68X_OK:

            /* Do nothing */
            break;
        case BME68X_E_NULL_PTR:
            am_util_stdio_printf("API name [%s]  Error [%d] : Null pointer\r\n", api_name, rslt);
            break;
        case BME68X_E_COM_FAIL:
            am_util_stdio_printf("API name [%s]  Error [%d] : Communication failure\r\n", api_name, rslt);
            break;
        case BME68X_E_INVALID_LENGTH:
            am_util_stdio_printf("API name [%s]  Error [%d] : Incorrect length parameter\r\n", api_name, rslt);
            break;
        case BME68X_E_DEV_NOT_FOUND:
            am_util_stdio_printf("API name [%s]  Error [%d] : Device not found\r\n", api_name, rslt);
            break;
        case BME68X_E_SELF_TEST:
            am_util_stdio_printf("API name [%s]  Error [%d] : Self test error\r\n", api_name, rslt);
            break;
        case BME68X_W_NO_NEW_DATA:
            am_util_stdio_printf("API name [%s]  Warning [%d] : No new data found\r\n", api_name, rslt);
            break;
        default:
            am_util_stdio_printf("API name [%s]  Error [%d] : Unknown error code\r\n", api_name, rslt);
            break;
    }
}

int8_t bme68x_interface_init(struct bme68x_dev *bme, uint8_t intf)
{
    int8_t rslt = BME68X_OK;

    if (bme != NULL)
    {
        /* Bus configuration : I2C */
        if (intf == BME68X_I2C_INTF)
        {
            printf("I2C Interface\n");
            dev_addr = BME68X_I2C_ADDR_LOW;
            bme->read = bme68x_i2c_read;
            bme->write = bme68x_i2c_write;
            bme->intf = BME68X_I2C_INTF;

            am_hal_iom_initialize(BME68X_IOM_MODULE, &iom_handle);
            am_hal_iom_power_ctrl(iom_handle, AM_HAL_SYSCTRL_WAKE, false);
            am_hal_iom_configure(iom_handle, &iom_i2c_config);
            am_hal_iom_enable(iom_handle);

            am_hal_gpio_pinconfig(AM_BSP_GPIO_GAS_SDA, g_AM_BSP_GPIO_GAS_SDA);
            am_hal_gpio_pinconfig(AM_BSP_GPIO_GAS_SCL, g_AM_BSP_GPIO_GAS_SCL);
        }
        /* Bus configuration : SPI */
        else if (intf == BME68X_SPI_INTF)
        {
            printf("SPI Interface\n");
            dev_addr = 0;
            bme->read = bme68x_spi_read;
            bme->write = bme68x_spi_write;
            bme->intf = BME68X_SPI_INTF;
        }

        bme->delay_us = bme68x_delay_us;
        bme->intf_ptr = &dev_addr;
        bme->amb_temp = 25; /* The ambient temperature in deg C is used for defining the heater temperature */
    }
    else
    {
        rslt = BME68X_E_NULL_PTR;
    }

    return rslt;
}

void bme68x_interface_deinit(struct bme68x_dev *bme)
{
    if (bme)
    {
        if (bme->intf == BME68X_I2C_INTF)
        {
            am_hal_gpio_pinconfig(AM_BSP_GPIO_GAS_SDA, g_AM_HAL_GPIO_DISABLE);
            am_hal_gpio_pinconfig(AM_BSP_GPIO_GAS_SCL, g_AM_HAL_GPIO_DISABLE);

            am_hal_iom_disable(iom_handle);
            am_hal_iom_power_ctrl(iom_handle, AM_HAL_SYSCTRL_DEEPSLEEP, false);
            am_hal_iom_uninitialize(iom_handle);
        }
    }
}
