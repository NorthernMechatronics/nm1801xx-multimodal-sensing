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
#include <pb_encode.h>
#include <pb_decode.h>
#include "nm_pb.h"

#include "test_utils.h"

static uint8_t scratch_buffer[2048];
static uint8_t stream_buffer[2048];

#define KEY_VALUE_PAIR_NUM  (9)

static bool case1(bool display)
{
    pb_ostream_t ostream;
    ostream = pb_ostream_from_buffer(stream_buffer, sizeof(stream_buffer));

    KeyValuePair encoded_pair[KEY_VALUE_PAIR_NUM] = {0};
    nm_pb_encode_key_value_pair_key_label(&encoded_pair[0], "label0");
    nm_pb_encode_key_value_pair_value_bool(&encoded_pair[0], true);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[1], "label1");
    nm_pb_encode_key_value_pair_value_sint32(&encoded_pair[1], -12);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[2], "label2");
    nm_pb_encode_key_value_pair_value_uint32(&encoded_pair[2], 12);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[3], "label3");
    nm_pb_encode_key_value_pair_value_sint64(&encoded_pair[3], -34);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[4], "label4");
    nm_pb_encode_key_value_pair_value_uint64(&encoded_pair[4], 34);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[5], "label5");
    nm_pb_encode_key_value_pair_value_float(&encoded_pair[5], 56.78f);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[6], "label6");
    nm_pb_encode_key_value_pair_value_double(&encoded_pair[6], 67.89);

    nm_pb_encode_key_value_pair_key_label(&encoded_pair[7], "label7");
    nm_pb_encode_key_value_pair_value_string(&encoded_pair[7], "value string");

    uint8_t array[] = {1, 2, 3, 4, 5, 6};
    ByteArray_t encoded_byte_array;
    encoded_byte_array.array = array;
    encoded_byte_array.len = 6;
    nm_pb_encode_key_value_pair_key_label(&encoded_pair[8], "label8");
    nm_pb_encode_key_value_pair_value_bytes(&encoded_pair[8], &encoded_byte_array);

    Payload encoded_payload;
    KeyValuePairList_t encoded_list;

    nm_pb_encode_payload(&encoded_payload, &encoded_list, encoded_pair, KEY_VALUE_PAIR_NUM);
    if (!pb_encode(&ostream, Payload_fields, &encoded_payload))
    {
        fprintf(stderr, "Encoding failed: %s\n", PB_GET_ERROR(&ostream));
        return false;
    }

    if (display)
    {
        printf("Encoded Output:\n");
        print_byte_array(stream_buffer, ostream.bytes_written);
        printf("\n");
    }

    pb_istream_t istream;
    istream = pb_istream_from_buffer(stream_buffer, ostream.bytes_written);

    Payload decoded_payload;
    KeyValuePairList_t decoded_list;
    KeyValuePair decoded_pair[KEY_VALUE_PAIR_NUM] = {0}; 
    nm_pb_decode_payload(&decoded_payload, &decoded_list, decoded_pair, scratch_buffer);
    if (!pb_decode(&istream, Payload_fields, &decoded_payload))
    {
        fprintf(stderr, "Decoding failed: %s\n", PB_GET_ERROR(&istream));
        return false;
    }

    for (size_t i = 0; i < decoded_list.len; i++)
    {
        if (!key_value_pair_equal(&encoded_pair[i], &decoded_pair[i]))
        {
            return false;
        }
    }

    if (display)
    {
        printf("Decoded Content:\n");
        for (size_t i = 0; i < decoded_list.len; i++)
        {
            print_key_value_pair(&decoded_list.pair[i]);
            printf("\n");
        }
    }

    return true;
}

static bool case2(bool display)
{
    pb_ostream_t ostream;
    ostream = pb_ostream_from_buffer(stream_buffer, sizeof(stream_buffer));

    KeyValuePair encoded_pair[KEY_VALUE_PAIR_NUM] = {0};
    nm_pb_encode_key_value_pair_key_id(&encoded_pair[0], 0);
    nm_pb_encode_key_value_pair_value_bool(&encoded_pair[0], true);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[1], 1);
    nm_pb_encode_key_value_pair_value_sint32(&encoded_pair[1], -12);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[2], 2);
    nm_pb_encode_key_value_pair_value_uint32(&encoded_pair[2], 12);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[3], 3);
    nm_pb_encode_key_value_pair_value_sint64(&encoded_pair[3], -34);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[4], 4);
    nm_pb_encode_key_value_pair_value_uint64(&encoded_pair[4], 34);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[5], 5);
    nm_pb_encode_key_value_pair_value_float(&encoded_pair[5], 56.78f);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[6], 6);
    nm_pb_encode_key_value_pair_value_double(&encoded_pair[6], 67.89);

    nm_pb_encode_key_value_pair_key_id(&encoded_pair[7], 7);
    nm_pb_encode_key_value_pair_value_string(&encoded_pair[7], "value string");

    uint8_t array[] = {1, 2, 3, 4, 5, 6};
    ByteArray_t encoded_byte_array;
    encoded_byte_array.array = array;
    encoded_byte_array.len = 6;
    nm_pb_encode_key_value_pair_key_id(&encoded_pair[8], 8);
    nm_pb_encode_key_value_pair_value_bytes(&encoded_pair[8], &encoded_byte_array);

    Payload encoded_payload;
    KeyValuePairList_t encoded_list;

    nm_pb_encode_payload(&encoded_payload, &encoded_list, encoded_pair, KEY_VALUE_PAIR_NUM);
    if (!pb_encode(&ostream, Payload_fields, &encoded_payload))
    {
        fprintf(stderr, "Encoding failed: %s\n", PB_GET_ERROR(&ostream));
        return false;
    }

    if (display)
    {
        printf("Encoded Output:\n");
        print_byte_array(stream_buffer, ostream.bytes_written);
        printf("\n");
    }

    pb_istream_t istream;
    istream = pb_istream_from_buffer(stream_buffer, ostream.bytes_written);

    Payload decoded_payload;
    KeyValuePairList_t decoded_list;
    KeyValuePair decoded_pair[KEY_VALUE_PAIR_NUM] = {0}; 
    nm_pb_decode_payload(&decoded_payload, &decoded_list, decoded_pair, scratch_buffer);
    if (!pb_decode(&istream, Payload_fields, &decoded_payload))
    {
        fprintf(stderr, "Decoding failed: %s\n", PB_GET_ERROR(&istream));
        return false;
    }

    for (size_t i = 0; i < decoded_list.len; i++)
    {
        if (!key_value_pair_equal(&encoded_pair[i], &decoded_pair[i]))
        {
            return false;
        }
    }

    if (display)
    {
        printf("Decoded Content:\n");
        for (size_t i = 0; i < decoded_list.len; i++)
        {
            print_key_value_pair(&decoded_list.pair[i]);
            printf("\n");
        }
    }

    return true;
}

void test_payload(bool display)
{
    printf("test_payload\n");
    print_test_result("case 1", case1(display));
    printf("\n");
    print_test_result("case 2", case2(display));
    printf("\n");
}
