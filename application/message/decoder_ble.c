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

#include "nm_codec.h"
#include "nm_pb.h"

#include "application.h"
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

static void decode_ble_request(KeyValuePair *kvp, size_t kvp_size)
{
    for (size_t i = 0; i < kvp_size; i++)
    {
        if (kvp[i].key.id == APP_COMMS_MSG_KEY_SHIPMODE_SET)
        {
            if (kvp[i].value.bool_value == true)
            {
                application_event_t event = {
                    .type = APP_EVENT_SHIPMODE_ENTER,
                };
                application_event_send(&event);
            }
            else
            {
                application_event_t event = {
                    .type = APP_EVENT_SHIPMODE_EXIT,
                };
                application_event_send(&event);
            }
        }

        else if (kvp[i].key.id == APP_COMMS_MSG_KEY_SHIPMODE_GET)
        {
            application_message_send_response_shipmode(0, application_shipmode_get());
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
