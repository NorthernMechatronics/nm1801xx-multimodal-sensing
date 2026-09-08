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
#ifndef _APPLICATION_H_
#define _APPLICATION_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    APP_EVENT_BLE_BUTTON_PRESS_SHORT = 0,
    APP_EVENT_BLE_BUTTON_PRESS_LONG,
    APP_EVENT_BLE_ADV_TIMEOUT,
    APP_EVENT_BLE_CONN_OPEN,
    APP_EVENT_BLE_CONN_CLOSE,
    APP_EVENT_RX_BLE,
    APP_EVENT_RX_LORAWAN,
    APP_EVENT_RX_MESH,
    APP_EVENT_TELEMETRY_TIMEOUT,
    APP_EVENT_SHIPMODE_ENTER,
    APP_EVENT_SHIPMODE_EXIT,
    APP_EVENT_DEVICE_RESET,
    APP_EVENT_DSP_START,
    APP_EVENT_DSP_STOP,
    APP_EVENT_DSP_DMA_COMPLETE,
    APP_EVENT_DSP_PROCESSING_COMPLETE,
    APP_EVENT_SIGNAL_DETECTED,
    APP_EVENT_MOTION_START,
    APP_EVENT_MOTION_STOP,
    APP_EVENT_MOTION_TRIGGERED,
    APP_EVENT_MAX,
} application_event_type_t;

#define APP_EVENT_BLE_START     APP_EVENT_BLE_BUTTON_PRESS_SHORT
#define APP_EVENT_BLE_END       APP_EVENT_BLE_CONN_CLOSE

typedef struct {
    application_event_type_t type;
    uint8_t *payload;
} application_event_t;

extern void application_event_send(application_event_t *event);
extern void application_shipmode_set(bool enable);
extern uint32_t application_shipmode_get(void);

extern void application_button_setup(void);
extern void application_cli_setup(void);
extern void application_led_setup(void);
extern void application_led_set_effect(uint32_t effect);
extern uint32_t application_led_get_handle(void);

#ifdef __cplusplus
}
#endif

#endif
