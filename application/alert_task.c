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
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>
#include <timers.h>

#include <am_util.h>
#include <am_bsp.h>

#include "nm_util.h"

#include "application_message.h"

#include "alert.h"
#include "alert_task.h"

static TaskHandle_t alert_task_handle;
static QueueHandle_t alert_queue_handle;
static TimerHandle_t alert_timer_handle;

static uint32_t alert_duration_max_ms = 8000;
static uint32_t alert_interval_initial_ms = 2000;
static uint32_t alert_interval_max_ms = 10000;
static float alert_interval_backoff_factor_f = 1.5f;
static uint32_t alert_k = 3;
static uint32_t alert_retries;

static uint8_t device_identifier[32];

static bool alert_state;
static uint32_t alert_value;

static uint32_t get_next_interval_ms(uint32_t retry)
{
    if (retry < alert_k)
    {
        return alert_interval_initial_ms * powf(alert_interval_backoff_factor_f, retry - 1);
    }

    return alert_interval_max_ms;
}

static uint32_t get_next_elapsed_time_ms(uint32_t retry)
{
    if (retry < alert_k)
    {
        return alert_interval_initial_ms * (powf(alert_interval_backoff_factor_f, retry) - 1) /
               (alert_interval_backoff_factor_f - 1);
    }

    return alert_interval_initial_ms * (powf(alert_interval_backoff_factor_f, alert_k - 1) - 1) /
               (alert_interval_backoff_factor_f - 1) +
           (retry - alert_k + 1) * alert_interval_max_ms;
}

static void alert_timer_callback(TimerHandle_t xTimer)
{
    alert_message_t message = {
        .event = ALERT_EVENT_TRANSMIT,
    };
    alert_event_send(&message);
}

static void handle_alert_clear(void)
{
    alert_state = false;
    xTimerStop(alert_timer_handle, portMAX_DELAY);
}

static void handle_alert_trigger(uint32_t value)
{
    alert_value = value;

    if (alert_state)
    {
        return;
    }

    alert_retries = 0;
    alert_message_t message = {
        .event = ALERT_EVENT_TRANSMIT,
    };
    alert_event_send(&message);
}

static void handle_alert_transmit(void)
{
    uint32_t current_tick = xTaskGetTickCount();

    am_util_stdio_printf("\n\rTransmit Alert. Level : %u, Count: %u\n\r", alert_value, alert_retries);

    // multi-cast alert to the entire mesh
    application_message_send_report_alert(current_tick, device_identifier, NULL, alert_value);

    // transmit alert over BLE connectivity
    application_message_send_report_alert(current_tick, "local", "ble", alert_value);

    alert_retries++;
    uint32_t interval_ms = get_next_interval_ms(alert_retries);
    uint32_t elapsed_time_ms = get_next_elapsed_time_ms(alert_retries);

    if (elapsed_time_ms > alert_duration_max_ms)
    {
        alert_message_t message = {
            .event = ALERT_EVENT_CLEAR,
        };
        alert_event_send(&message);
    }
    else
    {
        xTimerChangePeriod(alert_timer_handle, pdMS_TO_TICKS(interval_ms), portMAX_DELAY);
    }
}

static void alert_task_setup(void)
{
    nm_util_device_id(device_identifier);
}

static void alert_task_loop(void)
{
    alert_message_t message;

    if (xQueueReceive(alert_queue_handle, &message, portMAX_DELAY) == pdFALSE)
    {
        return; // Handle the received alert event here.
    }

    switch (message.event)
    {
    case ALERT_EVENT_CLEAR:
        handle_alert_clear();
        break;
    case ALERT_EVENT_TRIGGER:
        handle_alert_trigger(message.payload);
        break;
    case ALERT_EVENT_TRANSMIT:
        handle_alert_transmit();
        break;

    default:
        break;
    }
}

static void alert_task(void *pvParameters)
{
    alert_task_setup();

    for (;;)
    {
        alert_task_loop();
    }
}

void alert_task_create(uint32_t priority)
{
    alert_state = false;
    alert_timer_handle = xTimerCreate("Alert Timer",
                                      pdMS_TO_TICKS(1000),
                                      pdFALSE,
                                      NULL,
                                      alert_timer_callback);
    alert_queue_handle = xQueueCreate(16, sizeof(alert_message_t));
    xTaskCreate(alert_task, "Alert Task", 512, 0, priority, &alert_task_handle);
}

void alert_event_send(alert_message_t *event)
{
    BaseType_t context_switch;

    if (alert_queue_handle == NULL)
    {
        return;
    }

    if (xPortIsInsideInterrupt() == pdTRUE)
    {
        context_switch = pdFALSE;
        xQueueSendFromISR(alert_queue_handle, event, &context_switch);
        portYIELD_FROM_ISR(context_switch);
    }
    else
    {
        // Return immediately if the queue is full.
        xQueueSend(alert_queue_handle, event, 0);
    }
}

void alert_settings_get(alert_settings_t *settings)
{
    settings->duration_max_ms = alert_duration_max_ms;
    settings->interval_initial_ms = alert_interval_initial_ms;
    settings->interval_max_ms = alert_interval_max_ms;
    settings->interval_backoff_factor_f = alert_interval_backoff_factor_f;
}

void alert_settings_set(const alert_settings_t *settings)
{
    alert_duration_max_ms = settings->duration_max_ms;
    alert_interval_initial_ms = settings->interval_initial_ms;
    alert_interval_max_ms = settings->interval_max_ms;
    alert_interval_backoff_factor_f = settings->interval_backoff_factor_f;

    alert_k = (uint32_t)ceil(logf(alert_interval_max_ms / alert_interval_initial_ms) /
                       logf(alert_interval_backoff_factor_f));
}
