/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2026, Northern Mechatronics, Inc.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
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
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdint.h>

#include <am_mcu_apollo.h>
#include <am_util.h>
#include <am_bsp.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>
#include <timers.h>

#include "nm_util.h"

#include "nm_pb.h"

#include "lrm_api.h"

#include "bq2515x_defs.h"
#include "bq2515x.h"
#include "bq2515x_hal.h"

#include "gas.h"
#include "imu.h"
#include "led.h"
#include "pmic.h"

#include "alert.h"
#include "visual_notification.h"

#include "application.h"
#include "application_ai.h"
#include "application_ble.h"
#include "application_cfg.h"
#include "application_comms.h"
#include "application_dsp.h"
#include "application_motion.h"
#include "application_message.h"
#include "application_task.h"

#define DEFAULT_RAT                        APP_RAT_MESH

static TaskHandle_t application_task_handle;
static QueueHandle_t application_task_queue;
static TimerHandle_t telemetry_timer_handle;

static uint8_t device_identifier[32];

static void on_pmic_charging_status_interrupt(uint32_t charging_status)
{

    if (charging_status == BQ2515X_CHRG_STAT_FULL)
    {
        visual_notification_event_send(VISUAL_NOTIFICATION_CHARGING_COMPLETE);
    }
    else if (charging_status == BQ2515X_CHRG_STAT_CHARGING)
    {
        visual_notification_event_send(VISUAL_NOTIFICATION_CHARGING);
    }
    else
    {
        visual_notification_event_send(VISUAL_NOTIFICATION_NOT_CHARGING);
    }
}

static void on_pmic_shipmode_interrupt(uint32_t flags)
{
    if (flags & 0x01000000)
    {
        application_led_set_effect(LED_EFFECT_ON);
    }
}

static void on_telemetry_timeout(TimerHandle_t handle)
{
    application_event_t event = {
        .type = APP_EVENT_TELEMETRY_TIMEOUT,
    };

    application_event_send(&event);
}

static void handle_telemetry_timeout(void)
{
    uint8_t str_message[48];
    gas_measurement_t measurement;

    am_hal_gpio_state_write(AM_BSP_GPIO_nGAS_EN, AM_HAL_GPIO_OUTPUT_CLEAR);
    vTaskDelay(pdMS_TO_TICKS(10));
    gas_setup();
    gas_measure(&measurement);
    am_hal_gpio_state_write(AM_BSP_GPIO_nGAS_EN, AM_HAL_GPIO_OUTPUT_SET);

    struct bq2515x_dev_s bq2515x_dev;
    uint32_t battery_voltage_uv;
    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_get_battery_voltage_blocking(&battery_voltage_uv, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);

    float battery_voltage = battery_voltage_uv / 1000000.0f;

    application_message_send_report_telemetry(0,
                                              device_identifier,
                                              NULL,
                                              battery_voltage,
                                              measurement.temperature,
                                              measurement.humidity,
                                              measurement.pressure);
    application_message_send_report_telemetry(0,
                                              "local",
                                              "ble",
                                              battery_voltage,
                                              measurement.temperature,
                                              measurement.humidity,
                                              measurement.pressure);

    uint32_t reporting_interval_ms;
    application_cfg_load_nonpersist(APP_CFG_REPORTING_INTERVAL_MS, &reporting_interval_ms);
    xTimerChangePeriod(telemetry_timer_handle, pdMS_TO_TICKS(reporting_interval_ms), portMAX_DELAY);

    am_util_stdio_printf("\r\nTelemetry report sent: battery_voltage=%.2f, temperature=%.2f, humidity=%.2f, pressure=%.2f\r\n\r\n",
                          (double)battery_voltage,
                          (double)measurement.temperature,
                          (double)measurement.humidity,
                          (double)measurement.pressure);
}

static void handle_dsp_start(void)
{
    application_ai_reset();
    application_dsp_config(0, 0);
    application_dsp_start();
    visual_notification_event_send(VISUAL_NOTIFICATION_DSP_START);
}

static void handle_dsp_stop(void)
{
    application_dsp_stop();
    visual_notification_event_send(VISUAL_NOTIFICATION_DSP_STOP);
}

static void handle_motion_start(void)
{
    application_motion_start();
    visual_notification_event_send(VISUAL_NOTIFICATION_MOTION_START);
}

static void handle_motion_stop(void)
{
    application_motion_stop();
    visual_notification_event_send(VISUAL_NOTIFICATION_MOTION_STOP);
}

static void handle_dsp_processing_complete(void)
{
    uint8_t *frame_data;
    uint32_t frame_energy;

    frame_data = application_dsp_frame_data();
    frame_energy = application_dsp_frame_energy();

    application_ai_infer(frame_data, frame_energy);
}

