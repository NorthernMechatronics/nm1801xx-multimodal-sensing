/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2025, Northern Mechatronics, Inc.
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

#include <am_mcu_apollo.h>
#include <am_bsp.h>
#include <am_util.h>

#include "lp5562.h"
#include "lp5562_hal.h"

#define LP5562_IOM_MODULE   5
#define LP5562_I2C_ADDR     0x30

LP5562_INTF_RET_TYPE lp5562_interface_init(struct lp5562_dev_s *dev)
{
    LP5562_INTF_RET_TYPE status = LP5562_INTF_RET_SUCCESS;

    am_hal_iom_config_t i2c_config =
    {
        .eInterfaceMode     = AM_HAL_IOM_I2C_MODE,
        .ui32ClockFreq      = AM_HAL_IOM_100KHZ,
        .ui32NBTxnBufLength = 0,
        .pNBTxnBuf = NULL,
    };

    dev->addr = LP5562_I2C_ADDR;
    dev->read = lp5562_i2c_read;
    dev->write = lp5562_i2c_write;
    dev->delay_us = lp5562_delay_us;
    dev->power = lp5562_power;

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nSIGHT_EN,  g_AM_BSP_GPIO_nSIGHT_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nSIGHT_EN, AM_HAL_GPIO_OUTPUT_SET);

    status = am_hal_iom_initialize(LP5562_IOM_MODULE, &(dev->intf_ptr));
    status = am_hal_iom_power_ctrl(dev->intf_ptr, AM_HAL_SYSCTRL_WAKE, false);
    status = am_hal_iom_configure(dev->intf_ptr, &i2c_config);
    status = am_hal_iom_enable(dev->intf_ptr);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_SIGHT_SCL,  g_AM_BSP_GPIO_SIGHT_SCL);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_SIGHT_SDA,  g_AM_BSP_GPIO_SIGHT_SDA);

    return status;
}

LP5562_INTF_RET_TYPE lp5562_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    LP5562_INTF_RET_TYPE status = LP5562_INTF_RET_SUCCESS;
    am_hal_iom_transfer_t  transaction;

    transaction.uPeerInfo.ui32I2CDevAddr = LP5562_I2C_ADDR;
    transaction.ui8Priority = 1;
    transaction.eDirection = AM_HAL_IOM_RX;
    transaction.ui32InstrLen = 1;
    transaction.ui32Instr = reg_addr;
    transaction.ui32NumBytes = 1;
    transaction.pui32RxBuffer = (uint32_t *)reg_data;
    transaction.ui8RepeatCount = 0;
    transaction.ui32PauseCondition = 0;
    transaction.ui32StatusSetClr = 0;
    transaction.bContinue = false;

    status = am_hal_iom_blocking_transfer(intf_ptr, &transaction);

    return status;
}

LP5562_INTF_RET_TYPE lp5562_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t len, void *intf_ptr)
{
    LP5562_INTF_RET_TYPE status = LP5562_INTF_RET_SUCCESS;
    am_hal_iom_transfer_t  transaction;

    transaction.uPeerInfo.ui32I2CDevAddr = LP5562_I2C_ADDR;
    transaction.ui8Priority = 1;
    transaction.eDirection = AM_HAL_IOM_TX;
    transaction.ui32InstrLen = 1;
    transaction.ui32Instr = reg_addr;
    transaction.ui32NumBytes = 1;
    transaction.pui32TxBuffer = (uint32_t *)reg_data;
    transaction.ui8RepeatCount = 0;
    transaction.ui32PauseCondition = 0;
    transaction.ui32StatusSetClr = 0;
    transaction.bContinue = false;

    status = am_hal_iom_blocking_transfer(intf_ptr, &transaction);

    return status;
}

void lp5562_delay_us(uint32_t period)
{
    am_util_delay_us(period);
}

void lp5562_check_rslt(const char api_name[], int8_t rslt)
{

}

void lp5562_interface_deinit(struct lp5562_dev_s *dev)
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_SIGHT_SCL,  g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_SIGHT_SDA,  g_AM_HAL_GPIO_DISABLE);

    am_hal_iom_disable(dev->intf_ptr);
    am_hal_iom_power_ctrl(dev->intf_ptr, AM_HAL_SYSCTRL_DEEPSLEEP,false);
    am_hal_iom_uninitialize(dev->intf_ptr);

    am_hal_gpio_state_write(AM_BSP_GPIO_nSIGHT_EN, AM_HAL_GPIO_OUTPUT_SET);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_nSIGHT_EN,  g_AM_HAL_GPIO_DISABLE);

    dev->read = NULL;
    dev->write = NULL;
    dev->delay_us = NULL;
    dev->power = NULL;
}

void lp5562_power(uint32_t state)
{
    am_hal_gpio_state_write(AM_BSP_GPIO_nSIGHT_EN, state ? AM_HAL_GPIO_OUTPUT_CLEAR : AM_HAL_GPIO_OUTPUT_SET);
}
