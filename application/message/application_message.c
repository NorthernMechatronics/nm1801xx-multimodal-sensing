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
#include <stddef.h>

#include <am_util.h>

#include <FreeRTOS.h>
#include <task.h>

#include "nm_codec.h"
#include "nm_pb.h"

#include "application_ble.h"
#include "application_comms.h"

#if defined(RAT_LORAWAN_ENABLE)
#include "application_lorawan.h"
#endif

#include "application_mesh.h"

#include "application_message.h"
#include "application_message_decoder.h"

#define OSTREAM_BUFFER_SIZE (256)
static uint8_t ostream_buffer[OSTREAM_BUFFER_SIZE];

static application_message_service_callback_t report_callback;
static application_message_service_callback_t request_callback;
static application_message_service_callback_t response_callback;

const char *application_message_key(message_key_t key)
{
    switch (key)
    {
    case APP_COMMS_MSG_KEY_TEMPERATURE:
        return "APP_COMMS_MSG_KEY_TEMPERATURE";
    case APP_COMMS_MSG_KEY_RELATIVE_HUMIDITY:
        return "APP_COMMS_MSG_KEY_RELATIVE_HUMIDITY";
    case APP_COMMS_MSG_KEY_BAROMETRIC_PRESSURE:
        return "APP_COMMS_MSG_KEY_BAROMETRIC_PRESSURE";
    case APP_COMMS_MSG_KEY_AIR_QUALITY_INDEX:
        return "APP_COMMS_MSG_KEY_AIR_QUALITY_INDEX";
    case APP_COMMS_MSG_KEY_HEADING:
        return "APP_COMMS_MSG_KEY_HEADING";
    case APP_COMMS_MSG_KEY_POSITION_ALTITUDE:
        return "APP_COMMS_MSG_KEY_POSITION_ALTITUDE";
    case APP_COMMS_MSG_KEY_POSITION_LATITUDE:
        return "APP_COMMS_MSG_KEY_POSITION_LATITUDE";
    case APP_COMMS_MSG_KEY_POSITION_LONGITUDE:
        return "APP_COMMS_MSG_KEY_POSITION_LONGITUDE";
    case APP_COMMS_MSG_KEY_SIGNAL_DETECTED:
        return "APP_COMMS_MSG_KEY_SIGNAL_DETECTED";
    case APP_COMMS_MSG_KEY_IP6_ADDRESS:
        return "APP_COMMS_MSG_KEY_IP6_ADDRESS";
    case APP_COMMS_MSG_KEY_PORT:
        return "APP_COMMS_MSG_KEY_PORT";
    case APP_COMMS_MSG_KEY_RSSI:
        return "APP_COMMS_MSG_KEY_RSSI";
    case APP_COMMS_MSG_KEY_USER:
        return "APP_COMMS_MSG_KEY_USER";
    case APP_COMMS_MSG_KEY_TEXT:
        return "APP_COMMS_MSG_KEY_TEXT";
    case APP_COMMS_MSG_KEY_SHIPMODE_GET:
        return "APP_COMMS_MSG_KEY_SHIPMODE_GET";
    case APP_COMMS_MSG_KEY_SHIPMODE_SET:
        return "APP_COMMS_MSG_KEY_SHIPMODE_SET";
    case APP_COMMS_MSG_KEY_DEVEUI_GET:
        return "APP_COMMS_MSG_KEY_DEVEUI_GET";
    }

    return "UNKNOWN";
}

void application_message_setup(void)
{
    report_callback = NULL;
    request_callback = NULL;
    response_callback = NULL;

    application_ble_register_decoder(application_message_decoder_ble);
#if defined(RAT_LORAWAN_ENABLE)
    application_lorawan_register_decoder(application_message_decoder_lorawan);
#endif
    application_mesh_register_decoder(application_message_decoder_mesh);
}

