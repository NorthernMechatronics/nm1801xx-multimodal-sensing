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

#define ACTIVITY_LED                 AM_BSP_GPIO_LED_GREEN
#define ACTIVITY_LED_TIMER_NUMBER    (0)
#define ACTIVITY_LED_TIMER_SEGMENT   AM_HAL_CTIMER_TIMERB
#define ACTIVITY_LED_TIMER_INTERRUPT AM_HAL_CTIMER_INT_TIMERB0C0

static TaskHandle_t visual_notification_task_handle;
static QueueHandle_t visual_notification_queue_handle;
static TimerHandle_t visual_notification_timer_handle;

#define ACTIVITY_FLAG_MOTION_BIT   (1 << 0)
#define ACTIVITY_FLAG_DSP_BIT      (1 << 1)
#define ACTIVITY_FLAG_CHARGING_BIT (1 << 2)

// clang-format off

// prescaler = 0:  Clock = 32768 / 16  = 2048 or  0.488ms tick time
// prescaler = 1:  Clock = 32768 / 512 =   64 or 15.60ms tick time
//
// step time = steps * tick time
// 

// step time = 0.488 * 2 = 0.976ms
// increments = 127
// t_ramp = (127 + 1) * 0.976 = 124.352ms
// t_cycle = t_ramp * 6 = 124.352 * 6 = 746.112ms
// t_total = 2 * t_cycle = 2 * 746.112 = 1492.224ms
#define DETECTION_TRIGGER_CYCLE_DURATION_MS (746)
#define DEFAULT_DETECTION_TRIGGER_DURATION_MS (DETECTION_TRIGGER_CYCLE_DURATION_MS * 2)
static uint8_t detection_trigger_eng1[] = {
    0x01, 0x7E, // ramp 50,  127
    0x01, 0x7E,
    0x01, 0xFE, // ramp 50, -127
    0x01, 0xFE,
    0x01, 0xFE,
    0x01, 0xFE,
    0xA1, 0x00, // branch (position 12)
    0xC8, 0x00, // end of program, reset PWM
};

static uint8_t detection_trigger_eng2[] = {
    0x01, 0xFE,
    0x01, 0xFE,
    0x01, 0x7E,
    0x01, 0x7E,
    0x01, 0xFE,
    0x01, 0xFE,
    0xA1, 0x10,
    0xC8, 0x00,
};

static uint8_t detection_trigger_eng3[] = {
    0x01, 0xFE,
    0x01, 0xFE,
    0x01, 0xFE,
    0x01, 0xFE,
    0x01, 0x7E,
    0x01, 0x7E,
    0xA1, 0x20,
    0xC8, 0x00,
};

// step time = 0.488ms
// count1 = 50
// t_1 = 50 * 0.488 = 24.4ms
// t_2 = 100 * 0.488 = 48.8ms
// t_3 = 50 * 0.488 = 24.4ms
// total = t_1 + t_2 + t_3 = 24.4 + 48.8 + 24.4 = 97.6ms
#define DEFAULT_DETECTION_RECEIVE_DURATION_MS (98)
static uint8_t detection_receive_eng[] = {
    0x40, 0xFF, // set_pwm 255
    0x43, 0x00, // wait 50
    0x40, 0x00, // set_pwm 0
    0x46, 0x00, // wait 100
    0x40, 0xFF, // set_pwm 255
    0x43, 0x00, // wait 50
    0xC8, 0x00  // end, r
};

// step time = 0.488ms
// count1 = 50
// t_1 = 100 * 0.488 = 48.8ms
// t_2 = 100 * 0.488 = 48.8ms
// total = 60 * (t_1 + t_2) = 60 * (48.8 + 48.8) = 60 * 97.6 = 5856ms
#define DEFAULT_IDENTIFY_UNICAST_DURATION_MS (6000)
static uint8_t identify_unicast_eng[] = {
    0x40, 0xFF, // set_pwm 255
    0x46, 0x00, // wait 100 
    0x40, 0x00, // set_pwm 0
    0x46, 0x00, // wait 100
    0xBE, 0x20, // branch 10, loop2
    0xC8, 0x00  // end, r
};

// clang-format on

static uint32_t visual_notification_activity_flag;
static uint32_t visual_notification_led_handle;
static uint32_t detection_trigger_duration_ms = DEFAULT_DETECTION_TRIGGER_DURATION_MS;
static uint32_t detection_receive_duration_ms = DEFAULT_DETECTION_RECEIVE_DURATION_MS;
static uint32_t identify_unicast_duration_ms = DEFAULT_IDENTIFY_UNICAST_DURATION_MS;

static void handle_signal_detection_trigger(void)
{
    if (xTimerIsTimerActive(visual_notification_timer_handle))
    {
        return;
    }

    sight_init();
    sight_power_set(1);
    sight_channel_config(10);

    sight_program_load(detection_trigger_eng1,
                       sizeof(detection_trigger_eng1),
                       detection_trigger_eng2,
                       sizeof(detection_trigger_eng2),
                       detection_trigger_eng3,
                       sizeof(detection_trigger_eng3));

    sight_led_program_execute();

    xTimerChangePeriod(visual_notification_timer_handle,
                       pdMS_TO_TICKS(detection_trigger_duration_ms),
                       portMAX_DELAY);
}

