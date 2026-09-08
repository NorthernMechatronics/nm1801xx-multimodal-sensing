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
#ifndef _IMU_H_
#define _IMU_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GRAVITY_EARTH (9.80665f)

// valid values are: 2, 4, 8, 16
#define ACCEL_RANGE   8

// valid values are:  125, 250, 500, 1000, 2000
#define GYRO_RANGE    2000

typedef struct {
    float ax, ay, az;
    float gx, gy, gz;
} imu_sample_t;

typedef void (*imu_int_callback_t)(void);

extern uint32_t imu_init();
extern void imu_deinit();
extern uint32_t imu_sample(imu_sample_t *sample);
extern float imu_acc_raw_to_ms2(float raw);
extern float imu_gyr_raw_to_rps(float raw);
extern void imu_interrupt_enable(uint32_t interrupt_num);
extern void imu_interrupt_disable(uint32_t interrupt_num);
extern void imu_interrupt_register(uint32_t interrupt_num, imu_int_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif