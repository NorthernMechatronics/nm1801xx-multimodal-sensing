/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2024, Northern Mechatronics, Inc.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>

#include <am_mcu_apollo.h>
#include <am_util.h>
#include <am_bsp.h>

#include "bq2515x_hal.h"

#define BQ2515X_IOM_MODULE  (5)

static void *iom_handle;
static uint8_t dev_addr;

static am_hal_iom_config_t iom_i2c_config = 
{
    .eInterfaceMode = AM_HAL_IOM_I2C_MODE,
    .ui32ClockFreq = AM_HAL_IOM_100KHZ,
};

int8_t bq2515x_interface_init(struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    if (dev == NULL)
    {
        return BQ2515X_INTF_RET_FAIL;
    }

    dev_addr = BQ2515X_I2C_ADDR;
    dev->read = bq2515x_i2c_read;
    dev->write = bq2515x_i2c_write;
    dev->read_nce = bq2515x_nce_read;
    dev->write_nce = bq2515x_nce_write;
    dev->delay_ms = bq2515x_delay_ms;
    dev->intf_ptr = &dev_addr;
    
    am_hal_iom_initialize(BQ2515X_IOM_MODULE, &iom_handle);
    am_hal_iom_power_ctrl(iom_handle, AM_HAL_SYSCTRL_WAKE, false);
    am_hal_iom_configure(iom_handle, &iom_i2c_config);
    am_hal_iom_enable(iom_handle);
    
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_SDA, g_AM_BSP_GPIO_BATT_CHR_SDA);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_SCL, g_AM_BSP_GPIO_BATT_CHR_SCL);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nLP, g_AM_BSP_GPIO_BATT_CHR_nLP);
    am_hal_gpio_state_write(AM_BSP_GPIO_BATT_CHR_nLP, AM_HAL_GPIO_OUTPUT_SET);
    dev->delay_ms(BQ2515X_TLP_EXIT_I2C_MS);

    return status;
}

int8_t bq2515x_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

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

    status = am_hal_iom_blocking_transfer(iom_handle, &transaction);

    return status;
}

int8_t bq2515x_i2c_write(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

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

    status = am_hal_iom_blocking_transfer(iom_handle, &transaction);

    return status;
}

int8_t bq2515x_gpio_init()
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nCE, g_AM_BSP_GPIO_BATT_CHR_nCE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nPG, g_AM_BSP_GPIO_BATT_CHR_nPG);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nINT, g_AM_BSP_GPIO_BATT_CHR_nINT);
    am_hal_gpio_state_write(AM_BSP_GPIO_BATT_CHR_nCE, AM_HAL_GPIO_OUTPUT_SET);

    return BQ2515X_INTF_RET_SUCCESS;
}

int8_t bq2515x_gpio_deinit()
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nINT, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nPG, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nCE, g_AM_HAL_GPIO_DISABLE);

    return BQ2515X_INTF_RET_SUCCESS;
}

int8_t bq2515x_nce_read(uint8_t *state, void *intf_ptr)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t value = 0;

    *state = 0;
    am_hal_gpio_state_read(AM_BSP_GPIO_BATT_CHR_nCE, AM_HAL_GPIO_OUTPUT_READ, &value);
    *state = value;

    return status;
}

int8_t bq2515x_nce_write(uint8_t state, void *intf_ptr)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    am_hal_gpio_state_write(AM_BSP_GPIO_BATT_CHR_nCE, state ? AM_HAL_GPIO_OUTPUT_SET : AM_HAL_GPIO_OUTPUT_CLEAR);

    return status;
}

int8_t bq2515x_interface_deinit(struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    if (dev == NULL)
    {
        return BQ2515X_INTF_RET_FAIL;
    }

    am_hal_gpio_state_write(AM_BSP_GPIO_BATT_CHR_nLP, AM_HAL_GPIO_OUTPUT_CLEAR);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nLP, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_SDA, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_SCL, g_AM_HAL_GPIO_DISABLE);

    am_hal_iom_disable(iom_handle);
    am_hal_iom_power_ctrl(iom_handle, AM_HAL_SYSCTRL_DEEPSLEEP, false);
    am_hal_iom_uninitialize(iom_handle);

    return status;
}

int8_t bq2515x_int_register_handler(bq2515x_handler_t handler)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    am_hal_gpio_interrupt_register(AM_BSP_GPIO_BATT_CHR_nINT, handler);

    return status;
}

int8_t bq2515x_int_enable(void)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    AM_HAL_GPIO_MASKCREATE(sMasknInt);
    AM_HAL_GPIO_MASKBIT(psMasknInt, AM_BSP_GPIO_BATT_CHR_nINT);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nINT, g_AM_BSP_GPIO_BATT_CHR_nINT);
    am_hal_gpio_interrupt_clear(psMasknInt);
    am_hal_gpio_interrupt_enable(psMasknInt);
    NVIC_EnableIRQ(GPIO_IRQn);

    return status;
}

int8_t bq2515x_int_disable(void)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    AM_HAL_GPIO_MASKCREATE(sMasknInt);
    AM_HAL_GPIO_MASKBIT(psMasknInt, AM_BSP_GPIO_BATT_CHR_nINT);
    am_hal_gpio_interrupt_disable(psMasknInt);
    am_hal_gpio_interrupt_clear(psMasknInt);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nINT, g_AM_HAL_GPIO_DISABLE);

    return status;
}

int8_t bq2515x_pg_register_handler(bq2515x_handler_t handler)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    am_hal_gpio_interrupt_register(AM_BSP_GPIO_BATT_CHR_nPG, handler);

    return status;
}

int8_t bq2515x_pg_enable(void)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    AM_HAL_GPIO_MASKCREATE(sMasknPG);
    AM_HAL_GPIO_MASKBIT(psMasknPG, AM_BSP_GPIO_BATT_CHR_nPG);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nPG, g_AM_BSP_GPIO_BATT_CHR_nPG);
    am_hal_gpio_interrupt_clear(psMasknPG);
    am_hal_gpio_interrupt_enable(psMasknPG);
    NVIC_EnableIRQ(GPIO_IRQn);

    return status;
}

int8_t bq2515x_pg_disable(void)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    AM_HAL_GPIO_MASKCREATE(sMasknPG);
    AM_HAL_GPIO_MASKBIT(psMasknPG, AM_BSP_GPIO_BATT_CHR_nPG);
    am_hal_gpio_interrupt_disable(psMasknPG);
    am_hal_gpio_interrupt_clear(psMasknPG);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_BATT_CHR_nPG, g_AM_HAL_GPIO_DISABLE);

    return status;
}

void bq2515x_delay_ms(uint32_t delay)
{
    am_util_delay_ms(delay);
}
