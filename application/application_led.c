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

#include "led.h"

#define APPLICATION_LED                 AM_BSP_GPIO_LED_RED
#define APPLICATION_LED_TIMER_NUMBER    (1)
#define APPLICATION_LED_TIMER_SEGMENT   AM_HAL_CTIMER_TIMERA
#define APPLICATION_LED_TIMER_INTERRUPT AM_HAL_CTIMER_INT_TIMERA1C0

static uint32_t led_handle;

static void on_led_ctimer(void)
{
    led_interrupt_service(led_handle);
}

static void setup_led(void)
{
    // Configure the LED that is connected to a GPIO with CTIMER output.
    const led_timer_config_t led_cfg = {
        .ui32Number = APPLICATION_LED_TIMER_NUMBER,
        .ui32Segment = APPLICATION_LED_TIMER_SEGMENT,
        .ui32Interrupt = APPLICATION_LED_TIMER_INTERRUPT,
        .ui32ActiveLow = 0,
        .ui32Pin = APPLICATION_LED,
        .pfnInterruptService = on_led_ctimer,
    };

    led_config(&led_handle, &led_cfg);
}

void application_led_setup(void)
{
    setup_led();
}

void application_led_set_effect(uint32_t effect)
{
    led_command_t led_command = {
        .ui32Handle = led_handle,
        .ui32Id = LED_EFFECT_OFF,
        .ui32Repeat = 0,
    };

    led_command.ui32Id = effect;
    led_send(&led_command);
}

uint32_t application_led_get_handle(void)
{
    return led_handle;
}
