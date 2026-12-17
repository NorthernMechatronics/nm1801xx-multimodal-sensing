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
#include "application_cfg.h"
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
    case MSG_KEY_PROFILE:
        return "PROFILE";

    case MSG_KEY_PARAM_DEVICE_ID:
        return "DEVICE_ID";
    case MSG_KEY_PARAM_DEVICE_NAME_STR:
        return "DEVICE_NAME";
    case MSG_KEY_PARAM_DEVICE_USER:
        return "DEVICE_USER";
    case MSG_KEY_PARAM_DEVICE_BATTERY_VOLTAGE:
        return "DEVICE_BATTERY_VOLTAGE";
    case MSG_KEY_PARAM_DEVICE_TEMPERATURE:
        return "DEVICE_TEMPERATURE";

    case MSG_KEY_PARAM_MESH_PANID:
        return "MESH_PANID";
    case MSG_KEY_PARAM_MESH_EXTENDED_PANID:
        return "MESH_EXTENDED_PANID";
    case MSG_KEY_PARAM_MESH_LOCAL_PREFIX:
        return "MESH_LOCAL_PREFIX";
    case MSG_KEY_PARAM_MESH_NETWORK_KEY:
        return "MESH_NETWORK_KEY";
    case MSG_KEY_PARAM_MESH_PKSC:
        return "MESH_PKSC";
    case MSG_KEY_PARAM_MESH_RADIO_SF:
        return "MESH_RADIO_SF";
    case MSG_KEY_PARAM_MESH_RADIO_BW:
        return "MESH_RADIO_BW";
    case MSG_KEY_PARAM_MESH_RADIO_POWER:
        return "MESH_RADIO_POWER";
    case MSG_KEY_PARAM_MESH_RADIO_FREQ_HZ:
        return "MESH_RADIO_FREQ_HZ";
    case MSG_KEY_PARAM_MESH_RSSI:
        return "MESH_RSSI";
    case MSG_KEY_PARAM_MESH_IP6_ADDRESS:
        return "MESH_IP6_ADDRESS";
    case MSG_KEY_PARAM_MESH_UDP_PORT:
        return "MESH_UDP_PORT";
    case MSG_KEY_PARAM_MESH_UDP_BIND_RX_ADDRESS:
        return "MESH_UDP_BIND_RX_ADDRESS";
    case MSG_KEY_PARAM_MESH_UDP_BIND_TX_ADDRESS:
        return "MESH_UDP_BIND_TX_ADDRESS";

    case MSG_KEY_PARAM_LORAWAN_DEV_EUI:
        return "LORAWAN_DEV_EUI";
    case MSG_KEY_PARAM_LORAWAN_JOIN_EUI:
        return "LORAWAN_JOIN_EUI";
    case MSG_KEY_PARAM_LORAWAN_APP_KEY:
        return "LORAWAN_APP_KEY";
    case MSG_KEY_PARAM_LORAWAN_NWK_KEY:
        return "LORAWAN_NWK_KEY";
    case MSG_KEY_PARAM_LORAWAN_REGION:
        return "LORAWAN_REGION";

    case MSG_KEY_PARAM_ALERT_LEVEL:
        return "ALERT_LEVEL";

    case MSG_KEY_PARAM_TEXT:
        return "TEXT";

    case MSG_KEY_PARAM_TEMPERATURE:
        return "TEMPERATURE";
    case MSG_KEY_PARAM_RELATIVE_HUMIDITY:
        return "RELATIVE_HUMIDITY";
    case MSG_KEY_PARAM_BAROMETRIC_PRESSURE:
        return "BAROMETRIC_PRESSURE";
    case MSG_KEY_PARAM_AIR_QUALITY_INDEX:
        return "AIR_QUALITY_INDEX";

    case MSG_KEY_PARAM_ACCEL_X:
        return "ACCEL_X";
    case MSG_KEY_PARAM_ACCEL_Y:
        return "ACCEL_Y";
    case MSG_KEY_PARAM_ACCEL_Z:
        return "ACCEL_Z";

    case MSG_KEY_PARAM_GYRO_X:
        return "GYRO_X";
    case MSG_KEY_PARAM_GYRO_Y:
        return "GYRO_Y";
    case MSG_KEY_PARAM_GYRO_Z:
        return "GYRO_Z";

    case MSG_KEY_PARAM_MAG_X:
        return "MAG_X";
    case MSG_KEY_PARAM_MAG_Y:
        return "MAG_Y";
    case MSG_KEY_PARAM_MAG_Z:
        return "MAG_Z";

    case MSG_KEY_PARAM_HEADING:
        return "HEADING";

    case MSG_KEY_PARAM_QUATERNION_X:
        return "QUATERNION_X";
    case MSG_KEY_PARAM_QUATERNION_Y:
        return "QUATERNION_Y";
    case MSG_KEY_PARAM_QUATERNION_Z:
        return "QUATERNION_Z";
    case MSG_KEY_PARAM_QUATERNION_W:
        return "QUATERNION_W";

    case MSG_KEY_REQ_PROFILE:
        return "REQ_PROFILE";
    case MSG_KEY_REQ_STATUS:
        return "REQ_STATUS";
    case MSG_KEY_REQ_PARAM_SET_UNICAST:
        return "REQ_PARAM_SET_UNICAST";
    case MSG_KEY_REQ_PARAM_SET_MULTICAST:
        return "REQ_PARAM_SET_MULTICAST";
    case MSG_KEY_REQ_IDENTIFY_UNICAST:
        return "REQ_IDENTIFY_UNICAST";
    case MSG_KEY_REQ_IDENTIFY_MULTICAST:
        return "REQ_IDENTIFY_MULTICAST";

    case MSG_KEY_RESP_PROFILE:
        return "RESP_PROFILE";
    case MSG_KEY_RESP_STATUS:
        return "RESP_STATUS";
    case MSG_KEY_RESP_IDENTIFY_UNICAST:
        return "RESP_IDENTIFY_UNICAST";
    case MSG_KEY_RESP_IDENTIFY_MULTICAST:
        return "RESP_IDENTIFY_MULTICAST";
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

