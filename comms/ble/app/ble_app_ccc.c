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

#include "app_db.h"
#include "att_api.h"
#include "gatt/gatt_api.h"
#include "svc_core.h"
#include "wsf_msg.h"

#include "nm_dx_api.h"
#include "svc_nm_dx.h"

#include "ble_app_api.h"
#include "ble_app_main.h"

typedef enum
{
    BLE_APP_CCC_GATT_SC_IDX = 0,
    BLE_APP_CCC_NM_DX_TX_IDX,
    BLE_APP_CCC_NM_DX_RX_IDX,
    BLE_APP_CCC_IDX_MAX
} ble_app_ccc_index;

static const attsCccSet_t ble_app_ccc_set[BLE_APP_CCC_IDX_MAX] = {
    {GATT_SC_CH_CCC_HDL, ATT_CLIENT_CFG_INDICATE, DM_SEC_LEVEL_NONE},
    {NM_DX_TX_CH_CCC_HDL, ATT_CLIENT_CFG_NOTIFY, DM_SEC_LEVEL_NONE},
    {NM_DX_RX_CH_CCC_HDL, ATT_CLIENT_CFG_NOTIFY, DM_SEC_LEVEL_NONE},
};

/*************************************************************************************************/
/*!
 *  \fn     ble_app_ccc_callback
 *
 *  \brief  Application ATTS client characteristic configuration callback.
 *
 *  \param  pDmEvt  DM callback event
 *
 *  \return None.
 */
/*************************************************************************************************/
static void ble_app_ccc_callback(attsCccEvt_t *pEvt)
{
    attsCccEvt_t *pMsg;
    appDbHdl_t dbHdl;

    /* if CCC not set from initialization and there's a device record */
    if ((pEvt->handle != ATT_HANDLE_NONE) &&
        ((dbHdl = AppDbGetHdl((dmConnId_t)pEvt->hdr.param)) != APP_DB_HDL_NONE))
    {
        /* store value in device database */
        AppDbSetCccTblValue(dbHdl, pEvt->idx, pEvt->value);
    }

    if ((pMsg = WsfMsgAlloc(sizeof(attsCccEvt_t))) != NULL)
    {
        memcpy(pMsg, pEvt, sizeof(attsCccEvt_t));
        WsfMsgSend(ble_app_handler_id, pMsg);
    }
}

/*************************************************************************************************/
/*!
 *  \fn     ble_app_process_ccc_state_change
 *
 *  \brief  Process CCC state change.
 *
 *  \param  pMsg    Pointer to message.
 *
 *  \return None.
 */
/*************************************************************************************************/
void ble_app_process_ccc_state_change(attsCccEvt_t *pMsg)
{
    if (pMsg->idx == BLE_APP_CCC_NM_DX_TX_IDX)
    {
        if (pMsg->value == ATT_CLIENT_CFG_NOTIFY)
        {
            nm_dx_notification_enable(
                (dmConnId_t)pMsg->hdr.param,
                BLE_APP_CCC_NM_DX_TX_IDX
            );
        }
        else
        {
            nm_dx_notification_disable();
        }
    }
}

void ble_app_ccc_setup(void)
{
    AttsCccRegister(BLE_APP_CCC_IDX_MAX, (attsCccSet_t *)ble_app_ccc_set, ble_app_ccc_callback);
    GattSetSvcChangedIdx(BLE_APP_CCC_GATT_SC_IDX);
}