static void handle_signal_detection_trigger(int32_t detection_level)
{
    alert_message_t alert_message = {
        .event = ALERT_EVENT_TRIGGER,
        .payload = detection_level,
    };
    alert_event_send(&alert_message);
    visual_notification_event_send(VISUAL_NOTIFICATION_SIGNAL_DETECTION_TRIGGER);
}

static void handle_received_report_message(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size)
{
    // we will only handle multicast downlink from the mesh
    if (at != ACCESS_TECHNOLOGY_LORA)
    {
        return;
    }

    for (size_t i = 0; i < kvp_size; i++)
    {
        if (kvp[i].which_key != KeyValuePair_id_tag)
        {
            continue;
        }

        switch (kvp[i].key.id)
        {
        case MSG_KEY_PARAM_ALERT_LEVEL:
            visual_notification_event_send(VISUAL_NOTIFICATION_SIGNAL_DETECTION_RECEIVE);
            break;

        default:
            break;
        }
    }
}

static void handle_received_request_message(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size)
{
    // we will only handle multicast downlink from the mesh
    if (at != ACCESS_TECHNOLOGY_LORA)
    {
        return;
    }

    for (size_t i = 0; i < kvp_size; i++)
    {
        if (kvp[i].which_key != KeyValuePair_id_tag)
        {
            continue;
        }

        if (kvp[i].key.id == MSG_KEY_REQ_IDENTIFY_UNICAST)
        {
            visual_notification_event_send(VISUAL_NOTIFICATION_IDENTIFY_UNICAST);

            uint8_t ip6_address[LRM_IP6_ADDRESS_SIZE];
            uint8_t ip6_address_str[LRM_IP6_ADDRESS_STRING_SIZE];
            ByteArray_t *byte_array;
            byte_array = (ByteArray_t *)kvp[i].value.bytes_value.arg;
            memcpy(ip6_address, byte_array->array, LRM_IP6_ADDRESS_SIZE);
            lrm_ip6_address_to_string((lrm_ip6_address *)ip6_address, ip6_address_str, LRM_IP6_ADDRESS_STRING_SIZE);

            const char *device_name = NULL;
            application_cfg_load_nonpersist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);

            uint32_t jitter_max, jitter;
            application_cfg_load_nonpersist(APP_CFG_COMMS_TRANSMIT_JITTER_MAX_MS, &jitter_max);
            jitter = (uint32_t)nm_util_rand(500, jitter_max);
            vTaskDelay(pdMS_TO_TICKS(jitter));
            application_message_send_response_identify(0, ip6_address_str, device_name, true);
        }
        else if (kvp[i].key.id == MSG_KEY_REQ_IDENTIFY_MULTICAST)
        {
            uint8_t ip6_address[LRM_IP6_ADDRESS_SIZE];
            uint8_t ip6_address_str[LRM_IP6_ADDRESS_STRING_SIZE];
            ByteArray_t *byte_array;
            byte_array = (ByteArray_t *)kvp[i].value.bytes_value.arg;
            memcpy(ip6_address, byte_array->array, LRM_IP6_ADDRESS_SIZE);
            lrm_ip6_address_to_string((lrm_ip6_address *)ip6_address, ip6_address_str, LRM_IP6_ADDRESS_STRING_SIZE);

            const char *device_name = NULL;
            application_cfg_load_nonpersist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);

            uint32_t jitter_max, jitter;
            application_cfg_load_nonpersist(APP_CFG_COMMS_TRANSMIT_JITTER_MAX_MS, &jitter_max);
            jitter = (uint32_t)nm_util_rand(1000, jitter_max);
            vTaskDelay(pdMS_TO_TICKS(jitter));
            application_message_send_response_identify(0, ip6_address_str, device_name, true);
        }
    }
}


static void setup_device_id(void)
{
    nm_util_device_id(device_identifier);
}

