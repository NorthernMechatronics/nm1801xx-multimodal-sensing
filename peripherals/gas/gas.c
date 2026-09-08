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
#include <am_mcu_apollo.h>
#include <am_util.h>

#include "am_bsp.h"

#include <FreeRTOS.h>
#include <task.h>

#include <bme68x.h>
#include <bme68x_hal.h>

#include "gas.h"

static uint32_t gas_sensor_initialized;

static gas_measurement_t gas_context;
static struct bme68x_dev bme68x_handle;
static struct bme68x_conf bme68x_cfg;
static struct bme68x_heatr_conf bme68x_heater_cfg;

#define BME68X_PROFILE_LENGTH      (10)

// #define MODE BME68X_PARALLEL_MODE
#define MODE BME68X_SEQUENTIAL_MODE

static uint16_t bme68x_temp_profile[BME68X_PROFILE_LENGTH] = {
    320, 100, 100, 100, 200, 200, 200, 320, 320, 320
};

static uint16_t bme68x_mult_profile[BME68X_PROFILE_LENGTH] = {
    5, 2, 10, 30, 5, 5, 5, 5, 5, 5
};

void gas_setup(void)
{
    int8_t rslt;

    bme68x_interface_init(&bme68x_handle, BME68X_I2C_INTF);

    rslt = bme68x_init(&bme68x_handle);
    if (rslt != BME68X_OK)
    {
        bme68x_check_rslt("bme68x_init", rslt);
        return;
    }

#ifdef BME68X_SELFTEST
    rslt = bme68x_selftest_check(&bme68x_handle);
    if (rslt != BME68X_OK)
    {
        bme68x_check_rslt("bme68x_selftest_check", rslt);
        return;
    }
#endif

    bme68x_cfg.filter = BME68X_FILTER_OFF;
    bme68x_cfg.odr = BME68X_ODR_NONE;
    bme68x_cfg.os_hum = BME68X_OS_16X;
    bme68x_cfg.os_pres = BME68X_OS_1X;
    bme68x_cfg.os_temp = BME68X_OS_2X;
 
    rslt = bme68x_set_conf(&bme68x_cfg, &bme68x_handle);
    if (rslt != BME68X_OK)
    {
        bme68x_check_rslt("bme68x_set_conf", rslt);
        return;
    }

    bme68x_heater_cfg.enable = BME68X_DISABLE;
    bme68x_heater_cfg.heatr_temp_prof = bme68x_temp_profile;
    bme68x_heater_cfg.heatr_dur_prof = bme68x_mult_profile;

    /* Shared heating duration in milliseconds */
    bme68x_heater_cfg.shared_heatr_dur = (uint16_t)(140 - (bme68x_get_meas_dur(MODE, &bme68x_cfg, &bme68x_handle) / 1000));

    bme68x_heater_cfg.profile_len = BME68X_PROFILE_LENGTH;
    rslt = bme68x_set_heatr_conf(MODE, &bme68x_heater_cfg, &bme68x_handle);
    if (rslt != BME68X_OK)
    {
        bme68x_check_rslt("bme68x_set_bme68x_heater_cfg", rslt);
        return;
    }

    rslt = bme68x_set_op_mode(BME68X_SLEEP_MODE, &bme68x_handle);
    if (rslt != BME68X_OK)
    {
        bme68x_check_rslt("bme68x_set_op_mode", rslt);
        return;
    }

    bme68x_interface_deinit(&bme68x_handle);
 
    gas_sensor_initialized = 1;
}

void gas_measure(gas_measurement_t *measurement)
{
    if (gas_sensor_initialized != 1)
    {
        return;
    }

    int8_t rslt;
    uint8_t fields;
    uint32_t delay_us;
    uint32_t sample_count;
    struct bme68x_data data[3];

    bme68x_interface_init(&bme68x_handle, BME68X_I2C_INTF);
    bme68x_set_op_mode(MODE, &bme68x_handle);

    // We are not measuring gas resistance so there is no need to include the heater duration
    delay_us = bme68x_get_meas_dur(MODE, &bme68x_cfg, &bme68x_handle) + (bme68x_heater_cfg.shared_heatr_dur * 1000);

    vTaskDelay(pdMS_TO_TICKS(delay_us / 1000));
    
    rslt = bme68x_get_data(MODE, data, &fields, &bme68x_handle);

    bme68x_set_op_mode(BME68X_SLEEP_MODE, &bme68x_handle);
    bme68x_interface_deinit(&bme68x_handle);

    if (rslt != BME68X_OK)
    {
        return;
    }

    gas_context.humidity = 0.0;
    gas_context.pressure = 0.0;
    gas_context.temperature = 0.0;
    sample_count = 0;
    for (uint8_t i = 0; i < fields; i++)
    {
        if (data[i].status & BME68X_NEW_DATA_MSK)
        {
            gas_context.humidity += data[i].humidity;
            gas_context.pressure += data[i].pressure;
            gas_context.temperature += data[i].temperature;
            sample_count++;
        }
    }

    if (sample_count > 0)
    {
        gas_context.humidity /= sample_count;
        gas_context.pressure /= sample_count;
        gas_context.temperature /= sample_count;

        // convert to hPa
        gas_context.pressure /= 100;

        measurement->humidity = gas_context.humidity;
        measurement->pressure = gas_context.pressure;
        measurement->temperature = gas_context.temperature;
    }
}
