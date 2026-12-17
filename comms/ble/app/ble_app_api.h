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
#ifndef BLE_APP_API_H
#define BLE_APP_API_H

#include "wsf_types.h"
#include "wsf_os.h"

#include "att_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef BLE_APP_CONN_MAX
#define BLE_APP_CONN_MAX 1
#endif

#define BLE_APP_DEFAULT_MTU (ATT_MAX_MTU)
#define BLE_APP_MSG_START   0xA0

typedef enum
{
    AMOTA_RESET_TIMER_IND = BLE_APP_MSG_START,
    AMOTA_DISCONNECT_TIMER_IND,
} ble_app_message_t;

extern wsfHandlerId_t ble_app_handler_id;

/**
 *  \brief  WSF event handler for application.
 *
 *  \param  event   WSF event mask.
 *  \param  pMsg    WSF message.
 *
 *  \return None.
 */
extern void ble_app_handler(wsfEventMask_t event, wsfMsgHdr_t *pMsg);

/**
 *  \brief  Application handler init function called during system initialization.
 *
 *  \param  handlerID  WSF handler ID.
 *
 *  \return None.
 */
extern void ble_app_handler_init(wsfHandlerId_t handlerId);

/**
 *  \brief  Auto start advertisement after reset and disconnect.
 *
 *  \param  enabled
 *
 *  \return None.
 */
extern void ble_app_auto_advertisement(uint32_t enabled);

/**
 *  \brief  Start sensor application.
 *
 *  \return None.
 */
extern void ble_app_start(void);

extern void ble_app_set_device_name(const char *name, size_t len);

#ifdef __cplusplus
}
#endif

#endif
