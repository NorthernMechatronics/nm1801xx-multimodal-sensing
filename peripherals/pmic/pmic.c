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
#include "bq2515x.h"
#include "bq2515x_hal.h"

#include "pmic.h"

void pmic_setup(void)
{
    struct bq2515x_dev_s bq2515x_dev;
    uint8_t status;

    bq2515x_interface_init(&bq2515x_dev);
    status = bq2515x_init(&bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_enter_ship_mode()
{
    struct bq2515x_dev_s bq2515x_dev;
    uint8_t status;

    bq2515x_interface_init(&bq2515x_dev);
    status = bq2515x_enter_shipmode(&bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_chip_id_read(uint32_t *val)
{
    struct bq2515x_dev_s bq2515x_dev;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_i2c_read(BQ2515X_DEVICE_ID, (uint8_t *)val, 1, bq2515x_dev.intf_ptr);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_constant_charge_current_write(uint32_t val)
{
    struct bq2515x_dev_s bq2515x_dev;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_set_const_charge_current(val, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_constant_charge_current_read(uint32_t *val)
{
    struct bq2515x_dev_s bq2515x_dev;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_get_const_charge_current(val, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_safety_timer_write(uint32_t val)
{
    struct bq2515x_dev_s bq2515x_dev;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_set_safety_timer(val, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}

void pmic_safety_timer_read(uint32_t *val)
{
    struct bq2515x_dev_s bq2515x_dev;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_get_safety_timer(val, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);
}
