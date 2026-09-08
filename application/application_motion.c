/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2026, Northern Mechatronics, Inc.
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

#include <am_mcu_apollo.h>
#include <am_util.h>

#include "am_bsp.h"

#include <FreeRTOS.h>
#include <task.h>

#include "imu.h"

#include "application.h"
#include "application_motion.h"

static bool motion_active = false;

static void motion_interrupt_handler(void)
{
    imu_interrupt_disable(1);
    application_event_t event = { 
        .type = APP_EVENT_MOTION_TRIGGERED,
        .payload = NULL
    };
    application_event_send(&event);
}

void application_motion_setup(void)
{
    imu_interrupt_register(1, motion_interrupt_handler);
}

void application_motion_start(void)
{
    motion_active = true;

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nIMU_EN, g_AM_HAL_GPIO_OUTPUT);
    am_hal_gpio_state_write(AM_BSP_GPIO_nIMU_EN, AM_HAL_GPIO_OUTPUT_CLEAR);
    
    // delay to allow the IMU to power up properly
    vTaskDelay(pdMS_TO_TICKS(10));
    imu_init();

    // delay to stablise the IMU sensor after init
    vTaskDelay(pdMS_TO_TICKS(10));
    imu_interrupt_enable(1);
}

void application_motion_stop(void)
{
    imu_interrupt_disable(1);
    imu_deinit();
    am_hal_gpio_state_write(AM_BSP_GPIO_nIMU_EN, AM_HAL_GPIO_OUTPUT_SET);
    motion_active = false;
}

void application_motion_handle_event(void)
{
    application_event_t event = { 
        .type = APP_EVENT_SIGNAL_DETECTED,
        .payload = (void *)1000,
    };
    application_event_send(&event);
    
    // debounce the motion event to avoid
    // excessive interrupt triggers
    vTaskDelay(pdMS_TO_TICKS(500));
    imu_interrupt_enable(1);
}

bool application_motion_is_active(void)
{
    return motion_active;
}