static void application_task_setup(void)
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_nLORA_EN, g_AM_BSP_GPIO_nLORA_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nLORA_EN, AM_HAL_GPIO_OUTPUT_SET);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nGAS_EN, g_AM_BSP_GPIO_nGAS_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nGAS_EN, AM_HAL_GPIO_OUTPUT_SET);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nIMU_EN, g_AM_BSP_GPIO_nIMU_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nIMU_EN, AM_HAL_GPIO_OUTPUT_SET);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nSD_EN, g_AM_BSP_GPIO_nSD_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nSD_EN, AM_HAL_GPIO_OUTPUT_SET);

    am_hal_gpio_pinconfig(AM_BSP_GPIO_nSIGHT_EN, g_AM_BSP_GPIO_nSIGHT_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nSIGHT_EN, AM_HAL_GPIO_OUTPUT_SET);

    setup_device_id();

    application_led_setup();
    application_button_setup();
    application_cfg_init();

    pmic_setup();
    pmic_constant_charge_current_write(500000);

    pmic_interrupt_charging_status_register(on_pmic_charging_status_interrupt);
    pmic_interrupt_shipmode_register(on_pmic_shipmode_interrupt);
    pmic_interrupt_enable();

    application_motion_setup();

    application_dsp_setup();
    application_dsp_print_config();
    application_ai_setup();

    application_message_setup();
    application_message_service_report_register(handle_received_report_message);
    application_message_service_request_register(handle_received_request_message);

    application_comms_setup();
    application_comms_rat_enable(DEFAULT_RAT);

    application_alert_update_parameters();

    application_cli_setup();

    application_event_t event = {
        .type = APP_EVENT_DSP_START,
        .payload = NULL
    };
    application_event_send(&event);

    uint32_t visual_notification_duration_ms;
    application_cfg_load_nonpersist(APP_CFG_VISUAL_INDICATION_DURATION_MS, &visual_notification_duration_ms);
    visual_notification_duration_set(visual_notification_duration_ms);

    uint32_t reporting_interval_ms;
    application_cfg_load_nonpersist(APP_CFG_REPORTING_INTERVAL_MS, &reporting_interval_ms);
    xTimerChangePeriod(telemetry_timer_handle, pdMS_TO_TICKS(reporting_interval_ms), portMAX_DELAY);
}

static void application_task_loop(void)
{
    application_event_t event;

    if (xQueueReceive(application_task_queue, &event, portMAX_DELAY) == pdFALSE)
    {
        return;
    }

    if ((event.type >= APP_EVENT_BLE_START) && (event.type <= APP_EVENT_BLE_END))
    {
        application_ble_process_event(&event);
        return;
    }

    switch (event.type)
    {
    case APP_EVENT_RX_BLE:
        application_comms_process_receive(APP_RAT_BLE);
        break;

    case APP_EVENT_RX_LORAWAN:
        application_comms_process_receive(APP_RAT_LORAWAN);
        break;

    case APP_EVENT_RX_MESH:
        application_comms_process_receive(APP_RAT_MESH);
        break;

    case APP_EVENT_TELEMETRY_TIMEOUT:
        handle_telemetry_timeout();
        break;

    case APP_EVENT_DEVICE_RESET:
        NVIC_SystemReset();
        break;

    case APP_EVENT_DSP_START:
        handle_dsp_start();
        break;

    case APP_EVENT_DSP_STOP:
        handle_dsp_stop();
        break;

    case APP_EVENT_DSP_DMA_COMPLETE:
        application_dsp_step();
        break;

    case APP_EVENT_DSP_PROCESSING_COMPLETE:
        handle_dsp_processing_complete();
        break;

    case APP_EVENT_MOTION_START:
        handle_motion_start();
        break;

    case APP_EVENT_MOTION_STOP:
        handle_motion_stop();
        break;

    case APP_EVENT_MOTION_TRIGGERED:
        application_motion_handle_event();
        break;

    case APP_EVENT_SIGNAL_DETECTED:
        handle_signal_detection_trigger((int32_t)event.payload);
        break;

    default:
        break;
    }
}

static void application_task(void *parameter)
{
    application_task_setup();
    while (1)
    {
        application_task_loop();
    }
}

void application_task_create(uint32_t priority)
{
    telemetry_timer_handle = xTimerCreate("report",
                                          pdMS_TO_TICKS(600000),
                                          pdFALSE,
                                          NULL,
                                          on_telemetry_timeout);
    application_task_queue = xQueueCreate(10, sizeof(application_event_t));
    xTaskCreate(application_task, "application", 512, 0, priority, &application_task_handle);
}

void application_event_send(application_event_t *event)
{
    BaseType_t context_switch;

    if (application_task_queue == NULL)
    {
        return;
    }

    if (xPortIsInsideInterrupt() == pdTRUE)
    {
        context_switch = pdFALSE;
        xQueueSendFromISR(application_task_queue, event, &context_switch);
        portYIELD_FROM_ISR(context_switch);
    }
    else
    {
        // Return immediately if the queue is full.
        xQueueSend(application_task_queue, event, 0);
    }
}

void application_alert_update_parameters(void)
{
    alert_settings_t settings;

    application_cfg_load_nonpersist(APP_CFG_ALERT_DURATION_MAX_MS, &settings.duration_max_ms);
    application_cfg_load_nonpersist(APP_CFG_ALERT_INTERVAL_INITIAL_MS, &settings.interval_initial_ms);
    application_cfg_load_nonpersist(APP_CFG_ALERT_INTERVAL_MAX_MS, &settings.interval_max_ms);
    application_cfg_load_nonpersist(APP_CFG_ALERT_INTERVAL_BACKOFF_FACTOR_F, &settings.interval_backoff_factor_f);

    alert_settings_set(&settings);
}
