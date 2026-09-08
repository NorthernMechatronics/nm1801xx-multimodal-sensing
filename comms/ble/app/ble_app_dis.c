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
#include <am_util.h>

#include <nm_app_version.h>
#include <nm_sdk_version.h>

#include "app_api.h"
#include "att_api.h"
#include "svc_dis.h"

#include "ble_app_api.h"
#include "ble_app_main.h"

/*************************************************************************************************/
/*!
 *  \brief  Discovery callback.
 *
 *  \param  connId    Connection identifier.
 *  \param  status    Service or configuration status.
 *
 *  \return None.
 */
/*************************************************************************************************/
static void ble_app_discovery_callback(dmConnId_t connId, uint8_t status)
{
    switch (status)
    {
    case APP_DISC_INIT:
        break;

    case APP_DISC_READ_DATABASE_HASH:
        /* Read peer's database hash */
        AppDiscReadDatabaseHash(connId);
        break;

    case APP_DISC_SEC_REQUIRED:
        /* request security */
        AppSlaveSecurityReq(connId);
        break;

    case APP_DISC_START:
        /* initialize discovery state */
        break;

    case APP_DISC_FAILED:
        /* Else falls through. */
    case APP_DISC_CMPL:
        /* next discovery state */
        break;

    case APP_DISC_CFG_START:
        /* start configuration */
        break;

    case APP_DISC_CFG_CMPL:
        AppDiscComplete(connId, APP_DISC_CFG_CMPL);
        break;

    case APP_DISC_CFG_CONN_START:
        /* no connection setup configuration for this application */
        break;

    default:
        break;
    }
}

void ble_app_dis_set_data(void)
{
    am_util_id_t device_id;
    am_util_id_device(&device_id);

    char buffer[24];
    uint32_t len;

    AttsSetAttr(DIS_MFR_HDL, 3, "NMI");
    AttsSetAttr(DIS_MN_HDL, 8, "NM1801xx");

    len = am_util_stdio_snprintf(buffer,
                                 24,
                                 "%02X %02X %02X %02X",
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32JedecCID >> 24),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32JedecCID >> 16),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32JedecCID >> 8),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32JedecCID));
    AttsSetAttr(DIS_SID_HDL, len, buffer);

    len = am_util_stdio_snprintf(buffer,
                                 24,
                                 "%02X %02X %02X %02X %02X %02X %02X %02X",
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID1 >> 24),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID1 >> 16),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID1 >> 8),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID1),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID0 >> 24),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID0 >> 16),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID0 >> 8),
                                 (uint8_t)(device_id.sMcuCtrlDevice.ui32ChipID0));
    AttsSetAttr(DIS_SN_HDL, len, buffer);

    len = am_util_stdio_snprintf(
        buffer, 16, "%u.%u", device_id.ui8ChipRevMaj, device_id.ui8ChipRevMin);
    AttsSetAttr(DIS_HWR_HDL, len, buffer);

    AttsSetAttr(DIS_FWR_HDL, 20, (uint8_t *)nm_sdk_version);
    AttsSetAttr(DIS_SWR_HDL, 20, (uint8_t *)nm_app_version);
}

/*************************************************************************************************/
/*!
 *  \fn     ble_app_dis_setup
 *
 *  \brief  Set up Discovery Information Service details
 *
 *  \return None.
 */
/*************************************************************************************************/
void ble_app_dis_setup(void)
{
    /* Register for app framework discovery callbacks */
    AppDiscRegister(ble_app_discovery_callback);
}

