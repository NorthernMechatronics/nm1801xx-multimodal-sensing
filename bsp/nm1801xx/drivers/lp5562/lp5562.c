/*
 * BSD 3-Clause License
 *
 * Copyright (c) 2022, Northern Mechatronics, Inc.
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
#include <am_mcu_apollo.h>

#include "lp5562.h"
#include "lp5562_hal.h"

static void *pLedDriverHandle;

static void device_wait_opmode(struct lp5562_dev_s *dev)
{
    if (dev->delay_us)
    {
        dev->delay_us(250);
    }
}

static void device_wait_enable(struct lp5562_dev_s *dev)
{
    if (dev->delay_us)
    {
        dev->delay_us(550);
    }
}

static void device_reg_read(uint8_t reg, uint8_t *data, struct lp5562_dev_s *dev)
{
    if (dev->read)
    {
        dev->read(reg, data, 1, dev->intf_ptr);
    }
}

static void device_reg_write(uint8_t reg, uint8_t data, struct lp5562_dev_s *dev)
{
    if (dev->write)
    {
        dev->write(reg, &data, 1, dev->intf_ptr);
    }
}

static void device_update_bits(uint8_t reg, uint8_t mask, uint8_t val, struct lp5562_dev_s *dev)
{
    uint8_t buf;
    if (dev->read)
    {
        dev->read(reg, &buf, 1, dev->intf_ptr);
    }

    buf &= ~mask;
    buf |= val & mask;

    if (dev->read)
    {
        dev->write(reg, &buf, 1, dev->intf_ptr);
    }
}

static void device_engine_set(lp5562_engine_t engine, struct lp5562_dev_s *dev)
{
    uint8_t mask, val;
    switch(engine)
    {
    case LP5562TMX_ENG1:
        mask = LP5562_MODE_ENG1_M;
        val  = LP5562_LOAD_ENG1;
        break;

    case LP5562TMX_ENG2:
        mask = LP5562_MODE_ENG2_M;
        val  = LP5562_LOAD_ENG2;
        break;

    case LP5562TMX_ENG3:
        mask = LP5562_MODE_ENG3_M;
        val  = LP5562_LOAD_ENG3;
        break;
    }

    device_update_bits(LP5562_REG_OP_MODE, mask, val, dev);
    device_wait_opmode(dev);
}

void lp5562_init(struct lp5562_dev_s *dev)
{
    lp5562_interface_init(dev);
}

void lp5562_deinit(struct lp5562_dev_s *dev)
{
    lp5562_interface_deinit(dev);
}

void lp5562_pwrctrl(uint32_t state, struct lp5562_dev_s *dev)
{
    if (dev->power)
    {
        dev->power(state);
    }
}

void lp5562_enable(struct lp5562_dev_s *dev)
{
    uint8_t val;
    device_update_bits(LP5562_REG_ENABLE, LP5562_MASTER_ENABLE, LP5562_MASTER_ENABLE, dev);
    device_wait_enable(dev);
}

void lp5562_disable(struct lp5562_dev_s *dev)
{
    uint8_t val;
    device_update_bits(LP5562_REG_ENABLE, LP5562_MASTER_ENABLE, 0, dev);
}

void lp5562_channel_config(lp5562_channel_config_t *config, struct lp5562_dev_s *dev)
{
    device_reg_write(LP5562_REG_RESET, LP5562_RESET, dev);

    device_reg_write(LP5562_REG_OP_MODE, LP5562_CMD_DIRECT, dev);
    device_wait_opmode(dev);

    device_reg_write(LP5562_REG_R_CURRENT, config->current_r, dev);
    device_reg_write(LP5562_REG_G_CURRENT, config->current_g, dev);
    device_reg_write(LP5562_REG_B_CURRENT, config->current_b, dev);
    device_reg_write(LP5562_REG_W_CURRENT, config->current_w, dev);

    device_reg_write(LP5562_REG_R_PWM, config->level_r, dev);
    device_reg_write(LP5562_REG_G_PWM, config->level_g, dev);
    device_reg_write(LP5562_REG_B_PWM, config->level_b, dev);
    device_reg_write(LP5562_REG_W_PWM, config->level_w, dev);

    lp5562_enable(dev);

    device_reg_write(LP5562_REG_CONFIG, LP5562_CLK_INT, dev);
    device_reg_write(LP5562_REG_ENG_SEL, LP5562_ENG_SEL_PWM, dev);
    device_wait_opmode(dev);
}

void lp5562_program_load(lp5562_engine_t eng, const uint8_t *program, size_t size, struct lp5562_dev_s *dev)
{
    uint8_t addr;
    switch (eng)
    {
    case LP5562TMX_ENG1:
        addr = LP5562_REG_PROG_MEM_ENG1;
        break;

    case LP5562TMX_ENG2:
        addr = LP5562_REG_PROG_MEM_ENG2;
        break;

    case LP5562TMX_ENG3:
        addr = LP5562_REG_PROG_MEM_ENG3;
        break;

    default:
        return;
    }

    device_reg_write(LP5562_REG_ENG_SEL, LP5562_ENG_SEL_RGB, dev);
    device_engine_set(eng, dev);

    for (int i = 0; i < LP5562_PROGRAM_LENGTH; i++)
    {
        device_reg_write(addr + i, 0, dev);
    }

    for (int i = 0; i < size; i++)
    {
        device_reg_write(addr + i, program[i], dev);
    }
}

void lp5562_program_set_state(lp5562_program_state_t state, struct lp5562_dev_s *dev)
{
    uint8_t mode, exec;

    switch(state)
    {
    case LP5562TMX_PROGRAM_STATE_RUN:
        device_reg_read(LP5562_REG_OP_MODE, &mode, dev);
        device_reg_read(LP5562_REG_ENABLE, &exec, dev);

        if (LP5562_ENG1_IS_LOADING(mode)) {
            mode = (mode & ~LP5562_MODE_ENG1_M) | LP5562_RUN_ENG1;
            exec = (exec & ~LP5562_EXEC_ENG1_M) | LP5562_RUN_ENG1;
        }

        if (LP5562_ENG2_IS_LOADING(mode)) {
            mode = (mode & ~LP5562_MODE_ENG2_M) | LP5562_RUN_ENG2;
            exec = (exec & ~LP5562_EXEC_ENG2_M) | LP5562_RUN_ENG2;
        }

        if (LP5562_ENG3_IS_LOADING(mode)) {
            mode = (mode & ~LP5562_MODE_ENG3_M) | LP5562_RUN_ENG3;
            exec = (exec & ~LP5562_EXEC_ENG3_M) | LP5562_RUN_ENG3;
        }

        device_reg_write(LP5562_REG_OP_MODE, mode, dev);
        device_wait_opmode(dev);

        device_update_bits(LP5562_REG_ENABLE, LP5562_EXEC_M, exec, dev);

        device_wait_enable(dev);
        break;

    case LP5562TMX_PROGRAM_STATE_STOP:
    default:
        device_reg_write(LP5562_REG_OP_MODE, LP5562_CMD_DISABLE, dev);
        device_wait_opmode(dev);
    }
}

void lp5562_test_pattern(struct lp5562_dev_s *dev)
{
    device_reg_write(LP5562_REG_OP_MODE, LP5562_LOAD_ENG1, dev);

    // Ramp prescale=0 stepTime=3 sign=0 increment=7f
    device_reg_write(0x10, 0b00000011, dev); // 1st ramp command 8 MSB 0x037f
    device_reg_write(0x11, 0b01111111, dev); // 1st ramp command 8 LSB

    // Wait prescale=1 stepTime=13 sign=0 increment=0 (wait, dev)
    device_reg_write(0x12, 0b01001101, dev); // 1st wait command 8 MSB 0x4d00
    device_reg_write(0x13, 0b00000000, dev); // 1st wait command 8 LSB

    // Ramp prescale=0 stepTime=3 sign=1 increment=7f
    device_reg_write(0x14, 0b00000011, dev); // 2nd ramp command 8 MSB 0x03ff
    device_reg_write(0x15, 0b11111111, dev); // 2nd ramp command 8 LSB

    // Wait prescale=1 stepTime=32 sign=0 increment=0 (wait, dev)
    device_reg_write(0x16, 0b01100000, dev); // 2nd wait command 8 MSB 0x6000
    device_reg_write(0x17, 0b00000000, dev); // 2nd wait command 8 LSB

    device_reg_write(LP5562_REG_OP_MODE, LP5562_RUN_ENG1, dev);
    device_reg_write(LP5562_REG_ENABLE, 0b01100000, dev);
    device_reg_write(LP5562_REG_ENG_SEL, 0b00010101, dev);
}