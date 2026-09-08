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
#ifndef _BQ2515X_DEFS_H_
#define _BQ2515X_DEFS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef __KERNEL__
#define BIT(nr) (1UL << (nr))
#endif

#define BQ2515X_STAT0          0x00
#define BQ2515X_STAT1          0x01
#define BQ2515X_STAT2          0x02
#define BQ2515X_FLAG0          0x03
#define BQ2515X_FLAG1          0x04
#define BQ2515X_FLAG2          0x05
#define BQ2515X_FLAG3          0x06
#define BQ2515X_MASK0          0x07
#define BQ2515X_MASK1          0x08
#define BQ2515X_MASK2          0x09
#define BQ2515X_MASK3          0x0a
#define BQ2515X_VBAT_CTRL      0x12
#define BQ2515X_ICHG_CTRL      0x13
#define BQ2515X_PCHRGCTRL      0x14
#define BQ2515X_TERMCTRL       0x15
#define BQ2515X_BUVLO          0x16
#define BQ2515X_CHARGERCTRL0   0x17
#define BQ2515X_CHARGERCTRL1   0x18
#define BQ2515X_ILIMCTRL       0x19
#define BQ2515X_LDOCTRL        0x1d
#define BQ2515X_MRCTRL         0x30
#define BQ2515X_ICCTRL0        0x35
#define BQ2515X_ICCTRL1        0x36
#define BQ2515X_ICCTRL2        0x37
#define BQ2515X_ADCCTRL0       0x40
#define BQ2515X_ADCCTRL1       0x41
#define BQ2515X_ADC_VBAT_M     0x42
#define BQ2515X_ADC_VBAT_L     0x43
#define BQ2515X_ADC_TS_M       0x44
#define BQ2515X_ADC_TS_L       0x45
#define BQ2515X_ADC_ICHG_M     0x46
#define BQ2515X_ADC_ICHG_L     0x47
#define BQ2515X_ADC_ADCIN_M    0x48
#define BQ2515X_ADC_ADCIN_L    0x49
#define BQ2515X_ADC_VIN_M      0x4a
#define BQ2515X_ADC_VIN_L      0x4b
#define BQ2515X_ADC_PMID_M     0x4c
#define BQ2515X_ADC_PMID_L     0x4d
#define BQ2515X_ADC_IIN_M      0x4e
#define BQ2515X_ADC_IIN_L      0x4f
#define BQ2515X_ADC_COMP1_M    0x52
#define BQ2515X_ADC_COMP1_L    0X53
#define BQ2515X_ADC_COMP2_M    0X54
#define BQ2515X_ADC_COMP2_L    0x55
#define BQ2515X_ADC_COMP3_M    0x56
#define BQ2515X_ADC_COMP3_L    0x57
#define BQ2515X_ADC_READ_EN    0x58
#define BQ2515X_TS_FASTCHGCTRL 0x61
#define BQ2515X_TS_COLD        0x62
#define BQ2515X_TS_COOL        0x63
#define BQ2515X_TS_WARM        0x64
#define BQ2515X_TS_HOT         0x65
#define BQ2515X_DEVICE_ID      0x6f

#define BQ2515X_DEFAULT_ICHG_UA       100000
#define BQ25150_DEFAULT_ILIM_UA       100000
#define BQ25155_DEFAULT_ILIM_UA       500000
#define BQ2515X_DEFAULT_VBAT_REG_UV   4200000
#define BQ2515X_DEFAULT_IPRECHARGE_UA 2500

#define BQ2515X_DIVISOR                    65536
#define BQ2515X_VBAT_BASE_VOLT             3600000
#define BQ2515X_VBAT_REG_MAX               4600000
#define BQ2515X_VBAT_REG_MIN               3600000
#define BQ2515X_VBAT_STEP_UV               10000
#define BQ2515X_UV_FACTOR                  1000000
#define BQ2515X_VBAT_MULTIPLIER            6
#define BQ2515X_ICHG_DIVISOR               52429
#define BQ2515X_ICHG_CURR_STEP_THRESH_UA   318750
#define BQ2515X_ICHG_MIN_UA                0
#define BQ2515X_ICHG_MAX_UA                500000
#define BQ2515X_ICHG_RNG_1B0_UA            1250
#define BQ2515X_ICHG_RNG_1B1_UA            2500
#define BQ2515X_VLOWV_SEL_1B0_UV           3000000
#define BQ2515X_VLOWV_SEL_1B1_UV           2800000
#define BQ2515X_PRECHRG_ICHRG_RNGE_1875_UA 18750
#define BQ2515X_PRECHRG_ICHRG_RNGE_3750_UA 37500
#define BQ2515X_TWAKE2_MIN_US              1700000
#define BQ2515X_TWAKE2_MAX_US              2300000
#define BQ2515X_TLP_EXIT_I2C_MS            3
#define BQ2515X_ADC_SPEED_MS               23

