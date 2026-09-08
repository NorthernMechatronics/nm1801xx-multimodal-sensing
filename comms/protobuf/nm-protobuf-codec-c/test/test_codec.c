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
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "nm_codec.h"
#include "test_utils.h"

static uint8_t decode_buffer[2048];
static uint8_t stream_buffer[2048];

static void print_decoded(MessageType type, uint64_t timestamp, AccessTechnology at, KeyValuePair *pair, size_t len)
{
    printf("Message Type     : %s\n", MessageType_name(type));
    printf("Timestamp        : %lld\n", timestamp);
    printf("Acess Technology : %s\n", AccessTechnology_name(at));
    if (len > 0)
    {
        printf("KVP          : %lld\n", len);
        for (size_t i = 0; i < len; i++)
        {
            print_key_value_pair(&pair[i]);
            printf("\n");
        }
    }
}

static bool case1(bool display)
{
    size_t stream_size;
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    KeyValuePair pair[1];
    size_t pair_len;

    stream_size = nm_codec_encode_report(1234, ACCESS_TECHNOLOGY_LORA, NULL, 0, stream_buffer, 2048);
    if (stream_size == 0)
    {
        return false;
    }

    if (nm_codec_decode(stream_buffer, stream_size, &timestamp, &at, &type, pair, &pair_len, decode_buffer) != true)
    {
        return false;
    }

    if (type != MESSAGE_TYPE_REPORT)
    {
        return false;
    }

    if (timestamp != 1234)
    {
        return false;
    }

    if (display)
    {
        print_decoded(type, timestamp, at, pair, pair_len);
    }

    return true;
}

static bool case2(bool display)
{
    size_t stream_size;
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    KeyValuePair pair[1];
    size_t pair_len;

    stream_size = nm_codec_encode_request(2345, ACCESS_TECHNOLOGY_BLE, NULL, 0, stream_buffer, 2048);
    if (stream_size == 0)
    {
        return false;
    }

    if (nm_codec_decode(stream_buffer, stream_size, &timestamp, &at, &type, pair, &pair_len, decode_buffer) != true)
    {
        return false;
    }

    if (type != MESSAGE_TYPE_REQUEST)
    {
        return false;
    }

    if (timestamp != 2345)
    {
        return false;
    }

    if (display)
    {
        print_decoded(type, timestamp, at, pair, pair_len);
    }

    return true;
}

static bool case3(bool display)
{
    size_t stream_size;
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    KeyValuePair pair[1];
    size_t pair_len;

    stream_size = nm_codec_encode_response(3456, ACCESS_TECHNOLOGY_LORA, NULL, 0, stream_buffer, 2048);
    if (stream_size == 0)
    {
        return false;
    }

    if (nm_codec_decode(stream_buffer, stream_size, &timestamp, &at, &type, pair, &pair_len, decode_buffer) != true)
    {
        return false;
    }

    if (type != MESSAGE_TYPE_RESPONSE)
    {
        return false;
    }

    if (timestamp != 3456)
    {
        return false;
    }

    if (display)
    {
        print_decoded(type, timestamp, at, pair, pair_len);
    }

    return true;
}

static bool case4(bool display)
{
    size_t stream_size;
    uint64_t timestamp;
    AccessTechnology at;
    MessageType type;
    KeyValuePair pair[3];
    size_t pair_len;
    uint8_t bytes[5] = { 1, 2, 3, 4, 5 };
    ByteArray_t array = { .len = 5, .array = bytes};

    KeyValuePair decoded_pair[3];

    nm_pb_encode_key_value_pair_key_label(&pair[0], "label0");
    nm_pb_encode_key_value_pair_value_string(&pair[0], "value string");

    nm_pb_encode_key_value_pair_key_label(&pair[1], "label1");
    nm_pb_encode_key_value_pair_value_bytes(&pair[1], &array);
    stream_size = nm_codec_encode_report(1234, ACCESS_TECHNOLOGY_LORA, pair, 2, stream_buffer, 2048);
    if (stream_size == 0)
    {
        return false;
    }

    if (nm_codec_decode(stream_buffer, stream_size, &timestamp, &at, &type, decoded_pair, &pair_len, decode_buffer) != true)
    {
        return false;
    }

    if (type != MESSAGE_TYPE_REPORT)
    {
        return false;
    }

    if (timestamp != 1234)
    {
        return false;
    }

    if (display)
    {
        print_decoded(type, timestamp, at, pair, pair_len);
    }

    return true;
}

void test_codec(bool display)
{
    printf("test_codec\n");
    print_test_result("case1", case1(display));
    printf("\n");
    print_test_result("case2", case2(display));
    printf("\n");
    print_test_result("case3", case3(display));
    printf("\n");
    print_test_result("case4", case4(display));
    printf("\n");
}
