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
#include <stdio.h>
#include <pb_decode.h>
#include "nm_pb.h"

// we need a global variable to keep track of the memory location
// of the storage buffer during decode.
static uint8_t *buffer_ptr;

static bool decode_string(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    uint8_t *str = buffer_ptr;
    int len = stream->bytes_left;

    if (!pb_read(stream, str, len))
    {
        return false;
    }

    // null terminate the string
    str += len;
    *str = 0;
    str++;

    // advance pointer to the memory buffer for subsequent decode operations
    buffer_ptr = str;

    return true;
}

static bool decode_label(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    // We don't know that the key is a label (string) until this point.
    // The tag is therefore updated here instead of at decode_key_value_pair_list.
    // We don't need to do anything if the key is an ID (integer) as it
    // will be handled by nanopb.
    KeyValuePair *pair = (KeyValuePair *)field->message;
    pair->which_key = KeyValuePair_label_tag;
    pair->key.label.arg = (void *)buffer_ptr;

    return decode_string(stream, field, arg);
}

static bool decode_string_value(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    // We don't know that the value is a string until this point.
    // The tag is therefore updated here instead of at decode_key_value_pair_list.
    // We don't need to do anything if the value is a native type as it
    // will be handled by nanopb.
    KeyValuePair *pair = (KeyValuePair *)field->message;
    pair->which_value = KeyValuePair_str_value_tag;
    pair->value.str_value.arg = (void *)buffer_ptr;

    return decode_string(stream, field, arg);
}

static bool decode_bytes_value(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    // We don't know that the value is a byte array until this point.
    // The tag is therefore updated here instead of at decode_key_value_pair_list.
    // We don't need to do anything if the value is a native type as it
    // will be handled by nanopb.
    KeyValuePair *pair = (KeyValuePair *)field->message;
    pair->which_value = KeyValuePair_bytes_value_tag;
    pair->value.bytes_value.arg = (void *)buffer_ptr;

    // Get the starting memory location of the buffer.
    uint8_t *ptr = buffer_ptr;

    // Determine the number of elements in the byte array.
    size_t len = stream->bytes_left;

    // Store the array size first in the buffer.  This
    // allows us to typecast the buffer into a pointer of
    // ByteArray_t later using offset in decode_key_value_pair_list.
    // Recall,
    //
    // typedef struct {
    //     size_t len;
    //     uint8_t *array;
    // } ByteArray_t;
    //
    memcpy(ptr, &len, sizeof(size_t));    
    // the array pointer is stored later but we need to advance
    // forward by the entire struct size.
    ptr += sizeof(ByteArray_t);

    uint64_t value;
    for (size_t i = 0; i < len; i++)
    {
        if (!pb_decode_varint(stream, &value))
        {
            return false;
        }
        *ptr = (uint8_t)(value & 0xFF);
        ptr++;
    }

    // advance pointer to the end of the memory buffer for subsequent
    // decode operations
    buffer_ptr = ptr;
       
    // allow application layer to typecast arg into a pointer of ByteArray_t.
    ByteArray_t *byte_array = (ByteArray_t *)pair->value.bytes_value.arg;
    byte_array->array = (uint8_t *)pair->value.bytes_value.arg + sizeof(ByteArray_t);

    return true;
}

static bool decode_callback(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    switch(field->tag)
    {
    case KeyValuePair_str_value_tag:
        return decode_string_value(stream, field, arg);

    case KeyValuePair_bytes_value_tag:
        return decode_bytes_value(stream, field, arg);
    }

    return false;
}

static bool decode_key_value_pair_list(pb_istream_t *stream, const pb_field_t *field, void **arg)
{
    KeyValuePairList_t *list = *(KeyValuePairList_t **)arg;
    size_t index = list->len;

    // cache the starting address of the buffer
    buffer_ptr = list->buffer;

    // Key Parsing
    // At this point, we don't know whether the key is a
    // label (string) or an ID (integer).  We populate the
    // data structure to enable the decoder to parse a
    // string label.

    // We use an intermediate callback decode_label instead of
    // directly decoding a string with decode_string since we
    // need to update the tag which we don't know until we
    // have actually parsed the data structure.
    list->pair[index].key.label.funcs.decode = decode_label;

    // The application layer data storage location for message
    // specific context.  Subsequent decoding will update the 
    // pointer to the next empty index.
    list->pair[index].key.label.arg = (void *)list->buffer;

    // Value Parsing
    // Similar to key parsing, we don't know whether the current tag
    // will be a key or a value and we also don't know the nature
    // of the value if it is one of the value tags.
    list->pair[index].value.str_value.funcs.decode = decode_callback;
    list->pair[index].value.str_value.arg = (void *)list->buffer;

    // The following two lines are commented out because value is a union.
    // Hence, the assignment from the above two lines applies to both
    // str_value and bytes_value.  This is also the reason why we
    // use decode_callback first as we don't know what the tag is
    // until later.
    // list->pair[index].value.bytes_value.funcs.decode = decode_callback;
    // list->pair[index].value.bytes_value.arg = (void *)list->buffer;

    if (!pb_decode(stream, KeyValuePair_fields, &(list->pair[index])))
    {
        return false;
    }

    list->buffer = buffer_ptr;
    list->len++;

    return true;
}

void nm_pb_decode_payload(Payload *payload, KeyValuePairList_t *list, KeyValuePair *pairs, uint8_t *buffer)
{
    if ((payload == NULL)
     || (list == NULL)
     || (pairs == NULL))
    {
        return;
    }

    list->len = 0;
    list->pair = pairs;
    list->buffer = buffer;
    payload->key_value_pairs.arg = list;
    payload->key_value_pairs.funcs.decode = decode_key_value_pair_list;
}
