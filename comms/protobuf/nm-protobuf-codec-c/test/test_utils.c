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
#include <float.h>
#include <math.h>

#include <pb_encode.h>
#include <pb_decode.h>
#include "nm_pb.h"

#include "test_utils.h"

#define RESET "\033[0m"
#define PASS  "\033[32m"
#define FAIL  "\033[31m"

bool float_equal(double a, double b, double epsilon)
{
    if (fabs(a - b) < epsilon)
    {
        return true;
    }

    return false;
}

bool key_value_pair_equal(KeyValuePair *pair1, KeyValuePair *pair2)
{
    bool status = false;
    if (pair1->which_key != pair2->which_key)
    {
        return false;
    }

    switch(pair1->which_key)
    {
    case KeyValuePair_label_tag:
        status = (strcmp(pair1->key.label.arg, pair2->key.label.arg) == 0);
        break;

    case KeyValuePair_id_tag:
        status = (pair1->key.id == pair2->key.id);
        break;
    }

    if (status == false)
    {
        return false;
    }

    if (pair1->which_value != pair2->which_value)
    {
        return false;
    }

    switch(pair1->which_value)
    {
    case KeyValuePair_bool_value_tag:
        status = (pair1->value.bool_value == pair2->value.bool_value);
        break;

    case KeyValuePair_sint32_value_tag:
        status = (pair1->value.sint32_value == pair2->value.sint32_value);
        break;

    case KeyValuePair_uint32_value_tag:
        status = (pair1->value.uint32_value == pair2->value.uint32_value);
        break;

    case KeyValuePair_sint64_value_tag:
        status = (pair1->value.sint64_value == pair2->value.sint64_value);
        break;

    case KeyValuePair_uint64_value_tag:
        status = (pair1->value.uint64_value == pair2->value.uint64_value);
        break;

    case KeyValuePair_float_value_tag:
        status = float_equal(pair1->value.float_value, pair2->value.float_value, FLT_EPSILON);
        break;

    case KeyValuePair_double_value_tag:
        status = float_equal(pair1->value.double_value, pair2->value.double_value, DBL_EPSILON);
        break;

    case KeyValuePair_str_value_tag:
        status = (strcmp(pair1->value.str_value.arg, pair2->value.str_value.arg) == 0);
        break;

    case KeyValuePair_bytes_value_tag:
        ByteArray_t *byte_array1, *byte_array2;
        byte_array1 = (ByteArray_t *)pair1->value.bytes_value.arg;
        byte_array2 = (ByteArray_t *)pair2->value.bytes_value.arg;
        if (byte_array1->len != byte_array2->len)
        {
            return false;
        }
        for (size_t i = 0; i < byte_array1->len; i++)
        {
            if (byte_array1->array[i] != byte_array2->array[i])
            {
                return false;
            }
        }
        status = true;
        break;

    default:
        return false;
    }


    return status;
}

void print_test_result(const char *test_case, bool status)
{
    printf("%s : %s\n", test_case, status ? PASS "pass" RESET : FAIL "fail" RESET);
}

void print_byte_array(uint8_t *data, size_t len)
{
    printf("  ");
    for (size_t i = 0; i < len; i++)
    {
        if ((i % 16 == 0) && (i != 0))
        {
            printf("\n  ");
        }
        printf("%02x ", data[i]);
    }
}

void print_key_value_pair_key(KeyValuePair *pair)
{
    switch(pair->which_key)
    {
    case KeyValuePair_label_tag:
        printf("Key Label : %s", (const char *)pair->key.label.arg);
        break;

    case KeyValuePair_id_tag:
        printf("Key ID    : %d", pair->key.id);
        break;

    default:
        printf("Key       : Unknown key type");
        break;
    }

    printf("\n");
}

void print_key_value_pair_value(KeyValuePair *pair)
{
    switch(pair->which_value)
    {
    case KeyValuePair_bool_value_tag:
        printf("Key Value : %s", pair->value.bool_value ? "true" : "false");
        break;

    case KeyValuePair_sint32_value_tag:
        printf("Key Value : %d", pair->value.sint32_value);
        break;

    case KeyValuePair_uint32_value_tag:
        printf("Key Value : %d", pair->value.uint32_value);
        break;

    case KeyValuePair_sint64_value_tag:
        printf("Key Value : %lld", pair->value.sint64_value);
        break;

    case KeyValuePair_uint64_value_tag:
        printf("Key Value : %lld", pair->value.uint64_value);
        break;

    case KeyValuePair_float_value_tag:
        printf("Key Value : %f", pair->value.float_value);
        break;

    case KeyValuePair_double_value_tag:
        printf("Key Value : %f", pair->value.double_value);
        break;

    case KeyValuePair_str_value_tag:
        printf("Key Value : %s", (const char *)pair->value.str_value.arg);
        break;

    case KeyValuePair_bytes_value_tag:
        ByteArray_t *byte_array;
        byte_array = (ByteArray_t *)pair->value.bytes_value.arg;
        printf("Key Value : array\n");
        print_byte_array(byte_array->array, byte_array->len);
        break;

    default:
        printf("Key Value : unknown");
        break;
    }

    printf("\n");
}

void print_key_value_pair(KeyValuePair *pair)
{
    print_key_value_pair_key(pair);
    print_key_value_pair_value(pair);
}
