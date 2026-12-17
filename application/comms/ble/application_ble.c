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
#include <string.h>

#include <am_mcu_apollo.h>
#include <am_util.h>

#include "nm_util.h"

#include <FreeRTOS.h>
#include <timers.h>

#include <app_ui.h>
#include <att_api.h>
#include "nm_dx_api.h"
#include "ble.h"
#include "ble_app_api.h"
#include "ble_task.h"

#include "application.h"
#include "application_ble.h"
#include "application_cfg.h"

#define BLE_ADV_TIMEOUT_MS  (60000)

static uint8_t ble_rx_buffer[BLE_APP_DEFAULT_MTU];
static size_t ble_rx_len;

static ble_decoder_handler_t ble_decoder = NULL;

static TimerHandle_t ble_adv_timer;

static uint32_t print_radio_message = 0;

static void on_ble_receive(uint8_t *data, size_t len)
{
    application_event_t message = {
        .type = APP_EVENT_RX_BLE,
    };

    ble_rx_len = len;
    memcpy(ble_rx_buffer, data, len);
    application_event_send(&message);
}

static void on_ble_adv_timeout(TimerHandle_t timer)
{
    application_event_t message = {
        .type = APP_EVENT_BLE_ADV_TIMEOUT,
    };

    application_event_send(&message);
}

static void ble_adv_timer_start(void)
{
    xTimerChangePeriod(ble_adv_timer, pdMS_TO_TICKS(BLE_ADV_TIMEOUT_MS), portMAX_DELAY);
}

static void ble_adv_timer_stop(void)
{
    xTimerStop(ble_adv_timer, portMAX_DELAY);
}

static void ble_callback(uint8_t layer3_event, uint32_t param)
{
    switch(layer3_event)
    {
    case APP_UI_RESET_CMPL:
        am_util_stdio_printf("\r\nBLE initialisation completed.\r\n");
        break;

    case APP_UI_CONN_OPEN:
        am_util_stdio_printf("\r\nBLE connection opened, adv timer stopped.\r\n");
        ble_adv_timer_stop();
        break;

    case APP_UI_CONN_CLOSE:
        am_util_stdio_printf("\r\nBLE connection closed.\r\n");
        break;

    case APP_UI_SEC_PAIR_CMPL:
        am_util_stdio_printf("\r\nBLE pairing completed.\r\n");
        break;
    }
}

void application_ble_setup(void)
{
    const char *device_name;
    application_cfg_load_persist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);
    ble_app_set_device_name(device_name, strlen(device_name));

    ble_rx_len = 0;

    ble_tracing_set(0);
    ble_register_event_callback(ble_callback);
    ble_advertise_auto(false);

    nm_dx_register_decoder(on_ble_receive);

    ble_adv_timer = xTimerCreate("BLE Advertisement", pdMS_TO_TICKS(BLE_ADV_TIMEOUT_MS), pdFALSE, NULL, on_ble_adv_timeout);
    ble_task_create(5);
}

void application_ble_transmit(const uint8_t *data, size_t len)
{
    nm_dx_attribute_set(data, len);
    nm_dx_attribute_notify();
}

void application_ble_process_event(application_event_t *event)
{
    switch(event->type)
    {
    case APP_EVENT_BLE_BUTTON_PRESS_SHORT:
        ble_adv_timer_start();
        ble_advertise_start();
        break;
    
    case APP_EVENT_BLE_BUTTON_PRESS_LONG:
        ble_adv_timer_start();
        ble_pairing_start();
        break;

    case APP_EVENT_BLE_ADV_TIMEOUT:
        ble_advertise_stop();
        break;

    default:
        break;
    }
}

void application_ble_process_receive()
{
    if (print_radio_message)
    {
        am_util_stdio_printf("\r\n");
        am_util_stdio_printf("BLE RAW RX\r\n");
        am_util_stdio_printf("PAYLOAD : %d\r\n", ble_rx_len);
        nm_util_print_byte_array(ble_rx_buffer, ble_rx_len, ' ', 16);
        am_util_stdio_printf("\r\n");
    }

    if (ble_decoder)
    {
        ble_decoder(ble_rx_buffer, ble_rx_len);
    }
}

void application_ble_register_decoder(ble_decoder_handler_t decoder)
{
    ble_decoder = decoder;
}
