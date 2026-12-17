/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2026, Northern Mechatronics, Inc.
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
#include "application_cfg.h"
#include <stdint.h>

// clang-format off

#define APP_CFG_DEVICE_NAME_STR_MAX_SIZE 11
static char app_cfg_device_name_str_value[APP_CFG_DEVICE_NAME_STR_MAX_SIZE] = "Multimodal";

app_cfg_param_t app_cfg_parameters[APP_CFG_PARAM_MAX] = {
    { APP_CFG_DEVICE_NAME_STR,                         "DEVICE_NAME_STR",                         APP_CFG_DEVICE_NAME_STR_MAX_SIZE,
        app_cfg_device_name_str_value, "Multimodal" },
    { APP_CFG_REPORTING_INTERVAL_MS,                   "REPORTING_INTERVAL_MS",                   sizeof(uint32_t), (void *)300000,     (void *)300000     },
    { APP_CFG_ACOUSTIC_FRAME_ENERGY_THRESHOLD,         "ACOUSTIC_FRAME_ENERGY_THRESHOLD",         sizeof(uint32_t), (void *)200000,     (void *)200000     },
    { APP_CFG_ACOUSTIC_INFERENCE_DETECTION_THRESHOLD,  "ACOUSTIC_INFERENCE_DETECTION_THRESHOLD",  sizeof(uint32_t), (void *)5,          (void *)5          },
    { APP_CFG_ACOUSTIC_INFERENCE_HYSTERESIS_THRESHOLD, "ACOUSTIC_INFERENCE_HYSTERESIS_THRESHOLD", sizeof(uint32_t), (void *)1,          (void *)1          },
    { APP_CFG_ALERT_INTERVAL_MAX_MS,                   "ALERT_INTERVAL_MAX_MS",                   sizeof(uint32_t), (void *)10000,      (void *)10000      },
    { APP_CFG_ALERT_INTERVAL_INITIAL_MS,               "ALERT_INTERVAL_INITIAL_MS",               sizeof(uint32_t), (void *)2000,       (void *)2000       },
    { APP_CFG_ALERT_INTERVAL_BACKOFF_FACTOR_F,         "ALERT_INTERVAL_BACKOFF_FACTOR_F",         sizeof(uint32_t), (void *)0x3FC00000, (void *)0x3FC00000 }, // 1.5f
    { APP_CFG_ALERT_DURATION_MAX_MS,                   "ALERT_DURATION_MAX_MS",                   sizeof(uint32_t), (void *)8000,       (void *)8000       },
    { APP_CFG_VISUAL_INDICATION_DURATION_MS,           "VISUAL_INDICATION_DURATION_MS",           sizeof(uint32_t), (void *)3000,       (void *)3000       },
    { APP_CFG_COMMS_TRANSMIT_JITTER_MAX_MS,            "COMMS_TRANSMIT_JITTER_MAX_MS",            sizeof(uint32_t), (void *)3000,       (void *)3000       },
    { APP_CFG_COMMS_PRINT_RADIO_MESSAGE,               "COMMS_PRINT_RADIO_MESSAGE",               sizeof(uint32_t), (void *)0,          (void *)0          },
    { APP_CFG_COMMS_PRINT_PROTOBUF_DECODED_MESSAGE,    "COMMS_PRINT_PROTOBUF_DECODED_MESSAGE",    sizeof(uint32_t), (void *)0,          (void *)0          },
    { APP_CFG_COMMS_PRINT_PROTOBUF_REENCODED_MESSAGE,  "COMMS_PRINT_PROTOBUF_REENCODED_MESSAGE",  sizeof(uint32_t), (void *)0,          (void *)0          }
};

// clang-format on