void application_message_send_report_alert(uint64_t timestamp_utc0,
                                           const char *device_user,
                                           const char *address,
                                           int32_t alert_level)
{
    KeyValuePair kvp[4];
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

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_ALERT_LEVEL);
    nm_pb_encode_key_value_pair_value_sint32(&kvp[kvp_size], alert_level);
    kvp_size++;

    if (device_user)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_DEVICE_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], device_user);
        kvp_size++;
    }

    size_t stream_size;
    if (address == NULL)
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        ByteArray_t ip6_addr_byte_array;
        ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
        ip6_addr_byte_array.array = (uint8_t *)application_mesh_address_get();
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_MESH_IP6_ADDRESS);
        nm_pb_encode_key_value_pair_value_bytes(&kvp[kvp_size], &ip6_addr_byte_array);
        kvp_size++;

        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_unicast(address, ostream_buffer, stream_size);
    }
}

void application_message_send_report_telemetry(uint64_t timestamp_utc0,
                                               const char *device_user,
                                               const char *address,
                                               float battery_voltage,
                                               float temperature,
                                               float humidity,
                                               float pressure)
{
    KeyValuePair kvp[7];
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

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_DEVICE_BATTERY_VOLTAGE);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], battery_voltage);
    kvp_size++;

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_TEMPERATURE);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], temperature);
    kvp_size++;

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_RELATIVE_HUMIDITY);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], humidity);
    kvp_size++;

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_BAROMETRIC_PRESSURE);
    nm_pb_encode_key_value_pair_value_float(&kvp[kvp_size], pressure);
    kvp_size++;

    if (device_user)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_DEVICE_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], device_user);
        kvp_size++;
    }

    size_t stream_size;
    if (address == NULL)
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        ByteArray_t ip6_addr_byte_array;
        ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
        ip6_addr_byte_array.array = (uint8_t *)application_mesh_address_get();
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_MESH_IP6_ADDRESS);
        nm_pb_encode_key_value_pair_value_bytes(&kvp[kvp_size], &ip6_addr_byte_array);
        kvp_size++;

        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_unicast(address, ostream_buffer, stream_size);
    }
}

void application_message_send_report_text(uint64_t timestamp_utc0,
                                          const char *device_user,
                                          const char *address,
                                          const char *content)
{
    KeyValuePair kvp[3];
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

    nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_TEXT);
    nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], content);
    kvp_size++;

    if (device_user)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_DEVICE_USER);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], device_user);
        kvp_size++;
    }

    size_t stream_size;
    if (address == NULL)
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_multicast(ostream_buffer, stream_size);
    }
    else if (strcmp(address, "ble") == 0)
    {
        ByteArray_t ip6_addr_byte_array;
        ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
        ip6_addr_byte_array.array = (uint8_t *)application_mesh_address_get();
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_MESH_IP6_ADDRESS);
        nm_pb_encode_key_value_pair_value_bytes(&kvp[kvp_size], &ip6_addr_byte_array);
        kvp_size++;

        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_ble_transmit(ostream_buffer, stream_size);
    }
    else
    {
        stream_size = nm_codec_encode_report(
            timestamp, ACCESS_TECHNOLOGY_LORA, kvp, kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);
        if (stream_size == 0)
        {
            return;
        }

        application_mesh_transmit_unicast(address, ostream_buffer, stream_size);
    }
}

void application_message_send_request_identify(uint64_t timestamp_utc0, const char *address, bool multicast)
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

    ByteArray_t ip6_addr_byte_array;
    ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
    ip6_addr_byte_array.array = (uint8_t *)application_mesh_address_get();
    if (multicast)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_REQ_IDENTIFY_MULTICAST);
    }
    else
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_REQ_IDENTIFY_UNICAST);
    }
    nm_pb_encode_key_value_pair_value_bytes(&kvp[kvp_size], &ip6_addr_byte_array);
    kvp_size++;

    size_t stream_size = nm_codec_encode_request(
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
        application_mesh_transmit_unicast(address, ostream_buffer, stream_size);
    }
}

void application_message_send_response_identify(uint64_t timestamp_utc0,
                                                const char *address,
                                                const char *device_name,
                                                bool multicast)
{
    KeyValuePair kvp[4];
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

    ByteArray_t ip6_addr_byte_array;
    ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
    ip6_addr_byte_array.array = (uint8_t *)application_mesh_address_get();
    if (multicast)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_RESP_IDENTIFY_MULTICAST);
    }
    else
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_RESP_IDENTIFY_UNICAST);
    }
    nm_pb_encode_key_value_pair_value_bytes(&kvp[kvp_size], &ip6_addr_byte_array);
    kvp_size++;

    if (device_name)
    {
        nm_pb_encode_key_value_pair_key_id(&kvp[kvp_size], MSG_KEY_PARAM_DEVICE_NAME_STR);
        nm_pb_encode_key_value_pair_value_string(&kvp[kvp_size], device_name);
        kvp_size++;
    }

    size_t stream_size = nm_codec_encode_response(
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
        application_mesh_transmit_unicast(address, ostream_buffer, stream_size);
    }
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
