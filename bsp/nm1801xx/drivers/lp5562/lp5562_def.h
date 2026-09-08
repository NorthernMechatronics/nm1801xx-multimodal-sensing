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
#ifndef _LP5562TMX_DEF_H_
#define _LP5562TMX_DEF_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LP5562_PROGRAM_LENGTH   32
#define LP5562_MAX_LEDS         4

/* ENABLE Register 00h */
#define LP5562_REG_ENABLE       0x00
#define LP5562_EXEC_ENG1_M      0x30
#define LP5562_EXEC_ENG2_M      0x0C
#define LP5562_EXEC_ENG3_M      0x03
#define LP5562_EXEC_M           0x3F
#define LP5562_MASTER_ENABLE    0x40    /* Chip master enable */
#define LP5562_LOGARITHMIC_PWM  0x80    /* Logarithmic PWM adjustment */
#define LP5562_EXEC_RUN         0x2A
#define LP5562_ENABLE_DEFAULT   \
    (LP5562_MASTER_ENABLE | LP5562_LOGARITHMIC_PWM)
#define LP5562_ENABLE_RUN_PROGRAM   \
    (LP5562_ENABLE_DEFAULT | LP5562_EXEC_RUN)

/* OPMODE Register 01h */
#define LP5562_REG_OP_MODE      0x01
#define LP5562_MODE_ENG1_M      0x30
#define LP5562_MODE_ENG2_M      0x0C
#define LP5562_MODE_ENG3_M      0x03
#define LP5562_LOAD_ENG1        0x10
#define LP5562_LOAD_ENG2        0x04
#define LP5562_LOAD_ENG3        0x01
#define LP5562_RUN_ENG1         0x20
#define LP5562_RUN_ENG2         0x08
#define LP5562_RUN_ENG3         0x02
#define LP5562_ENG1_IS_LOADING(mode)    \
    ((mode & LP5562_MODE_ENG1_M) == LP5562_LOAD_ENG1)
#define LP5562_ENG2_IS_LOADING(mode)    \
    ((mode & LP5562_MODE_ENG2_M) == LP5562_LOAD_ENG2)
#define LP5562_ENG3_IS_LOADING(mode)    \
    ((mode & LP5562_MODE_ENG3_M) == LP5562_LOAD_ENG3)

/* BRIGHTNESS Registers */
#define LP5562_REG_R_PWM        0x04
#define LP5562_REG_G_PWM        0x03
#define LP5562_REG_B_PWM        0x02
#define LP5562_REG_W_PWM        0x0E

/* CURRENT Registers */
#define LP5562_REG_R_CURRENT    0x07
#define LP5562_REG_G_CURRENT    0x06
#define LP5562_REG_B_CURRENT    0x05
#define LP5562_REG_W_CURRENT    0x0F

/* CONFIG Register 08h */
#define LP5562_REG_CONFIG       0x08
#define LP5562_PWM_HF           0x40
#define LP5562_PWRSAVE_EN       0x20
#define LP5562_CLK_INT          0x01    /* Internal clock */
#define LP5562_DEFAULT_CFG      (LP5562_PWM_HF | LP5562_PWRSAVE_EN)

/* RESET Register 0Dh */
#define LP5562_REG_RESET        0x0D
#define LP5562_RESET            0xFF

/* PROGRAM ENGINE Registers */
#define LP5562_REG_PROG_MEM_ENG1    0x10
#define LP5562_REG_PROG_MEM_ENG2    0x30
#define LP5562_REG_PROG_MEM_ENG3    0x50

/* LEDMAP Register 70h */
#define LP5562_REG_ENG_SEL      0x70
#define LP5562_ENG_SEL_PWM      0x00
#define LP5562_ENG_FOR_RGB_M    0x3F
#define LP5562_ENG_SEL_RGB      0x1B    /* R:ENG1, G:ENG2, B:ENG3 */
#define LP5562_ENG_FOR_W_M      0xC0
#define LP5562_ENG1_FOR_W       0x40    /* W:ENG1 */
#define LP5562_ENG2_FOR_W       0x80    /* W:ENG2 */
#define LP5562_ENG3_FOR_W       0xC0    /* W:ENG3 */

/* Program Commands */
#define LP5562_CMD_DISABLE      0x00
#define LP5562_CMD_LOAD         0x15
#define LP5562_CMD_RUN          0x2A
#define LP5562_CMD_DIRECT       0x3F
#define LP5562_PATTERN_OFF      0x00

#ifndef LP5562_INTF_RET_TYPE
#define LP5562_INTF_RET_TYPE    uint32_t
#endif

#ifndef LP5562_INTF_RET_SUCCESS
#define LP5562_INTF_RET_SUCCESS (0)
#endif

typedef LP5562_INTF_RET_TYPE (*lp5562_read_fptr_t)(uint8_t reg_addr, uint8_t *reg_data, uint32_t length,
                                                   void *intf_ptr);
typedef LP5562_INTF_RET_TYPE (*lp5562_write_fptr_t)(uint8_t reg_addr, const uint8_t *reg_data, uint32_t length,
                                                   void *intf_ptr);
typedef void (*lp5562_delay_us_fptr_t)(uint32_t period);
typedef void (*lp5562_power_fptr_t)(uint32_t state);

struct lp5562_dev_s {
    void *intf_ptr;
    uint8_t addr;
    lp5562_read_fptr_t read;
    lp5562_write_fptr_t write;
    lp5562_delay_us_fptr_t delay_us;
    lp5562_power_fptr_t power;
    uint32_t intf_rslt;
};

#ifdef __cplusplus
}
#endif

#endif