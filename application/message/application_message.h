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
#ifndef _APPLICATION_MESSAGE_H_
#define _APPLICATION_MESSAGE_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "nm_nanopb.pb.h"

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        APP_COMMS_MSG_KEY_TEMPERATURE = 0,
        APP_COMMS_MSG_KEY_RELATIVE_HUMIDITY,
        APP_COMMS_MSG_KEY_BAROMETRIC_PRESSURE,
        APP_COMMS_MSG_KEY_AIR_QUALITY_INDEX,
        APP_COMMS_MSG_KEY_HEADING,
        APP_COMMS_MSG_KEY_POSITION_ALTITUDE,
        APP_COMMS_MSG_KEY_POSITION_LATITUDE,
        APP_COMMS_MSG_KEY_POSITION_LONGITUDE,
        APP_COMMS_MSG_KEY_SIGNAL_DETECTED,
        APP_COMMS_MSG_KEY_IP6_ADDRESS,
        APP_COMMS_MSG_KEY_PORT,
        APP_COMMS_MSG_KEY_RSSI,
        APP_COMMS_MSG_KEY_USER,
        APP_COMMS_MSG_KEY_TEXT,
        APP_COMMS_MSG_KEY_SHIPMODE_SET,
        APP_COMMS_MSG_KEY_SHIPMODE_GET,
        APP_COMMS_MSG_KEY_DEVEUI_GET,
    } message_key_t;

    typedef void (*application_message_service_callback_t)(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size);

    extern void application_message_setup(void);
    extern const char *application_message_key(message_key_t key);

    extern void application_message_send_report_detection(uint64_t timestamp_utc0,
                                                          const char *sender,
                                                          const char *address,
                                                          int32_t detection_level);
    extern void application_message_send_report_telemetry(uint64_t timestamp_utc0,
                                                          const char *sender,
                                                          const char *address,
                                                          float temperature,
                                                          float humidity,
                                                          float pressure);
    extern void application_message_send_report_text(uint64_t timestamp_utc0,
                                                     const char *sender,
                                                     const char *address,
                                                     const char *content);

    extern void application_message_send_response_shipmode(uint64_t timestamp_utc0, bool shipmode);

    extern void application_message_service_report_register(application_message_service_callback_t callback);
    extern void application_message_service_report(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size);

    extern void application_message_service_request_register(application_message_service_callback_t callback);
    extern void application_message_service_request(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size);

    extern void application_message_service_response_register(application_message_service_callback_t callback);
    extern void application_message_service_response(AccessTechnology at, KeyValuePair *kvp, size_t kvp_size);

#ifdef __cplusplus
}
#endif

#endif
