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

#include <pb_encode.h>
#include "nm_pb.h"

static bool encode_string(pb_ostream_t *stream, const pb_field_t *field, void *const *arg)
{
    const char *str = *(const char **)arg;

    pb_encode_tag_for_field(stream, field);
    pb_encode_string(stream, (const uint8_t *)str, strlen(str));

    return true;
}

static bool encode_bytes(pb_ostream_t *stream, const pb_field_t *field, void *const *arg)
{
    ByteArray_t *array = *(ByteArray_t **)arg;
    
    pb_encode_tag_for_field(stream, field);
    pb_encode_string(stream, (const uint8_t *)array->array, array->len);

    return true;
}

static bool encode_key_value_pair(pb_ostream_t *stream, const pb_field_t *field, void *const *arg)
{
    const KeyValuePairList_t *list = *(const KeyValuePairList_t **)arg;
    for (size_t i = 0; i < list->len; i++)
    {
        pb_encode_tag_for_field(stream, field);
        pb_encode_submessage(stream, field->submsg_desc, (const void *)(&list->pair[i]));
    }
    return true;
}

void nm_pb_encode_report(uint64_t timestamp, AccessTechnology at, Message *message)
{
    message->has_local_timestamp = true;
    message->local_timestamp = timestamp;
    message->has_access_technology = true;
    message->access_technology = at;
    message->has_message_type = true;
    message->message_type = MESSAGE_TYPE_REPORT;
}

void nm_pb_encode_request(uint64_t timestamp, AccessTechnology at, Message *message)
{
    message->has_local_timestamp = true;
    message->local_timestamp = timestamp;
    message->has_access_technology = true;
    message->access_technology = at;
    message->has_message_type = true;
    message->message_type = MESSAGE_TYPE_REQUEST;
}

void nm_pb_encode_response(uint64_t timestamp, AccessTechnology at, Message *message)
{
    message->has_local_timestamp = true;
    message->local_timestamp = timestamp;
    message->has_access_technology = true;
    message->access_technology = at;
    message->has_message_type = true;
    message->message_type = MESSAGE_TYPE_RESPONSE;
}

void nm_pb_encode_payload(Payload *payload, KeyValuePairList_t *list, KeyValuePair *pairs, size_t len)
{
    list->len = len;
    list->pair = pairs;

    payload->key_value_pairs.arg = list;
    payload->key_value_pairs.funcs.encode = encode_key_value_pair;
}

void nm_pb_encode_key_value_pair_key_id(KeyValuePair *pair, uint32_t id)
{
    pair->which_key = KeyValuePair_id_tag;
    pair->key.id = id;
}

void nm_pb_encode_key_value_pair_key_label(KeyValuePair *pair, const char *label)
{
    pair->which_key = KeyValuePair_label_tag;
    pair->key.label.arg = (void *)label;
    pair->key.label.funcs.encode = encode_string;
}

void nm_pb_encode_key_value_pair_value_bool(KeyValuePair *pair, const bool value)
{
    pair->which_value = KeyValuePair_bool_value_tag;
    pair->value.bool_value = value;
}

void nm_pb_encode_key_value_pair_value_sint32(KeyValuePair *pair, const int32_t value)
{
    pair->which_value = KeyValuePair_sint32_value_tag;
    pair->value.sint32_value = value;
}

void nm_pb_encode_key_value_pair_value_uint32(KeyValuePair *pair, const uint32_t value)
{
    pair->which_value = KeyValuePair_uint32_value_tag;
    pair->value.uint32_value = value;
}

void nm_pb_encode_key_value_pair_value_sint64(KeyValuePair *pair, const int64_t value)
{
    pair->which_value = KeyValuePair_sint64_value_tag;
    pair->value.sint64_value = value;
}

void nm_pb_encode_key_value_pair_value_uint64(KeyValuePair *pair, const uint64_t value)
{
    pair->which_value = KeyValuePair_uint64_value_tag;
    pair->value.uint64_value = value;
}

void nm_pb_encode_key_value_pair_value_float(KeyValuePair *pair, const float value)
{
    pair->which_value = KeyValuePair_float_value_tag;
    pair->value.float_value = value;
}

void nm_pb_encode_key_value_pair_value_double(KeyValuePair *pair, const double value)
{
    pair->which_value = KeyValuePair_double_value_tag;
    pair->value.double_value = value;
}

void nm_pb_encode_key_value_pair_value_string(KeyValuePair *pair, const char *value)
{
    pair->which_value = KeyValuePair_str_value_tag;
    pair->value.str_value.arg = (void *)value;
    pair->value.str_value.funcs.encode = encode_string;
}

void nm_pb_encode_key_value_pair_value_bytes(KeyValuePair *pair, ByteArray_t *value)
{
    pair->which_value = KeyValuePair_bytes_value_tag;
    pair->value.bytes_value.arg = (void *)value;
    pair->value.bytes_value.funcs.encode = encode_bytes;
}
