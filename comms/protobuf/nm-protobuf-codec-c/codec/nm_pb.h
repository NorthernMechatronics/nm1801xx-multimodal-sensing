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
#ifndef _NM_PB_H_
#define _NM_PB_H_

#include "nm_nanopb.pb.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    KeyValuePair *pair;
    size_t len;
    uint8_t *buffer;
} KeyValuePairList_t;

typedef struct {
    size_t len;
    uint8_t *array;
} ByteArray_t;

extern void nm_pb_encode_report(uint64_t timestamp, AccessTechnology at, Message *message);
extern void nm_pb_encode_request(uint64_t timestamp, AccessTechnology at, Message *message);
extern void nm_pb_encode_response(uint64_t timestamp, AccessTechnology at, Message *message);

extern void nm_pb_encode_payload(Payload *payload, KeyValuePairList_t *list, KeyValuePair *pairs, size_t len);
extern void nm_pb_decode_payload(Payload *payload, KeyValuePairList_t *list, KeyValuePair *pairs, uint8_t *buffer);

extern void nm_pb_encode_key_value_pair_key_id(KeyValuePair *pair, uint32_t id);
extern void nm_pb_encode_key_value_pair_key_label(KeyValuePair *pair, const char *label);

extern void nm_pb_encode_key_value_pair_value_bool(KeyValuePair *pair, const bool value);
extern void nm_pb_encode_key_value_pair_value_sint32(KeyValuePair *pair, const int32_t value);
extern void nm_pb_encode_key_value_pair_value_uint32(KeyValuePair *pair, const uint32_t value);
extern void nm_pb_encode_key_value_pair_value_sint64(KeyValuePair *pair, const int64_t value);
extern void nm_pb_encode_key_value_pair_value_uint64(KeyValuePair *pair, const uint64_t value);
extern void nm_pb_encode_key_value_pair_value_float(KeyValuePair *pair, const float value);
extern void nm_pb_encode_key_value_pair_value_double(KeyValuePair *pair, const double value);
extern void nm_pb_encode_key_value_pair_value_string(KeyValuePair *pair, const char *value);
extern void nm_pb_encode_key_value_pair_value_bytes(KeyValuePair *pair, ByteArray_t *value);


#ifdef __cplusplus
}
#endif

#endif
