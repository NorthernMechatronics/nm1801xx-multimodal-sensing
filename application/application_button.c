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

#include "button.h"

#include "application.h"
#include "application_dsp.h"

static void on_button_press_short(void) {
    application_event_t event = {
        .type = APP_EVENT_BLE_BUTTON_PRESS_SHORT,
    };

    application_event_send(&event);
}

static void on_button_press_long(void) {
    application_event_t event = {
        .type = APP_EVENT_BLE_BUTTON_PRESS_LONG,
    };

    application_event_send(&event);
}

static void on_device_reset(void)
{
    application_event_t event = {
        .type = APP_EVENT_DEVICE_RESET,
    };

    application_event_send(&event);
}

static void on_dsp_toggle(void)
{
    application_event_t event;

    if (application_dsp_is_active())
    {
        event.type = APP_EVENT_DSP_STOP;
    }
    else
    {
        event.type = APP_EVENT_DSP_START;
    }

    application_event_send(&event);
}

static void on_motion_toggle(void)
{
    application_event_t event;

    if (application_dsp_is_active())
    {
        event.type = APP_EVENT_MOTION_STOP;
    }
    else
    {
        event.type = APP_EVENT_MOTION_START;
    }

    application_event_send(&event);
}

static void on_telemetry_send_request(void)
{
    application_event_t event = {
        .type = APP_EVENT_TELEMETRY_TIMEOUT,
    };

    application_event_send(&event);
}

void application_button_setup(void)
{
    uint32_t button_handle;

    button_config(&button_handle, AM_BSP_GPIO_BUTTON1, g_AM_BSP_GPIO_BUTTON1, 1);

    button_sequence_register(button_handle, 1, 0b0, on_button_press_short);
    button_sequence_register(button_handle, 1, 0b1, on_button_press_long);

    // handle all duration combinations
    button_sequence_register(button_handle, 3, 0b000, on_device_reset);
    button_sequence_register(button_handle, 3, 0b001, on_device_reset);
    button_sequence_register(button_handle, 3, 0b010, on_device_reset);
    button_sequence_register(button_handle, 3, 0b011, on_device_reset);
    button_sequence_register(button_handle, 3, 0b011, on_device_reset);
    button_sequence_register(button_handle, 3, 0b100, on_device_reset);
    button_sequence_register(button_handle, 3, 0b110, on_device_reset);
    button_sequence_register(button_handle, 3, 0b111, on_device_reset);
    button_sequence_register(button_handle, 3, 0b111, on_device_reset);


    button_config(&button_handle, AM_BSP_GPIO_BUTTON0, g_AM_BSP_GPIO_BUTTON0, 1);

    button_sequence_register(button_handle, 1, 0b0, on_dsp_toggle);
    button_sequence_register(button_handle, 1, 0b1, on_dsp_toggle);

    button_sequence_register(button_handle, 2, 0b00, on_telemetry_send_request);
    button_sequence_register(button_handle, 2, 0b01, on_telemetry_send_request);
    button_sequence_register(button_handle, 2, 0b10, on_telemetry_send_request);
    button_sequence_register(button_handle, 2, 0b11, on_telemetry_send_request);
}
