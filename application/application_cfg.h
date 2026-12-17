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
#ifndef _APPLICATION_CFG_H_
#define _APPLICATION_CFG_H_

#include <stdint.h>
#include "lfs.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    APP_CFG_DEVICE_NAME_STR,
    APP_CFG_REPORTING_INTERVAL_MS,
    APP_CFG_ACOUSTIC_FRAME_ENERGY_THRESHOLD,
    APP_CFG_ACOUSTIC_INFERENCE_DETECTION_THRESHOLD,
    APP_CFG_ACOUSTIC_INFERENCE_HYSTERESIS_THRESHOLD,
    APP_CFG_ALERT_INTERVAL_MAX_MS,
    APP_CFG_ALERT_INTERVAL_INITIAL_MS,
    APP_CFG_ALERT_INTERVAL_BACKOFF_FACTOR_F,
    APP_CFG_ALERT_DURATION_MAX_MS,
    APP_CFG_VISUAL_INDICATION_DURATION_MS,
    APP_CFG_COMMS_TRANSMIT_JITTER_MAX_MS,
    APP_CFG_COMMS_PRINT_RADIO_MESSAGE,
    APP_CFG_COMMS_PRINT_PROTOBUF_DECODED_MESSAGE,
    APP_CFG_COMMS_PRINT_PROTOBUF_REENCODED_MESSAGE,
    APP_CFG_PARAM_MAX
} app_cfg_param_id_t;

typedef struct {
    app_cfg_param_id_t id;
    const char* name;
    size_t size;
    void *value;
    void *default_value;
} app_cfg_param_t;

extern app_cfg_param_t app_cfg_parameters[APP_CFG_PARAM_MAX];

typedef enum {
    APP_CFG_STATUS_SUCCESS,
    APP_CFG_STATUS_FAILED,
    APP_CFG_STATUS_READ_ONLY,
    APP_CFG_STATUS_REBOOT_REQUIRED,
} app_cfg_status_t;

extern void application_cfg_init(void);
extern void application_cfg_store_persist(const app_cfg_param_id_t id, const void* data);
extern void application_cfg_store_nonpersist(const app_cfg_param_id_t id, const void* data);
extern void application_cfg_load_persist(const app_cfg_param_id_t id, void* data);
extern void application_cfg_load_nonpersist(const app_cfg_param_id_t id, void* data);
extern void application_cfg_reset(void);

#ifdef __cplusplus
}
#endif

#endif
