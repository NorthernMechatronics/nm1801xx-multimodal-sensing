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
#include <string.h>

#include <pb_encode.h>
#include <pb_decode.h>
#include "nm_pb.h"
#include "nm_codec.h"

size_t nm_codec_encode_report(uint64_t timestamp, AccessTechnology at, KeyValuePair *kvp, size_t len, uint8_t *buffer, size_t size)
{
    Message codec_encoded_message;
    KeyValuePairList_t codec_encoded_list;

    pb_ostream_t ostream;

    if ((buffer == NULL) || (size == 0))
    {
        return 0;
    }

    if (kvp && (len > 0))
    {
        codec_encoded_message.has_payload = true;
        nm_pb_encode_payload(&codec_encoded_message.payload, &codec_encoded_list, kvp, len);
    }
    else
    {
        codec_encoded_message.has_payload = false;
    }
    nm_pb_encode_report(timestamp, at, &codec_encoded_message);

    ostream = pb_ostream_from_buffer(buffer, size);

    if (pb_encode(&ostream, Message_fields, &codec_encoded_message) != true)
    {
        return 0;
    }

    return ostream.bytes_written;
}

size_t nm_codec_encode_request(uint64_t timestamp, AccessTechnology at, KeyValuePair *kvp, size_t len, uint8_t *buffer, size_t size)
{
    Message codec_encoded_message;
    KeyValuePairList_t codec_encoded_list;

    pb_ostream_t ostream;

    if ((buffer == NULL) || (size == 0))
    {
        return 0;
    }

    if (kvp && (len > 0))
    {
        codec_encoded_message.has_payload = true;
        nm_pb_encode_payload(&codec_encoded_message.payload, &codec_encoded_list, kvp, len);
    }
    else
    {
        codec_encoded_message.has_payload = false;
    }
    nm_pb_encode_request(timestamp, at, &codec_encoded_message);

    ostream = pb_ostream_from_buffer(buffer, size);

    if (pb_encode(&ostream, Message_fields, &codec_encoded_message) != true)
    {
        return 0;
    }

    return ostream.bytes_written;
}

size_t nm_codec_encode_response(uint64_t timestamp, AccessTechnology at, KeyValuePair *kvp, size_t len, uint8_t *buffer, size_t size)
{
    Message codec_encoded_message;
    KeyValuePairList_t codec_encoded_list;

    pb_ostream_t ostream;

    if ((buffer == NULL) || (size == 0))
    {
        return 0;
    }

    if (kvp && (len > 0))
    {
        codec_encoded_message.has_payload = true;
        nm_pb_encode_payload(&codec_encoded_message.payload, &codec_encoded_list, kvp, len);
    }
    else
    {
        codec_encoded_message.has_payload = false;
    }
    nm_pb_encode_response(timestamp, at, &codec_encoded_message);

    ostream = pb_ostream_from_buffer(buffer, size);

    if (pb_encode(&ostream, Message_fields, &codec_encoded_message) != true)
    {
        return 0;
    }

    return ostream.bytes_written;
}

bool nm_codec_decode(const uint8_t *stream_buffer, size_t stream_size, uint64_t *timestamp, AccessTechnology *at, MessageType *type, KeyValuePair *kvp, size_t *len, uint8_t *decode_buffer)
{
    Message codec_decoded_message;
    KeyValuePairList_t codec_decoded_list;

    pb_istream_t istream;

    if ((stream_buffer == NULL)
     || (timestamp == NULL)
     || (at == NULL)
     || (type == NULL)
     || (kvp == NULL)
     || (len == NULL)
     || (decode_buffer == NULL))
    {
        return false;
    }

    memset(&codec_decoded_message, 0, sizeof(codec_decoded_message));
    memset(&codec_decoded_list, 0, sizeof(codec_decoded_list));
    nm_pb_decode_payload(&codec_decoded_message.payload, &codec_decoded_list, kvp, decode_buffer);

    istream = pb_istream_from_buffer(stream_buffer, stream_size);

    if (pb_decode(&istream, Message_fields, &codec_decoded_message) != true)
    {
        *type = MESSAGE_TYPE_UNKNOWN;
        return false;
    }

    if (codec_decoded_message.has_local_timestamp)
    {
        *timestamp = codec_decoded_message.local_timestamp;
    }
    else
    {
        *timestamp = 0;
    }

    if (codec_decoded_message.has_access_technology)
    {
        *at = codec_decoded_message.access_technology;
    }
    else
    {
        *at = ACCESS_TECHNOLOGY_UNDEFINED;
    }

    if (codec_decoded_message.has_message_type)
    {
        *type = codec_decoded_message.message_type;
    }
    else
    {
        *type = MESSAGE_TYPE_UNKNOWN;
    }

    if (codec_decoded_message.has_payload)
    {
        *len = codec_decoded_list.len;
    }
    else
    {
        *len = 0;
    }

    return true;
}