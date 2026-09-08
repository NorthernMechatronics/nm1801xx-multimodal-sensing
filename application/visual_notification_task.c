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
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>
#include <timers.h>

#include <am_bsp.h>

#include "led.h"
#include "sight.h"

#include "visual_notification.h"
#include "visual_notification_task.h"

#define INFERENCE_LED                 AM_BSP_GPIO_LED_GREEN
#define INFERENCE_LED_TIMER_NUMBER    (0)
#define INFERENCE_LED_TIMER_SEGMENT   AM_HAL_CTIMER_TIMERB
#define INFERENCE_LED_TIMER_INTERRUPT AM_HAL_CTIMER_INT_TIMERB0C0

static TaskHandle_t visual_notification_task_handle;
static QueueHandle_t visual_notification_queue_handle;
static TimerHandle_t visual_notification_timer_handle;

static uint32_t visual_notification_dsp_active;
static uint32_t visual_notification_motion_active;
static uint32_t visual_notification_led_handle;

#define SIGNAL_DETECTED_DURATION_MS (1000)
static uint8_t signal_detected_eng1[] = {
    0x01,
    0x7E,
    0x01,
    0x7E,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0xA1,
    0x00,
    0x40,
    0x00,
    0xD0,
    0x00,
};

static uint8_t signal_detected_eng2[] = {
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0x7E,
    0x01,
    0x7E,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0xA1,
    0x10,
    0x40,
    0x00,
    0xD0,
    0x00,
};

static uint8_t signal_detected_eng3[] = {
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0xFE,
    0x01,
    0x7E,
    0x01,
    0x7E,
    0xA1,
    0x20,
    0x40,
    0x00,
    0xD0,
    0x00,
};

#define DETECTION_RECEVIED_DURATION_MS (1000)
static uint8_t detection_received_eng1[] = {
    0x40, 0xFF, 0x43, 0x00, 0x40, 0x00, 0x46, 0x00, 0x40, 0xFF, 0x43, 0x00, 0x40, 0x00, 0xC0, 0x00};

static void handle_signal_detected(void)
{
    if (xTimerIsTimerActive(visual_notification_timer_handle))
    {
        return;
    }

    sight_init();
    sight_power_set(1);
    sight_channel_config(10);

    sight_program_load(signal_detected_eng1,
                       sizeof(signal_detected_eng1),
                       signal_detected_eng2,
                       sizeof(signal_detected_eng2),
                       signal_detected_eng3,
                       sizeof(signal_detected_eng3));

    sight_led_program_execute();

    xTimerChangePeriod(visual_notification_timer_handle,
                       pdMS_TO_TICKS(SIGNAL_DETECTED_DURATION_MS),
                       portMAX_DELAY);
}

static void handle_signal_detection_received(void)
{
    if (xTimerIsTimerActive(visual_notification_timer_handle))
    {
        return;
    }

    sight_init();
    sight_power_set(1);
    vTaskDelay(pdMS_TO_TICKS(10));
    sight_channel_config(10);

    sight_program_load(NULL, 0, detection_received_eng1, sizeof(detection_received_eng1), NULL, 0);

    sight_led_program_execute();

    xTimerChangePeriod(visual_notification_timer_handle,
                       pdMS_TO_TICKS(DETECTION_RECEVIED_DURATION_MS),
                       portMAX_DELAY);
}

static void on_timer_callback(TimerHandle_t handle)
{
    sight_power_set(0);
    sight_deinit();
}

static void on_led_ctimer(void)
{
    led_interrupt_service(visual_notification_led_handle);
}

static void update_visual(void)
{
    led_command_t led_command = {
        .ui32Handle = visual_notification_led_handle,
        .ui32Id = LED_EFFECT_OFF,
        .ui32Repeat = 0,
    };
    led_send(&led_command);

    if (visual_notification_dsp_active && visual_notification_motion_active)
    {
        led_command.ui32Id = LED_EFFECT_PULSE3;
    }
    else if (visual_notification_dsp_active)
    {
        led_command.ui32Id = LED_EFFECT_PULSE2;
    }
    else if (visual_notification_motion_active)
    {
        led_command.ui32Id = LED_EFFECT_PULSE1;
    }

    led_send(&led_command);
}

static void visual_notification_task_setup(void)
{
    // Configure the LED that is connected to a GPIO with CTIMER output.
    const led_timer_config_t led_cfg = {
        .ui32Number = INFERENCE_LED_TIMER_NUMBER,
        .ui32Segment = INFERENCE_LED_TIMER_SEGMENT,
        .ui32Interrupt = INFERENCE_LED_TIMER_INTERRUPT,
        .ui32ActiveLow = 0,
        .ui32Pin = INFERENCE_LED,
        .pfnInterruptService = on_led_ctimer,
    };

    led_config(&visual_notification_led_handle, &led_cfg);
}

static void visual_notification_task_loop(void)
{
    visual_notification_event_t event;

    if (xQueueReceive(visual_notification_queue_handle, &event, portMAX_DELAY) == pdFALSE)
    {
        return;
    }

    switch (event)
    {
    case VISUAL_NOTIFICATION_DSP_START:
        visual_notification_dsp_active = 1;
        update_visual();
        break;

    case VISUAL_NOTIFICATION_DSP_STOP:
        visual_notification_dsp_active = 0;
        update_visual();
        break;

    case VISUAL_NOTIFICATION_MOTION_START:
        visual_notification_motion_active = 1;
        update_visual();
        break;

    case VISUAL_NOTIFICATION_MOTION_STOP:
        visual_notification_motion_active = 0;
        update_visual();
        break;

    case VISUAL_NOTIFICATION_SIGNAL_DETECTED:
        handle_signal_detected();
        break;

    case VISUAL_NOTIFICATION_SIGNAL_DETECTION_RECEIVED:
        handle_signal_detection_received();
        break;

    default:
        break;
    }
}

static void visual_notification_task(void *parameter)
{
    visual_notification_task_setup();

    for (;;)
    {
        visual_notification_task_loop();
    }
}

void visual_notification_task_create(uint32_t priority)
{
    visual_notification_dsp_active = 0;
    visual_notification_motion_active = 0;
    visual_notification_queue_handle = xQueueCreate(8, sizeof(visual_notification_event_t));
    visual_notification_timer_handle = xTimerCreate("Visual Notification Timer",
                                                    pdMS_TO_TICKS(SIGNAL_DETECTED_DURATION_MS),
                                                    pdFALSE,
                                                    NULL,
                                                    on_timer_callback);
    xTaskCreate(visual_notification_task,
                "Visual Notification Task",
                512,
                0,
                priority,
                &visual_notification_task_handle);
}

void visual_notification_event_send(visual_notification_event_t event)
{
    BaseType_t context_switch;

    if (visual_notification_queue_handle == NULL)
    {
        return;
    }

    if (xPortIsInsideInterrupt() == pdTRUE)
    {
        context_switch = pdFALSE;
        xQueueSendFromISR(visual_notification_queue_handle, &event, &context_switch);
        portYIELD_FROM_ISR(context_switch);
    }
    else
    {
        // Return immediately if the queue is full.
        xQueueSend(visual_notification_queue_handle, &event, 0);
    }
}
