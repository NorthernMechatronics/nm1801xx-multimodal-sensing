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
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <am_util.h>

#include "nm_util.h"

void nm_util_device_id(uint8_t *device_identifier)
{
    am_util_id_t id;
    am_util_id_device(&id);

    am_util_stdio_sprintf(device_identifier,
                          "%02x:%02x:%02x:%02x:%02x:%02x:%02x:%02x",
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID0),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID0 >> 8),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID0 >> 16),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID0 >> 24),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID1),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID1 >> 8),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID1 >> 16),
                          (uint8_t)(id.sMcuCtrlDevice.ui32ChipID1 >> 24));
}

void nm_util_print_byte_array(const uint8_t *data, size_t len, char delimit, size_t linewidth)
{
    am_util_stdio_printf("%02x", data[0]);
    if (delimit)
    {
        am_util_stdio_printf("%c", delimit);
    }

    for (size_t i = 1; i < len; i++)
    {
        if ((i % linewidth) == 0)
        {
            am_util_stdio_printf("\r\n");
        }

        am_util_stdio_printf("%02x", data[i]);
        if (delimit)
        {
            am_util_stdio_printf("%c", delimit);
        }
    }
}

void nm_util_hexstr_to_bin(const char *hexstr, uint8_t *data, size_t *len)
{
    size_t index = 0;
    size_t hexstr_len;
    char num_str[3];

    *len = 0;
    hexstr_len = strlen(hexstr);
    while (index < hexstr_len)
    {
        switch (hexstr[index])
        {
        case '\\':
            index++;
            switch (hexstr[index])
            {
            case 'x':
                index++;
                memset(num_str, 0, 3);
                memcpy(num_str, &hexstr[index], 2);
                index++;
                data[*len] = strtol(num_str, NULL, 16);
                break;
            }
            break;
        default:
            data[*len] = hexstr[index];
            break;
        }
        *len = *len + 1;
        index++;
    }
}

int32_t nm_util_rand(int32_t min, int32_t max)
{
    return min + rand() % (max - min + 1);
}