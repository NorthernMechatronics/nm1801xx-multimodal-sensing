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

#include "bq2515x.h"

#define BQ2515X_ILIM_LVL    (8)
static const int bq2515x_ilim_lvl_values[BQ2515X_ILIM_LVL] = {
	50000, 100000, 150000, 200000, 300000, 400000, 500000, 600000
};

const char *bq2515x_charging_status_string[BQ2515X_CHRG_STAT_MAX] = {
    "discharging",
    "charging",
    "not charging",
    "full",
    "unknown",
};

static void reg_update_bit(uint8_t *reg, uint8_t bit, uint8_t value)
{
    uint8_t mask = ~bit;
    *reg &= mask;
    *reg |= (value ? bit : 0);
}

static uint8_t adc_ready(struct bq2515x_dev_s *dev)
{
    uint8_t flag2, adcctrl0, delay;
    flag2 = 0;
    dev->read(BQ2515X_ADCCTRL0, &adcctrl0, 1, dev->intf_ptr);

    return ~(adcctrl0 & BIT(5));
}

int8_t bq2515x_init(struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t stats = 0, flags = 0;

    status = bq2515x_disable_watchdog_timers(dev);
    if (status)
    {
        return status;
    }

    status = bq2515x_set_const_charge_current(BQ2515X_DEFAULT_ICHG_UA, dev);
    if (status)
    {
        return status;
    }

    status = bq2515x_set_battery_reg(BQ2515X_DEFAULT_VBAT_REG_UV, dev);
    if (status)
    {
        return status;
    }

    status = bq2515x_set_precharge_current(BQ2515X_DEFAULT_IPRECHARGE_UA, dev);
    if (status)
    {
        return status;
    }

    status = bq2515x_read_and_clear_interrupt(&stats,&flags, dev);
    if (status)
    {
        return status;
    }

    // configure PMIC to enter shipmode if nMR is held low for 10 seconds
    uint8_t val;
    status = dev->read(BQ2515X_ICCTRL1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&val, 0xC0, 0x80);
    status = dev->write(BQ2515X_ICCTRL1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}

int8_t bq2515x_read_status(uint32_t *stats, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t val;

    *stats = 0;
    status = dev->read(BQ2515X_STAT2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    *stats |= val;

    status = dev->read(BQ2515X_STAT1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    *stats << 8;
    *stats |= val;

    status = dev->read(BQ2515X_STAT0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    *stats << 8;
    *stats |= val;

    return status;
}

int8_t bq2515x_read_and_clear_interrupt(uint32_t *stats, uint32_t *flags, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t stats_reg, flags_reg;
    uint8_t val;
    
    stats_reg = 0;
    status = dev->read(BQ2515X_STAT2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    stats_reg |= val;

    status = dev->read(BQ2515X_STAT1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    stats_reg <<= 8;
    stats_reg |= val;

    status = dev->read(BQ2515X_STAT0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    stats_reg <<= 8;
    stats_reg |= val;

    flags_reg = 0;
    status = dev->read(BQ2515X_FLAG3, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    flags_reg |= val;

    status = dev->read(BQ2515X_FLAG2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    flags_reg <<= 8;
    flags_reg |= val;

    status = dev->read(BQ2515X_FLAG1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    flags_reg <<= 8;
    flags_reg |= val;

    status = dev->read(BQ2515X_FLAG0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    flags_reg <<= 8;
    flags_reg |= val;

    *stats = stats_reg;
    *flags = flags_reg;

    return status;
}

int8_t bq2515x_disable_watchdog_timers(struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    uint8_t val;
    status = dev->read(BQ2515X_CHARGERCTRL0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&val, BQ2515X_WATCHDOG_DISABLE, BQ2515X_WATCHDOG_DISABLE);
    status = dev->write(BQ2515X_CHARGERCTRL0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_ICCTRL2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&val, BQ2515X_HWRESET_14S_WD, 0);
    status = dev->write(BQ2515X_ICCTRL2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}

int8_t bq2515x_adc_start_sampling(uint8_t channel, uint8_t interrupt, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t reg_code;
    uint32_t stats, flags;

    // Enable ADC channel for VBAT
    status = dev->read(BQ2515X_ADC_READ_EN, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&reg_code, channel, 1);
    status = dev->write(BQ2515X_ADC_READ_EN, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    // Set ADC parameters:
    //   2b00  read rate to manual
    //   1b0   no conversion, we trigger conversion after parameter setup
    //   2b00  24ms conversion speed 
    //   3b000 disable comparator
    reg_code = 0;
    status = dev->write(BQ2515X_ADCCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    // Set ADC Interrupt Mask
    reg_code = 0;
    status = dev->read(BQ2515X_MASK2, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&reg_code, BQ2515X_ADC_READY, interrupt ? 0 : 1);
    status = dev->write(BQ2515X_MASK2, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = bq2515x_read_and_clear_interrupt(&stats, &flags, dev);
    if (status)
    {
        return status;
    }

    // Trigger ADC conversion start
    status = dev->read(BQ2515X_ADCCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&reg_code, BQ2515X_ADC_CONV_START, 1);
    status = dev->write(BQ2515X_ADCCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
}

int8_t bq2515x_get_battery_voltage_blocking(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    uint8_t vbat_msb, vbat_lsb;
    uint32_t vbat_measurement;

    bq2515x_adc_start_sampling(BQ2515X_EN_VBAT_READ, 0, dev);
    dev->delay_ms(BQ2515X_ADC_CONV_DELAY_MS);

    vbat_msb = 0;
    vbat_lsb = 0;
    vbat_measurement = 0;
    status = dev->read(BQ2515X_ADC_VBAT_M, &vbat_msb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_ADC_VBAT_L, &vbat_lsb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    vbat_measurement = (vbat_msb << 8) | vbat_lsb;
    vbat_measurement = vbat_measurement * (BQ2515X_UV_FACTOR / BQ2515X_DIVISOR) * BQ2515X_VBAT_MULTIPLIER;

    *val = vbat_measurement;

    return status;
}

int8_t bq2515x_get_battery_current_blocking(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;

    uint8_t ichg_msb, ichg_lsb;
    uint32_t ichg_measurement, ichg_multiplier;
    uint8_t ichg_reg_code, reg_code;
    uint8_t icharge_range, pchrgctrl;
    uint8_t buvlo;
    uint32_t vlowv_sel,vlowv;
    uint8_t vbat_msb, vbat_lsb;
    uint32_t vbat;

    bq2515x_adc_start_sampling(BQ2515X_EN_ICHG_READ, 0, dev);
    dev->delay_ms(BQ2515X_ADC_CONV_DELAY_MS);

    ichg_multiplier = BQ2515X_ICHG_RNG_1B0_UA;
    vlowv = BQ2515X_VLOWV_SEL_1B0_UV;

    status = dev->read(BQ2515X_ADC_ICHG_M, &ichg_msb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_ADC_ICHG_L, &ichg_lsb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    ichg_measurement = (ichg_msb << 8) | ichg_lsb;


    status = dev->read(BQ2515X_BUVLO, &buvlo, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    vlowv_sel = buvlo & BQ2515X_VLOWV_SEL;
    if (vlowv_sel)
    {
        vlowv = BQ2515X_VLOWV_SEL_1B1_UV;
    }


    bq2515x_adc_start_sampling(BQ2515X_EN_VBAT_READ, 0, dev);
    dev->delay_ms(BQ2515X_ADC_CONV_DELAY_MS);

    vbat_msb = 0;
    vbat_lsb = 0;
    vbat = 0;
    status = dev->read(BQ2515X_ADC_VBAT_M, &vbat_msb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_ADC_VBAT_L, &vbat_lsb, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    vbat = (vbat_msb << 8) | vbat_lsb;
    vbat = vbat * (BQ2515X_UV_FACTOR / BQ2515X_DIVISOR) * BQ2515X_VBAT_MULTIPLIER;

    if (vbat < vlowv)
    {
        status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
        if (status)
        {
            return status;
        }
    }
    else
    {
        status = dev->read(BQ2515X_ICHG_CTRL, &ichg_reg_code, 1, dev->intf_ptr);
        if (status)
        {
            return status;
        }

        reg_code = ichg_reg_code;
    }

    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    icharge_range = pchrgctrl & BQ2515X_ICHARGE_RANGE;

    if (icharge_range)
        ichg_multiplier = BQ2515X_ICHG_RNG_1B1_UA;

    ichg_measurement = reg_code * (ichg_multiplier * ichg_measurement / BQ2515X_ICHG_DIVISOR);

    *val = ichg_measurement;

    return status;
}

int8_t bq2515x_get_charge_disable(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t icctrl2, nce_pin;
    uint8_t charger_disable;

    status = dev->read_nce(&nce_pin, dev->intf_ptr);
    status = dev->read(BQ2515X_ICCTRL2, &icctrl2, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    charger_disable = icctrl2 & BQ2515X_CHARGER_DISABLE;

    *val = (charger_disable || nce_pin);

    return status;
}

int8_t bq2515x_set_charge_disable(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t icctrl2;

    status = dev->write_nce(val, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_ICCTRL2, &icctrl2, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&icctrl2, BQ2515X_CHARGER_DISABLE, val);
    status = dev->read(BQ2515X_ICCTRL2, &icctrl2, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}

int8_t bq2515x_get_const_charge_current(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t ichg_reg_code, pchrgctrl;
    uint8_t icharge_range;
    uint32_t ichg_multiplier;

    ichg_multiplier = BQ2515X_ICHG_RNG_1B0_UA;

    status = dev->read(BQ2515X_ICHG_CTRL, &ichg_reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    icharge_range = pchrgctrl & BQ2515X_ICHARGE_RANGE;

    if (icharge_range)
    {
        ichg_multiplier = BQ2515X_ICHG_RNG_1B1_UA;
    }

    *val = ichg_reg_code * ichg_multiplier;

    return status;
}

int8_t bq2515x_set_const_charge_current(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t ichg_multiplier = BQ2515X_ICHG_RNG_1B0_UA;
    uint8_t icharge_range = 0;
    uint8_t ichg_reg_code, pchrgctrl_reg_code;

    if ((val > BQ2515X_ICHG_MAX_UA) || (val < BQ2515X_ICHG_MIN_UA))
    {
        return BQ2515X_INTF_RET_FAIL;
    }

    if (val > BQ2515X_ICHG_CURR_STEP_THRESH_UA)
    {
        ichg_multiplier = BQ2515X_ICHG_RNG_1B1_UA;
        icharge_range = BQ2515X_ICHARGE_RANGE;
    }

    status = bq2515x_set_charge_disable(1, dev);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl_reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&pchrgctrl_reg_code, BQ2515X_ICHARGE_RANGE, icharge_range);
    status = dev->write(BQ2515X_PCHRGCTRL, &pchrgctrl_reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    ichg_reg_code = val / ichg_multiplier;

    status = dev->write(BQ2515X_ICHG_CTRL, &ichg_reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
 
    status = bq2515x_set_charge_disable(0, dev);
 
    return status;
}

int8_t bq2515x_get_precharge_current(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t icharge_range, precharge_multiplier;
    uint8_t precharge_reg_code, pchrgctrl;

    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    icharge_range = pchrgctrl & BQ2515X_ICHARGE_RANGE;
    if (icharge_range)
    {
        precharge_multiplier = BQ2515X_ICHG_RNG_1B1_UA;
    }
    precharge_reg_code = pchrgctrl & BQ2515X_PRECHARGE_MASK;

    *val = precharge_reg_code * precharge_multiplier;

    return status;
}

int8_t bq2515x_set_precharge_current(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t icharge_range;
    uint32_t precharge_multiplier = BQ2515X_ICHG_RNG_1B0_UA;
    uint32_t precharge_max_ua = BQ2515X_PRECHRG_ICHRG_RNGE_1875_UA;
    uint8_t precharge_reg_code, pchrgctrl;

    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    icharge_range = pchrgctrl & BQ2515X_ICHARGE_RANGE;
    if (icharge_range)
    {
        precharge_max_ua = BQ2515X_PRECHRG_ICHRG_RNGE_3750_UA;
        precharge_multiplier = BQ2515X_ICHG_RNG_1B1_UA;
    }
    else
    {
        precharge_max_ua = BQ2515X_PRECHRG_ICHRG_RNGE_1875_UA;
        precharge_multiplier = BQ2515X_ICHG_RNG_1B0_UA;
    }

    if ((val > precharge_max_ua) || (val < BQ2515X_ICHG_MIN_UA))
    {
        return BQ2515X_INTF_RET_FAIL;
    }

    precharge_reg_code = val / precharge_multiplier;
    status = bq2515x_set_charge_disable(1, dev);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&pchrgctrl, BQ2515X_PRECHARGE_MASK, precharge_reg_code);
    status = dev->write(BQ2515X_PCHRGCTRL, &pchrgctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = bq2515x_set_charge_disable(0, dev);

    return status;
}

int8_t bq2515x_get_charging_status(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t charge_status;
    uint8_t status0_no_fault;
    uint8_t status1_no_fault;
    uint8_t ce_status;
    uint8_t stat_n;
    uint8_t charge_done;

    status = dev->read(BQ2515X_STAT0, &stat_n, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    if (((stat_n & BQ2515X_STAT0_MASK)) &
        ((stat_n & BQ2515X_CHRG_DONE) == 0)
       )
    {
        status0_no_fault = 1;
        charge_done = 0;
    }
    else if (stat_n & BQ2515X_CHRG_DONE)
    {
        status0_no_fault = 0;
        charge_done = 1;
    }
    else
    {
        status0_no_fault = 0;
        charge_done = 0;
    }

    status = dev->read(BQ2515X_STAT1, &stat_n, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    if ((stat_n & BQ2515X_STAT1_MASK) == 0)
    {
        status1_no_fault = 1;
    }
    else
    {
        status1_no_fault = 0;
    }

    
    status = bq2515x_get_charge_disable(&charge_status, dev);
    if (status)
    {
        return status;
    }
    ce_status = !charge_status;

    if (status0_no_fault & status1_no_fault & ce_status)
    {
        *val = BQ2515X_CHRG_STAT_CHARGING;
    }
    else if (charge_done)
    {
        *val = BQ2515X_CHRG_STAT_FULL;
    }
    else if (!(status0_no_fault & status1_no_fault & ce_status))
    {
        *val = BQ2515X_CHRG_STAT_NOT_CHARGING;
    }

    return status;
}

int8_t bq2515x_get_battery_reg(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t vbat_reg_code;

    status = dev->read(BQ2515X_VBAT_CTRL, &vbat_reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    *val = BQ2515X_VBAT_BASE_VOLT + vbat_reg_code * BQ2515X_VBAT_STEP_UV;

    return status;
}

int8_t bq2515x_set_battery_reg(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t vbat_reg_code;

    if ((val > BQ2515X_VBAT_REG_MAX) || (val < BQ2515X_VBAT_REG_MIN))
    {
        return BQ2515X_INTF_RET_FAIL;
    }

    vbat_reg_code = (val - BQ2515X_VBAT_BASE_VOLT) / BQ2515X_VBAT_STEP_UV;
    status = dev->write(BQ2515X_VBAT_CTRL, &vbat_reg_code, 1, dev->intf_ptr);

    return status;
}

int8_t bq2515x_get_ilim_lvl(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t ilimctrl;

    status = dev->read(BQ2515X_ILIMCTRL, &ilimctrl, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    *val = bq2515x_ilim_lvl_values[ilimctrl & BQ2515X_ILIM_MASK];

    return status;
}

int8_t bq2515x_set_ilim_lvl(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t i = 0;
    
    for (i = BQ2515X_ILIM_LVL; i > 0; i--)
    {
        if (val >= bq2515x_ilim_lvl_values[i])
        {
            break;
        }
    }

    status = dev->write(BQ2515X_ILIMCTRL, &i, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}

int8_t bq2515x_get_safety_timer(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t reg_code;

    status = dev->read(BQ2515X_CHARGERCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    reg_code = (reg_code & BQ2515X_SAFETY_TIMER_MASK) >> 1;
    
    *val = reg_code;

    return status;
}

int8_t bq2515x_set_safety_timer(uint32_t val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t reg_code, mapped_value;

    status = dev->read(BQ2515X_CHARGERCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    reg_code &= ~BQ2515X_SAFETY_TIMER_MASK;
    reg_code |= (val << 1) & BQ2515X_SAFETY_TIMER_MASK;

    status = dev->write(BQ2515X_CHARGERCTRL0, &reg_code, 1, dev->intf_ptr);

    return status;
}

int8_t bq2515x_enter_shipmode(struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t reg_code;

    status = dev->read(BQ2515X_ICCTRL0, &reg_code, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }
    reg_update_bit(&reg_code, BQ2515X_EN_SHIP_MODE, 1);
    status = dev->write(BQ2515X_ICCTRL0, &reg_code, 1, dev->intf_ptr);

    return status;
}

int8_t bq2515x_get_health(uint32_t *val, struct bq2515x_dev_s *dev)
{
    uint32_t health = BQ2515X_HEALTH_GOOD;
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t stat1, flag3;

    status = dev->read(BQ2515X_FLAG3, &flag3, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    status = dev->read(BQ2515X_STAT1, &stat1, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    if (stat1 & BQ2515X_HEALTH_MASK)
    {
        switch (stat1 & BQ2515X_HEALTH_MASK)
        {
        case BQ2515X_TS_HOT_STAT:
            health = BQ2515X_HEALTH_HOT;
            break;

        case BQ2515X_TS_WARM_STAT:
            health = BQ2515X_HEALTH_WARM;
            break;

        case BQ2515X_TS_COOL_STAT:
            health = BQ2515X_HEALTH_COOL;
            break;

        case BQ2515X_TS_COLD_STAT:
            health = BQ2515X_HEALTH_COLD;
            break;

        }
    }

    if (stat1 & BQ2515X_VIN_OVP_FAULT_STAT)
    {
        health = BQ2515X_HEALTH_OVERVOLTAGE;
    }

    if (flag3 & BQ2515X_SAFETY_TIMER_EXP)
    {
        health = BQ2515X_HEALTH_SAFETY_TIMER_EXPIRE;
    }

    *val = health;

    return status;
}

int8_t bq2515x_get_vin_status(uint32_t *val, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint8_t stat0 = 0;

    status = dev->read(BQ2515X_FLAG3, &stat0, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    *val = (stat0 & BQ2515X_VIN_GOOD) ? 1 : 0;

    return status;
}

int8_t bq2515x_enable_interrupts(uint32_t mask, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t mask_val = mask;
    uint8_t val;

    status = dev->read(BQ2515X_MASK0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val = (uint8_t)(mask_val & 0xFF);
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val = (uint8_t)(mask_val & 0xFF);
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val = (uint8_t)(mask_val & 0xFF);
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK3, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val = (uint8_t)(mask_val & 0xFF);

    status = dev->write(BQ2515X_MASK3, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}

int8_t bq2515x_disable_interrupts(uint32_t mask, struct bq2515x_dev_s *dev)
{
    int8_t status = BQ2515X_INTF_RET_SUCCESS;
    uint32_t mask_val = mask;
    uint8_t val, inv;

    status = dev->read(BQ2515X_MASK0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val &= ~((uint8_t)(mask_val & 0xFF));
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK0, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val &= ~((uint8_t)(mask_val & 0xFF));
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK1, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val &= ~((uint8_t)(mask_val & 0xFF));
    mask_val >>= 8;

    status = dev->write(BQ2515X_MASK2, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }


    status = dev->read(BQ2515X_MASK3, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    val &= ~((uint8_t)(mask_val & 0xFF));

    status = dev->write(BQ2515X_MASK3, &val, 1, dev->intf_ptr);
    if (status)
    {
        return status;
    }

    return status;
}
