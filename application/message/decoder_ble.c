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
#include <string.h>

#include "nm_codec.h"
#include "nm_pb.h"

#include "application.h"
#include "application_cfg.h"
#include "application_comms.h"
#include "application_mesh.h"

#include "application_message.h"
#include "application_message_decoder.h"

#include "visual_notification.h"

#define OSTREAM_BUFFER_SIZE (256)
static uint8_t ostream_buffer[OSTREAM_BUFFER_SIZE];

#define DECODE_BUFFER_SIZE (256)
static uint8_t decode_buffer[DECODE_BUFFER_SIZE];

#define DECODE_KEYVALUE_PAIR_SIZE (24)
static KeyValuePair kvp[DECODE_KEYVALUE_PAIR_SIZE];

static void decode_ble_request(KeyValuePair *kvp, size_t kvp_size)
{
    char ip6_addr_str[LRM_IP6_ADDRESS_STRING_SIZE + 1];
    for (size_t i = 0; i < kvp_size; i++)
    {
        switch (kvp[i].key.id)
        {
        case MSG_KEY_REQ_IDENTIFY_UNICAST:
            ByteArray_t ip6_addr_byte_array;
            memcpy(&ip6_addr_byte_array, kvp[i].value.bytes_value.arg, sizeof(ByteArray_t));
            if (memcmp(ip6_addr_byte_array.array, application_mesh_address_get(), LRM_IP6_ADDRESS_SIZE) == 0)
            {
                // respond locally
                const char *device_name = NULL;
                application_cfg_load_nonpersist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);
                application_message_send_response_identify(0, "ble", device_name, false);
                visual_notification_event_send(VISUAL_NOTIFICATION_IDENTIFY_UNICAST);
            }
            else
            {
                // forward the request to the appropriate node in the mesh
                memset(ip6_addr_str, 0, sizeof(ip6_addr_str));
                lrm_ip6_address_to_string((const lrm_ip6_address *)ip6_addr_byte_array.array, ip6_addr_str, LRM_IP6_ADDRESS_STRING_SIZE + 1);
                application_message_send_request_identify(0, ip6_addr_str, false);
            }
            break;

        case MSG_KEY_REQ_IDENTIFY_MULTICAST:
            const char *device_name = NULL;
            application_cfg_load_nonpersist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);
            application_message_send_request_identify(0, NULL, true);
            application_message_send_response_identify(0, "ble", device_name, true);
            break;

        default:
            break;
        }
    }
}

void application_message_decoder_ble(const uint8_t *stream_buffer, size_t stream_size)
{
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    ByteArray_t ip6_addr_byte_array;
    size_t kvp_size;
    size_t ostream_size;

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
        // Multicast the REPORT to the entire mesh.
        application_comms_transmit(APP_RAT_MESH, stream_buffer, stream_size);
        break;

    case MESSAGE_TYPE_REQUEST:
        decode_ble_request(kvp, kvp_size);
        break;

    case MESSAGE_TYPE_UNKNOWN:
    default:
        break;
    }
}
