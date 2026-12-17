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

#include "nm_util.h"
#include <am_util.h>


#include "nm_codec.h"
#include "nm_pb.h"

#include "application_cfg.h"
#include "application_message.h"

static uint32_t print_protobuf_decoded_message = 0;

static void print_key(KeyValuePair *pair, size_t index)
{
    switch (pair->which_key)
    {
    case KeyValuePair_label_tag:
        am_util_stdio_printf("  Key Label [%2d]  : %s", index, (const char *)pair->key.label.arg);
        break;

    case KeyValuePair_id_tag:
        am_util_stdio_printf(
            "  Key ID    [%2d]  : %s", index, application_message_key(pair->key.id));
        break;

    default:
        am_util_stdio_printf("  Key       [%2d]  : UNKNOWN", index);
        break;
    }

    am_util_stdio_printf("\r\n");
}

static void print_value(KeyValuePair *pair, size_t index)
{
    am_util_stdio_printf("  Key Value [%2d]  : ", index);
    switch (pair->which_value)
    {
    case KeyValuePair_bool_value_tag:
        am_util_stdio_printf("%s", pair->value.bool_value ? "true" : "false");
        break;

    case KeyValuePair_sint32_value_tag:
        am_util_stdio_printf("%d", pair->value.sint32_value);
        break;

    case KeyValuePair_uint32_value_tag:
        am_util_stdio_printf("%d", pair->value.uint32_value);
        break;

    case KeyValuePair_sint64_value_tag:
        am_util_stdio_printf("%ll", pair->value.sint64_value);
        break;

    case KeyValuePair_uint64_value_tag:
        am_util_stdio_printf("%ll", pair->value.uint64_value);
        break;

    case KeyValuePair_float_value_tag:
        am_util_stdio_printf("%f", (double)pair->value.float_value);
        break;

    case KeyValuePair_double_value_tag:
        am_util_stdio_printf("%f", (double)pair->value.double_value);
        break;

    case KeyValuePair_str_value_tag:
        am_util_stdio_printf("%s", (const char *)pair->value.str_value.arg);
        break;

    case KeyValuePair_bytes_value_tag:
        ByteArray_t *byte_array;
        byte_array = (ByteArray_t *)pair->value.bytes_value.arg;
        am_util_stdio_printf("BYTE ARRAY\r\n");
        nm_util_print_byte_array(byte_array->array, byte_array->len, ' ', 16);
        break;

    default:
        am_util_stdio_printf("UNKNOWN");
        break;
    }

    am_util_stdio_printf("\r\n");
}

static void print_key_value_pair(KeyValuePair *kvp, size_t index)
{
    print_key(kvp, index);
    print_value(kvp, index);
}

void application_message_print(
    MessageType type, uint64_t timestamp, AccessTechnology at, KeyValuePair *kvp, size_t kvp_len)
{
    application_cfg_load_persist(APP_CFG_COMMS_PRINT_PROTOBUF_DECODED_MESSAGE,
                                 &print_protobuf_decoded_message);

    if (print_protobuf_decoded_message)
    {
        am_util_stdio_printf("\r\n");
        am_util_stdio_printf("DECODED MESSAGE :\r\n");
        am_util_stdio_printf("Message Type      : %s\r\n", MessageType_name(type));
        am_util_stdio_printf("Timestamp         : %llu\r\n", timestamp);
        am_util_stdio_printf("Access Technology : %s\r\n", AccessTechnology_name(at));
        am_util_stdio_printf("Key-Value Pair    : %u\r\n", kvp_len);
        if (kvp_len > 0)
        {
            for (size_t i = 0; i < kvp_len; i++)
            {
                print_key_value_pair(&kvp[i], i);
            }
        }
        am_util_stdio_printf("\r\n");
    }
}

// This function re-encodes a decoded KeyValuePair list for re-transmission over
// BLE.  During decoding, string or byte array are stored in a scratch buffer
// and the value is pointed to the scratch buffer with the arg field.  The
// output stream buffer cannot make use of the scratch buffer directly since
// they are two separate memory regions.  This function performs a re-encode
// that effectively copies the string or byte array into the output stream buffer.
void application_message_reencode(KeyValuePair *src_kvp,
                                  size_t src_kvp_size,
                                  KeyValuePair *dst_kvp,
                                  size_t *dst_kvp_size)
{
    size_t index = 0;

    for (size_t i = 0; i < src_kvp_size; i++)
    {
        if (src_kvp[i].which_value == KeyValuePair_str_value_tag)
        {
            const char *str = (const char *)src_kvp[i].value.str_value.arg;
            nm_pb_encode_key_value_pair_key_id(&dst_kvp[index], src_kvp[i].key.id);
            nm_pb_encode_key_value_pair_value_string(&dst_kvp[index], str);
            index++;
        }
        else if (src_kvp[i].which_value == KeyValuePair_bytes_value_tag)
        {
            ByteArray_t *byte_array = (ByteArray_t *)src_kvp[i].value.bytes_value.arg;
            nm_pb_encode_key_value_pair_key_id(&dst_kvp[index], src_kvp[i].key.id);
            nm_pb_encode_key_value_pair_value_bytes(&dst_kvp[index], byte_array);
            index++;
        }
        else if (src_kvp[i].which_value == KeyValuePair_uint32_value_tag)
        {
            nm_pb_encode_key_value_pair_key_id(&dst_kvp[index], src_kvp[i].key.id);
            nm_pb_encode_key_value_pair_value_uint32(&dst_kvp[index],
                                                     src_kvp[i].value.uint32_value);
            index++;
        }
        else if (src_kvp[i].which_value == KeyValuePair_sint32_value_tag)
        {
            nm_pb_encode_key_value_pair_key_id(&dst_kvp[index], src_kvp[i].key.id);
            nm_pb_encode_key_value_pair_value_sint32(&dst_kvp[index],
                                                     src_kvp[i].value.sint32_value);
            index++;
        }
        else if (src_kvp[i].which_value == KeyValuePair_float_value_tag)
        {
            nm_pb_encode_key_value_pair_key_id(&dst_kvp[index], src_kvp[i].key.id);
            nm_pb_encode_key_value_pair_value_float(&dst_kvp[index], src_kvp[i].value.float_value);
            index++;
        }
    }

    *dst_kvp_size = index;
}
