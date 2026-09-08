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
#include <math.h>

#include "am_bsp.h"
#include "am_util.h"

#include "bmi270_legacy.h"
#include "bmi270_hal.h"

#include "imu.h"

#define GRAVITY_EARTH (9.80665f)

#define BMI2_RESOLVE(V) V

#define BMI2_ACC_RANGE_RESOLVE_(V)  BMI2_RESOLVE(BMI2_ACC_RANGE_##V##G)
#define BMI2_ACC_RANGE_RESOLVE(var) BMI2_ACC_RANGE_RESOLVE_(var)

#define BMI2_GYR_RANGE_RESOLVE_(V)  BMI2_RESOLVE(BMI2_GYR_RANGE_##V)
#define BMI2_GYR_RANGE_RESOLVE(var) BMI2_GYR_RANGE_RESOLVE_(var)

#define ACCEL_RANGE_BMI2 BMI2_ACC_RANGE_RESOLVE(ACCEL_RANGE)
#define GYRO_RANGE_BMI2 BMI2_GYR_RANGE_RESOLVE(GYRO_RANGE)

static struct bmi2_dev bmi270_handle;

static uint32_t bmi270_initialised;

static float km_acc, kr_gyr, kt_mag;

static AM_HAL_GPIO_MASKCREATE(IMU_INT1);
static AM_HAL_GPIO_MASKCREATE(IMU_INT2);

static imu_int_callback_t imu_int1_handler = NULL;
static imu_int_callback_t imu_int2_handler = NULL;

static void imu_interrupt_handler(void* context)
{
    uint32_t pin = (uint32_t)context;

    if ((pin == 1) && (imu_int1_handler != NULL))
    {
        imu_int1_handler();
    }
    else if ((pin == 2) && (imu_int2_handler != NULL))
    {
        imu_int2_handler();
    }
}

static uint32_t setup_imu_sensor()
{
    struct bmi2_sens_config sens_cfg;
    int8_t status;

    bmi270_initialised = 0;

    bmi2_interface_init(&bmi270_handle, BMI2_SPI_INTF);

    status = bmi270_legacy_init(&bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    uint8_t sensors[2] = {BMI2_ACCEL, BMI2_LOW_G};
    status = bmi270_legacy_sensor_enable(sensors, 2, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    // configure accelerometer
    sens_cfg.type = BMI2_ACCEL;
    status = bmi270_legacy_get_sensor_config(&sens_cfg, 1, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }
    sens_cfg.cfg.acc.odr = BMI2_ACC_ODR_400HZ;
    sens_cfg.cfg.acc.range = ACCEL_RANGE_BMI2;
    sens_cfg.cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
    sens_cfg.cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;
    status = bmi270_legacy_set_sensor_config(&sens_cfg, 1, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    sens_cfg.type = BMI2_LOW_G;
    status = bmi270_legacy_get_sensor_config(&sens_cfg, 1, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }
    sens_cfg.cfg.low_g.duration = 10;
    status = bmi270_legacy_set_sensor_config(&sens_cfg, 1, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    struct bmi2_sens_int_config sens_int_cfg = {
        .type = BMI2_LOW_G,
        .hw_int_pin = BMI2_INT1,
    };
    status = bmi270_legacy_map_feat_int(&sens_int_cfg, 1, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    struct bmi2_int_pin_config int_cfg;
    status = bmi2_get_int_pin_config(&int_cfg, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    int_cfg.pin_type = BMI2_INT1;
    int_cfg.int_latch = BMI2_INT_NON_LATCH;
    int_cfg.pin_cfg[0].lvl = BMI2_INT_ACTIVE_LOW;
    int_cfg.pin_cfg[0].od = BMI2_INT_PUSH_PULL;
    int_cfg.pin_cfg[0].output_en = BMI2_INT_OUTPUT_ENABLE;
    status = bmi2_set_int_pin_config(&int_cfg, &bmi270_handle);
    if (status != BMI2_OK)
    {
        bmi2_error_codes_print_result(status);
        goto error;
    }

    bmi2_set_adv_power_save(1, &bmi270_handle);

    float sensor_half_scale = ((float)(1 << (bmi270_handle.resolution - 1)));
    km_acc = (GRAVITY_EARTH * ACCEL_RANGE) / sensor_half_scale;
    kr_gyr = GYRO_RANGE / sensor_half_scale * (float)M_PI / 180.0f;

    bmi270_initialised = 1;

error:
    bmi2_interface_deinit(&bmi270_handle);

    return status;
}

uint32_t imu_init()
{
    uint32_t rslt;

    rslt = setup_imu_sensor();
    if (rslt != BMI2_OK)
    {
        am_hal_gpio_state_write(AM_BSP_GPIO_nIMU_EN, AM_HAL_GPIO_OUTPUT_SET);
        return rslt;
    }

    am_hal_gpio_pinconfig(AM_BSP_GPIO_IMU_INT1, g_AM_BSP_GPIO_IMU_INT1);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_IMU_INT2, g_AM_BSP_GPIO_IMU_INT2);

    am_hal_gpio_interrupt_register_adv(AM_BSP_GPIO_IMU_INT1, imu_interrupt_handler, (void *)1);
    am_hal_gpio_interrupt_register_adv(AM_BSP_GPIO_IMU_INT2, imu_interrupt_handler, (void *)2);

    return rslt;
}

void imu_deinit()
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_IMU_INT1, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(AM_BSP_GPIO_IMU_INT2, g_AM_HAL_GPIO_DISABLE);
}

void imu_interrupt_enable(uint32_t interrupt_num)
{
    if (interrupt_num == 1)
    {
        AM_HAL_GPIO_MASKBIT(pIMU_INT1, AM_BSP_GPIO_IMU_INT1);
        am_hal_gpio_interrupt_clear(pIMU_INT1);
        am_hal_gpio_interrupt_enable(pIMU_INT1);
    }
    else if (interrupt_num == 2)
    {
        AM_HAL_GPIO_MASKBIT(pIMU_INT2, AM_BSP_GPIO_IMU_INT2);
        am_hal_gpio_interrupt_clear(pIMU_INT2);
        am_hal_gpio_interrupt_enable(pIMU_INT2);
    }
}

void imu_interrupt_disable(uint32_t interrupt_num)
{
    if (interrupt_num == 1)
    {
        AM_HAL_GPIO_MASKBIT(pIMU_INT1, AM_BSP_GPIO_IMU_INT1);
        am_hal_gpio_interrupt_disable(pIMU_INT1);
        am_hal_gpio_interrupt_clear(pIMU_INT1);
    }
    else if (interrupt_num == 2)
    {
        AM_HAL_GPIO_MASKBIT(pIMU_INT2, AM_BSP_GPIO_IMU_INT2);
        am_hal_gpio_interrupt_disable(pIMU_INT2);
        am_hal_gpio_interrupt_clear(pIMU_INT2);
    }
}

void imu_interrupt_register(uint32_t interrupt_num, imu_int_callback_t callback)
{
    if (interrupt_num == 1)
    {
        imu_int1_handler = callback;
    }
    else if (interrupt_num == 2)
    {
        imu_int2_handler = callback;
    }
}
