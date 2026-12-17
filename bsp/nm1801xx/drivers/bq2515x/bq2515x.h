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
#ifndef _BQ2515X_H_
#define _BQ2515X_H_

#include <stdint.h>
#include "bq2515x_defs.h"

#ifdef __cplusplus
extern "C" {
#endif

int8_t bq2515x_init(struct bq2515x_dev_s *dev);
int8_t bq2515x_read_status(uint32_t *stats, struct bq2515x_dev_s *dev);
int8_t bq2515x_read_and_clear_interrupt(uint32_t *stats, uint32_t *flags, struct bq2515x_dev_s *dev);
int8_t bq2515x_disable_watchdog_timers(struct bq2515x_dev_s *dev);
int8_t bq2515x_adc_start_sampling(uint8_t channel, uint8_t interrupt, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_battery_voltage_blocking(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_battery_current_blocking(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_charge_disable(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_charge_disable(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_const_charge_current(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_const_charge_current(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_precharge_current(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_precharge_current(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_charging_status(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_battery_reg(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_battery_reg(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_ilim_lvl(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_ilim_lvl(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_safety_timer(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_set_safety_timer(uint32_t val, struct bq2515x_dev_s *dev);
int8_t bq2515x_enter_shipmode(struct bq2515x_dev_s *dev);
int8_t bq2515x_get_health(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_get_vin_status(uint32_t *val, struct bq2515x_dev_s *dev);
int8_t bq2515x_enable_interrupts(uint32_t mask, struct bq2515x_dev_s *dev);
int8_t bq2515x_disable_interrupts(uint32_t mask, struct bq2515x_dev_s *dev);

#ifdef __cplusplus
}
#endif

#endif