#define BQ2515X_ILIM_150MA     0x2
#define BQ2515X_ILIM_MASK      0x7
#define BQ2515X_ILIM_MIN       50000
#define BQ2515X_ILIM_MAX       600000
#define BQ2515X_HEALTH_MASK    0xf
#define BQ2515X_ICHGRNG_MASK   0x80
#define BQ2515X_STAT0_MASK     0x0f
#define BQ2515X_STAT1_MASK     0x1f
#define BQ2515X_SAFETY_TIMER_MASK 0x06
#define BQ2515X_PRECHARGE_MASK 0x1f

#define BQ2515X_ADC_CONV_DELAY_MS   30

#define BQ2515X_ADC_CONV_START   BIT(5)

#define BQ2515X_TS_HOT_STAT      BIT(0)
#define BQ2515X_TS_WARM_STAT     BIT(1)
#define BQ2515X_TS_COOL_STAT     BIT(2)
#define BQ2515X_TS_COLD_STAT     BIT(3)
#define BQ2515X_SAFETY_TIMER_EXP BIT(5)
#define BQ2515X_ADC_READY        BIT(7)

#define BQ2515X_EN_VBAT_READ BIT(3)
#define BQ2515X_EN_ICHG_READ BIT(5)

#define BQ2515X_VIN_GOOD     BIT(0)
#define BQ2515X_CHRG_DONE    BIT(5)
#define BQ2515X_CV_CHRG_MODE BIT(6)

#define BQ2515X_VIN_OVP_FAULT_STAT BIT(7)

#define BQ2515X_WATCHDOG_DISABLE BIT(4)

#define BQ2515X_ICHARGE_RANGE BIT(7)

#define BQ2515X_VLOWV_SEL BIT(5)

#define BQ2515X_CHARGER_DISABLE BIT(0)

#define BQ2515X_HWRESET_14S_WD BIT(1)

#define BQ2515X_EN_SHIP_MODE    BIT(7)
#define BQ2515X_GLOBAL_INT_MASK BIT(2)
#define BQ2515X_HW_RESET        BIT(1)
#define BQ2515X_SW_RESET        BIT(0)

#define BQ2515X_I2C_ADDR (0x6B)

#ifndef BQ2515X_INTF_RET_SUCCESS
#define BQ2515X_INTF_RET_SUCCESS (0)
#endif

#ifndef BQ2515X_INTF_RET_FAIL
#define BQ2515X_INTF_RET_FAIL (-1)
#endif

enum bq2515x_charging_status
{
    BQ2515X_CHRG_STAT_DISCHARGING,
    BQ2515X_CHRG_STAT_CHARGING,
    BQ2515X_CHRG_STAT_NOT_CHARGING,
    BQ2515X_CHRG_STAT_FULL,
    BQ2515X_CHRG_STAT_UNKNOWN,
    BQ2515X_CHRG_STAT_MAX,
};

enum bq2515x_health
{
    BQ2515X_HEALTH_GOOD,
    BQ2515X_HEALTH_HOT,
    BQ2515X_HEALTH_WARM,
    BQ2515X_HEALTH_COOL,
    BQ2515X_HEALTH_COLD,
    BQ2515X_HEALTH_OVERVOLTAGE,
    BQ2515X_HEALTH_SAFETY_TIMER_EXPIRE,
    BQ2515X_HEALTH_UNKNOWN,
};

extern const char *bq2515x_charging_status_string[BQ2515X_CHRG_STAT_MAX];

typedef int8_t (*bq2515x_read_fptr_t)(uint8_t reg_addr,
                                        uint8_t *reg_data,
                                        uint32_t length,
                                        void *intf_ptr);
typedef int8_t (*bq2515x_write_fptr_t)(uint8_t reg_addr,
                                        uint8_t *reg_data,
                                        uint32_t length,
                                        void *intf_ptr);
typedef int8_t (*bq2515x_read_nce_fptr_t)(uint8_t *value, void *intf_ptr);
typedef int8_t (*bq2515x_write_nce_fptr_t)(uint8_t value, void *intf_ptr);

typedef void (*bq2515x_handler_t)(void);
typedef void (*bq2515x_delay_t)(uint32_t);

struct bq2515x_dev_s
{
    uint8_t chip_id;
    void *intf_ptr;
    bq2515x_read_fptr_t read;
    bq2515x_write_fptr_t write;
    bq2515x_read_nce_fptr_t read_nce;
    bq2515x_write_nce_fptr_t write_nce;
    bq2515x_delay_t delay_ms;
    int8_t intf_rslt;
    uint8_t info_msg;
};

#ifdef __cplusplus
}
#endif

#endif
