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
#include "nm_util.h"

#include "nm_codec.h"
#include "nm_pb.h"

#include "application_cfg.h"
#include "application_comms.h"
#include "application_mesh.h"

#include "application_message.h"
#include "application_message_decoder.h"

#define OSTREAM_BUFFER_SIZE (256)
static uint8_t ostream_buffer[OSTREAM_BUFFER_SIZE];

#define DECODE_BUFFER_SIZE (256)
static uint8_t decode_buffer[DECODE_BUFFER_SIZE];

#define DECODE_KEYVALUE_PAIR_SIZE (24)
static KeyValuePair kvp[DECODE_KEYVALUE_PAIR_SIZE];
static KeyValuePair reencode_kvp[DECODE_KEYVALUE_PAIR_SIZE];

static uint32_t print_protobuf_reencoded_message = 0;

static void relay_report_to_ble(const uint8_t *addr, AccessTechnology at, uint64_t timestamp, const size_t kvp_size)
{
    ByteArray_t ip6_addr_byte_array;
    size_t reencode_kvp_size;
    size_t ostream_size;

    // re-encode to accommodate any string, byte array, float, and uint32
    // payload.
    application_message_reencode(kvp, kvp_size, reencode_kvp, &reencode_kvp_size);

    ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
    ip6_addr_byte_array.array = (uint8_t *)addr;
    nm_pb_encode_key_value_pair_key_id(&reencode_kvp[reencode_kvp_size], MSG_KEY_PARAM_MESH_IP6_ADDRESS);
    nm_pb_encode_key_value_pair_value_bytes(&reencode_kvp[reencode_kvp_size], &ip6_addr_byte_array);
    reencode_kvp_size++;

    ostream_size = nm_codec_encode_report(
        timestamp, at, reencode_kvp, reencode_kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);

    application_comms_transmit(APP_RAT_BLE, ostream_buffer, ostream_size);

    application_cfg_load_nonpersist(APP_CFG_COMMS_PRINT_PROTOBUF_REENCODED_MESSAGE, &print_protobuf_reencoded_message);
    if (print_protobuf_reencoded_message)
    {
        am_util_stdio_printf("\r\nre-encoded REPORT message for relay over BLE: %u\r\n\r\n", ostream_size);
        nm_util_print_byte_array(ostream_buffer, ostream_size, ' ', 16);
        am_util_stdio_printf("\r\n");
    }
}

static void relay_response_to_ble(const uint8_t *addr, AccessTechnology at, uint64_t timestamp, const size_t kvp_size)
{
    ByteArray_t ip6_addr_byte_array;
    size_t reencode_kvp_size;
    size_t ostream_size;

    // re-encode to accommodate any string, byte array, float, and uint32
    // payload.
    application_message_reencode(kvp, kvp_size, reencode_kvp, &reencode_kvp_size);

    ip6_addr_byte_array.len = LRM_IP6_ADDRESS_SIZE;
    ip6_addr_byte_array.array = (uint8_t *)addr;
    nm_pb_encode_key_value_pair_key_id(&reencode_kvp[reencode_kvp_size], MSG_KEY_PARAM_MESH_IP6_ADDRESS);
    nm_pb_encode_key_value_pair_value_bytes(&reencode_kvp[reencode_kvp_size], &ip6_addr_byte_array);
    reencode_kvp_size++;

    ostream_size = nm_codec_encode_response(
        timestamp, at, reencode_kvp, reencode_kvp_size, ostream_buffer, OSTREAM_BUFFER_SIZE);

    application_comms_transmit(APP_RAT_BLE, ostream_buffer, ostream_size);

    application_cfg_load_nonpersist(APP_CFG_COMMS_PRINT_PROTOBUF_REENCODED_MESSAGE, &print_protobuf_reencoded_message);
    if (print_protobuf_reencoded_message)
    {
        am_util_stdio_printf("\r\nre-encoded RESPONSE message for relay over BLE: %u\r\n\r\n", ostream_size);
        nm_util_print_byte_array(ostream_buffer, ostream_size, ' ', 16);
        am_util_stdio_printf("\r\n");
    }
}

void application_message_decoder_mesh(const uint8_t *addr,
                                      uint32_t port,
                                      int32_t rssi,
                                      const uint8_t *stream_buffer,
                                      size_t stream_size)
{
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    size_t kvp_size;
    // ByteArray_t ip6_addr_byte_array;
    // size_t kvp_size, reencode_kvp_size;
    // size_t ostream_size;

    type = MESSAGE_TYPE_UNKNOWN;
    if (nm_codec_decode(
            stream_buffer, stream_size, &timestamp, &at, &type, kvp, &kvp_size, decode_buffer) !=
        true)
    {
        return;
    }

    application_message_print(type, timestamp, at, kvp, kvp_size);

    switch (type)
    {
    case MESSAGE_TYPE_REPORT:
        application_message_service_report(at, kvp, kvp_size);

        // Relay the received REPORT to the BLE client.
        // If no BLE client is connected, no transmission
        // will occur.
        relay_report_to_ble(addr, at, timestamp, kvp_size);
        break;

    case MESSAGE_TYPE_REQUEST:
        application_message_service_request(at, kvp, kvp_size);
        break;

    case MESSAGE_TYPE_RESPONSE:
        application_message_service_response(at, kvp, kvp_size);

        // Relay the received RESPONSE to the BLE client.
        // If no BLE client is connected, no transmission
        // will occur.
        relay_response_to_ble(addr, at, timestamp, kvp_size);
        break;

    case MESSAGE_TYPE_UNKNOWN:
    default:
        break;
    }
}