void application_message_send_report_detection(uint64_t timestamp_utc0,
                                               const char *sender,
                                               const char *address,
                                               int32_t detection_level)
{
    KeyValuePair kvp[3];
    uint32_t kvp_size = 0;
    uint64_t timestamp;

    if (timestamp_utc0 == 0)
    {
        timestamp = xTaskGetTickCount();
    }
    else
    {
        timestamp = timestamp_utc0;
    }

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_SIGNAL_DETECTED);
    nm_pb_encode_key_value_pair_value_sint32(&kvp[kvp_size], detection_level);
    kvp_size++;

    if (sender)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], sender);
        kvp_size++;
    }

    size_t stream_size = nm_codec_encode_report(
        timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
    if (stream_size == 0)
    {
        return;
    }

    if (address == NULL)
    {
        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        application_mesh_transmit_unicast(ostream_buffer, address, stream_size);
    }
}

void application_message_send_report_telemetry(uint64_t timestamp_utc0,
                                               const char *sender,
                                               const char *address,
                                               float temperature,
                                               float humidity,
                                               float pressure)
{
    KeyValuePair kvp[5];
    uint32_t kvp_size = 0;
    uint64_t timestamp;

    if (timestamp_utc0 == 0)
    {
        timestamp = xTaskGetTickCount();
    }
    else
    {
        timestamp = timestamp_utc0;
    }

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_TEMPERATURE);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], temperature);
    kvp_size++;

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_RELATIVE_HUMIDITY);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], humidity);
    kvp_size++;

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_BAROMETRIC_PRESSURE);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], pressure);
    kvp_size++;

    if (sender)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], sender);
        kvp_size++;
    }

    size_t stream_size = nm_codec_encode_report(
        timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
    if (stream_size == 0)
    {
        return;
    }

    if (address == NULL)
    {
        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        application_mesh_transmit_unicast(ostream_buffer, address, stream_size);
    }
}

void application_message_send_report_text(uint64_t timestamp_utc0,
                                          const char *sender,
                                          const char *address,
                                          const char *content)
{
    KeyValuePair kvp[2];
    uint32_t kvp_size = 0;
    uint64_t timestamp;

    if (content == NULL)
    {
        return;
    }

    if (timestamp_utc0 == 0)
    {
        timestamp = xTaskGetTickCount();
    }
    else
    {
        timestamp = timestamp_utc0;
    }

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_TEXT);
    nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], content);
    kvp_size++;

    if (sender)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], sender);
        kvp_size++;
    }

    size_t stream_size = nm_codec_encode_report(
        timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
    if (stream_size == 0)
    {
        return;
    }

    if (address == NULL)
    {
        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        application_mesh_transmit_unicast(ostream_buffer, address, stream_size);
    }
}

void application_message_send_response_shipmode(uint64_t timestamp_utc0, bool shipmode)
{
    KeyValuePair kvp[2];
    uint32_t kvp_size = 0;
    uint64_t timestamp;

    if (timestamp_utc0 == 0)
    {
        timestamp = xTaskGetTickCount();
    }
    else
    {
        timestamp = timestamp_utc0;
    }

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], APP_COMMS_MSG_KEY_SHIPMODE_GET);
    nm_pb_encode_key_value_pair_value_bool(&kvp[kvp_size], shipmode);
    kvp_size++;

    size_t stream_size = nm_codec_encode_response(
        timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
    if (stream_size == 0)
    {
        return;
    }

    application_ble_transmit(ostream_buffer, stream_size);
}

void application_message_service_report_register(application_message_service_callback_t callback)
{
    report_callback = callback;
}

void application_message_service_report(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size)
{
    if (report_callback)
    {
        report_callback(at, kvp, kvp_size);
    }
}

void application_message_service_request_register(application_message_service_callback_t callback)
{
    request_callback = callback;
}

void application_message_service_request(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size)
{
    if (request_callback)
    {
        request_callback(at, kvp, kvp_size);
    }
}

void application_message_service_response_register(application_message_service_callback_t callback)
{
    response_callback = callback;
}

void application_message_service_response(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size)
{
    if (response_callback)
    {
        response_callback(at, kvp, kvp_size);
    }
}