static void handle_signal_detection_receive(void)
{
    if (xTimerIsTimerActive(visual_notification_timer_handle))
    {
        return;
    }

    sight_init();
    sight_power_set(1);
    vTaskDelay(pdMS_TO_TICKS(10));
    sight_channel_config(10);

    sight_program_load(NULL, 0, detection_receive_eng, sizeof(detection_receive_eng), NULL, 0);

    sight_led_program_execute();

    xTimerChangePeriod(visual_notification_timer_handle,
                       pdMS_TO_TICKS(detection_receive_duration_ms),
                       portMAX_DELAY);
}

static void handle_identify_unicast(void)
{
    if (xTimerIsTimerActive(visual_notification_timer_handle))
    {
        return;
    }

    sight_init();
    sight_power_set(1);
    vTaskDelay(pdMS_TO_TICKS(10));
    sight_channel_config(10);

    sight_program_load(NULL, 0, NULL, 0, identify_unicast_eng, sizeof(identify_unicast_eng));

    sight_led_program_execute();

    xTimerChangePeriod(visual_notification_timer_handle,
                       pdMS_TO_TICKS(identify_unicast_duration_ms),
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

static void activity_flag_set(uint32_t bit)
{
    visual_notification_activity_flag |= bit;
}

static void activity_flag_clear(uint32_t bit)
{
    visual_notification_activity_flag &= ~bit;
}

static void update_visual(void)
{
    led_command_t led_command = {
        .ui32Handle = visual_notification_led_handle,
        .ui32Id = LED_EFFECT_OFF,
        .ui32Repeat = 0,
    };
    led_send(&led_command);

    switch (visual_notification_activity_flag)
    {
    case 1:
        led_command.ui32Id = LED_EFFECT_PULSE1;
        break;
    case 2:
        led_command.ui32Id = LED_EFFECT_PULSE2;
        break;
    case 3:
        led_command.ui32Id = LED_EFFECT_PULSE3;
        break;
    case 4:
        led_command.ui32Id = LED_EFFECT_BREATHING;
        break;
    case 5:
        led_command.ui32Id = LED_EFFECT_BREATHING_PULSE1;
        break;
    case 6:
        led_command.ui32Id = LED_EFFECT_BREATHING_PULSE2;
        break;
    case 7:
        led_command.ui32Id = LED_EFFECT_BREATHING_PULSE3;
        break;
    default:
        led_command.ui32Id = LED_EFFECT_OFF;
        break;
    }

    led_send(&led_command);
}

static void visual_notification_task_setup(void)
{
    // Configure the LED that is connected to a GPIO with CTIMER output.
    const led_timer_config_t led_cfg = {
        .ui32Number = ACTIVITY_LED_TIMER_NUMBER,
        .ui32Segment = ACTIVITY_LED_TIMER_SEGMENT,
        .ui32Interrupt = ACTIVITY_LED_TIMER_INTERRUPT,
        .ui32ActiveLow = 0,
        .ui32Pin = ACTIVITY_LED,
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
        activity_flag_set(ACTIVITY_FLAG_DSP_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_DSP_STOP:
        activity_flag_clear(ACTIVITY_FLAG_DSP_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_MOTION_START:
        activity_flag_set(ACTIVITY_FLAG_MOTION_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_MOTION_STOP:
        activity_flag_clear(ACTIVITY_FLAG_MOTION_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_CHARGING:
        activity_flag_set(ACTIVITY_FLAG_CHARGING_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_CHARGING_COMPLETE:
        activity_flag_clear(ACTIVITY_FLAG_CHARGING_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_NOT_CHARGING:
        activity_flag_clear(ACTIVITY_FLAG_CHARGING_BIT);
        update_visual();
        break;

    case VISUAL_NOTIFICATION_SIGNAL_DETECTION_TRIGGER:
        handle_signal_detection_trigger();
        break;

    case VISUAL_NOTIFICATION_SIGNAL_DETECTION_RECEIVE:
        handle_signal_detection_receive();
        break;

    case VISUAL_NOTIFICATION_IDENTIFY_UNICAST:
        handle_identify_unicast();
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
    visual_notification_activity_flag = 0;

    visual_notification_queue_handle = xQueueCreate(8, sizeof(visual_notification_event_t));
    visual_notification_timer_handle = xTimerCreate("Visual Notification Timer",
                                                    pdMS_TO_TICKS(detection_trigger_duration_ms),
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

void visual_notification_duration_set(uint32_t duration_ms)
{
    uint32_t loop_count = duration_ms / DETECTION_TRIGGER_CYCLE_DURATION_MS;
    uint32_t clear_mask = 0x1F;
    uint32_t set_mask = loop_count;
    uint8_t *bit_field;

    bit_field = &detection_trigger_eng1[12];
    *bit_field &= ~clear_mask;
    *bit_field |= set_mask;

    bit_field = &detection_trigger_eng2[12];
    *bit_field &= ~clear_mask;
    *bit_field |= set_mask;

    bit_field = &detection_trigger_eng3[12];
    *bit_field &= ~clear_mask;
    *bit_field |= set_mask;

    detection_trigger_duration_ms = loop_count * DETECTION_TRIGGER_CYCLE_DURATION_MS;
}
