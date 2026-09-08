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

#include "lp5562.h"
#include "sight.h"

static struct lp5562_dev_s lp5562_dev;

void sight_init()
{
    lp5562_init(&lp5562_dev);
}

void sight_deinit(void)
{
    lp5562_deinit(&lp5562_dev);
}

void sight_power_set(uint32_t state)
{
    lp5562_pwrctrl(state, &lp5562_dev);
}

void sight_led_on(uint8_t r, uint8_t g, uint8_t b)
{
    lp5562_channel_config_t channel_config = {
        .current_r = r,
        .current_g = g,
        .current_b = b,
        .current_w = 0,
        .level_r = r,
        .level_g = g,
        .level_b = b,
        .level_w = 0,
    };

    lp5562_enable(&lp5562_dev);
    lp5562_channel_config(&channel_config, &lp5562_dev);
}

void sight_led_off()
{
    lp5562_channel_config_t channel_config = {
        .current_r = 0,
        .current_g = 0,
        .current_b = 0,
        .current_w = 0,
        .level_r = 0,
        .level_g = 0,
        .level_b = 0,
        .level_w = 0,
    };

    lp5562_channel_config(&channel_config, &lp5562_dev);
    lp5562_disable(&lp5562_dev);
}

void sight_channel_config(uint8_t brightness)
{
    lp5562_channel_config_t channel_config = {
        .current_r = brightness,
        .current_g = brightness,
        .current_b = brightness,
        .current_w = 0,
        .level_r = 0,
        .level_g = 0,
        .level_b = 0,
        .level_w = 0,
    };

    lp5562_channel_config(&channel_config, &lp5562_dev);
}

void sight_program_load(
    uint8_t *eng1, size_t eng1_size,
    uint8_t *eng2, size_t eng2_size,
    uint8_t *eng3, size_t eng3_size)
{
    if (eng1 && eng1_size > 0)
    {
        lp5562_program_load(LP5562TMX_ENG1, eng1, eng1_size, &lp5562_dev);
    }

    if (eng2 && eng2_size > 0)
    {
        lp5562_program_load(LP5562TMX_ENG2, eng2, eng2_size, &lp5562_dev);
    }

    if (eng3 && eng3_size > 0)
    {
        lp5562_program_load(LP5562TMX_ENG3, eng3, eng3_size, &lp5562_dev);
    }
}

void sight_led_program_execute(void)
{
    lp5562_program_set_state(LP5562TMX_PROGRAM_STATE_RUN, &lp5562_dev);
}

void sight_led_test(void)
{
    sight_power_set(1);
    sight_channel_config(15);
    lp5562_test_pattern(&lp5562_dev);
}