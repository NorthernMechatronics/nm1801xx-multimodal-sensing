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
#ifndef _LP5562TMX_H_
#define _LP5562TMX_H_

#include <stddef.h>
#include "lp5562_def.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    LP5562TMX_ENG1 = 1,
    LP5562TMX_ENG2 = 2,
    LP5562TMX_ENG3 = 4,
} lp5562_engine_t;

typedef enum
{
    LP5562TMX_PROGRAM_STATE_STOP,
    LP5562TMX_PROGRAM_STATE_RUN
} lp5562_program_state_t;

typedef struct
{
    uint8_t current_r;
    uint8_t current_g;
    uint8_t current_b;
    uint8_t current_w;
    uint8_t level_r;
    uint8_t level_g;
    uint8_t level_b;
    uint8_t level_w;
} lp5562_channel_config_t;

void lp5562_init(struct lp5562_dev_s *dev);
void lp5562_deinit(struct lp5562_dev_s *dev);

void lp5562_pwrctrl(uint32_t state, struct lp5562_dev_s *dev);

void lp5562_enable(struct lp5562_dev_s *dev);
void lp5562_disable(struct lp5562_dev_s *dev);

void lp5562_channel_config(lp5562_channel_config_t *config, struct lp5562_dev_s *dev);

void lp5562_program_load(lp5562_engine_t eng, const uint8_t *program, size_t size, struct lp5562_dev_s *dev);
void lp5562_program_set_state(lp5562_program_state_t state, struct lp5562_dev_s *dev);

void lp5562_test_pattern(struct lp5562_dev_s *dev);

#ifdef __cplusplus
}
#endif

#endif
