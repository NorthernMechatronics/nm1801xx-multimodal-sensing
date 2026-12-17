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

#include <am_util.h>

#include "wsf_types.h"

#include "app_api.h"
#include "app_main.h"
#include "app_ui.h"
#include "att_api.h"
#include "dm_api.h"
#include "gatt/gatt_api.h"
#include "hci_api.h"
#include "svc_ch.h"
#include "svc_core.h"
#include "svc_dis.h"
#include "wsf_msg.h"
#include "wsf_trace.h"

#include "nm_dx_api.h"
#include "svc_nm_dx.h"

#include "ble_app_api.h"
#include "ble_app_main.h"

// Application message type
typedef union
{
    wsfMsgHdr_t hdr;
    dmEvt_t dm;
    attsCccEvt_t ccc;
    attEvt_t att;
} ble_app_message_type_t;

// configurable parameters for advertising
static const appAdvCfg_t ble_app_adv_cfg = {
  {15000, 45000,     0},    // Advertising durations in ms
  {   56,   640,  1824}     // Advertising intervals in 0.625 ms units
};

// configurable parameters for slave
static const appSlaveCfg_t ble_app_slave_cfg = {
    BLE_APP_CONN_MAX, // Maximum connections
};

// configurable parameters for security
static const appSecCfg_t ble_app_sec_cfg = {
    DM_AUTH_BOND_FLAG, // Authentication and bonding flags
    0,                 // Initiator key distribution flags
    DM_KEY_DIST_LTK,   // Responder key distribution flags
    FALSE,             // TRUE if Out-of-band pairing data is present
    FALSE              // TRUE to initiate security upon connection
};

static const attCfg_t ble_app_att_cfg = {
    15,                    // ATT server service discovery connection idle timeout in seconds
    BLE_APP_DEFAULT_MTU,   // desired ATT MTU
    ATT_MAX_TRANS_TIMEOUT, // transcation timeout in seconds
    4                      // number of queued prepare writes supported by server
};

// configurable parameters for AMOTA connection parameter update
static appUpdateCfg_t ble_app_update_cfg = {
    6000, // Connection idle period in ms before attempting
          // connection parameter update; set to zero to disable
    640,  // 800ms. Minimum connection interval in 1.25ms units
    800,  // 1000ms. Minimum connection interval in 1.25ms units
    0,    // Connection latency
    900,  // 9000ms. Supervision timeout in 10ms units
    5     // Number of update attempts before giving up
};

// advertising data, discoverable mode
static uint8_t ble_app_adv_data_disc[] = {
    // flags
    2,                        // length
    DM_ADV_TYPE_FLAGS,        // AD type
    DM_FLAG_LE_GENERAL_DISC | // flags
    DM_FLAG_LE_BREDR_NOT_SUP,

    17,
    DM_ADV_TYPE_128_UUID,
    ATT_UUID_NM_DX_SERVICE,
};

// scan data, discoverable mode
#define SCAN_DATA_DEVICE_NAME_MAX (HCI_ADV_DATA_LEN - 1 - 17 - 2)
static uint8_t ble_app_scan_data_disc[HCI_ADV_DATA_LEN] = {
    17,
    DM_ADV_TYPE_128_UUID,
    ATT_UUID_NM_DX_SERVICE,

    // device name
    9,                      // length
    DM_ADV_TYPE_LOCAL_NAME, // AD type
    'M',
    'U',
    'L',
    'T',
    'I',
    'R',
    'A',
    'T',

    0,
    0,
    0,
};
static size_t ble_app_scan_data_disc_size = 28;

static uint32_t auto_advertisement = FALSE;

// WSF handler ID
wsfHandlerId_t ble_app_handler_id;

static void ble_app_conn_close_without_advertisement(dmEvt_t *pMsg, appConnCb_t *pCb)
{
    // update privacy mode for peer device
    AppUpdatePrivacyMode(pCb->dbHdl);

    // stop connection update timer
    if (pAppUpdateCfg->idlePeriod != 0)
    {
        WsfTimerStop(&pCb->updateTimer);
    }

    // clear connection ID
    pCb->connId = DM_CONN_ID_NONE;

    // clear update state
    pCb->updateState = 0;

    // cancel any address resolution in progress
    appSlaveCb.inProgress = FALSE;

    // if switching to connectable mode then set it up
    if (pCb->setConnectable)
    {
        pCb->setConnectable = FALSE;
        appSlaveCb.discMode = APP_MODE_CONNECTABLE;

        // for each advertising set
        for (size_t i = 0; i < DM_NUM_ADV_SETS; i++)
        {
            // force update of advertising data
            uint8_t advLoc;
            uint8_t scanLoc;

            // get advertising/scan data location based on mode
            advLoc = (APP_MODE_CONNECTABLE * 2) + DM_DATA_LOC_ADV;
            scanLoc = (APP_MODE_CONNECTABLE * 2) + DM_DATA_LOC_SCAN;

            // force update of advertising data
            appSlaveCb.advDataOffset[i][advLoc] = 0;
            appSlaveCb.advDataOffset[i][scanLoc] = 0;
            appSlaveCb.advDataSynced[i] = FALSE;
        }
    }
}

/**
 * \fn     ble_app_close
 *
 * \brief  Perform application layer actions on connection close.
 *
 * \param  pMsg    Pointer to message.
 *
 * \return None.
 */
static void ble_app_close(ble_app_message_type_t *pMsg)
{
    nm_dx_conn_close();
}

/**
 * \fn     ble_app_reset
 *
 * \brief  Set up advertising and other procedures that need to be performed after
 *           device reset.
 *
 * \param  pMsg    Pointer to message.
 *
 * \return None.
 */
static void ble_app_reset()
{
    AttsCalculateDbHash();
    DmSecGenerateEccKeyReq();

    ble_app_dis_set_data();

    // set advertising and scan response data for discoverable mode
    AppAdvSetData(
        APP_ADV_DATA_DISCOVERABLE, sizeof(ble_app_adv_data_disc), (uint8_t *)ble_app_adv_data_disc);
    AppAdvSetData(
        APP_SCAN_DATA_DISCOVERABLE, ble_app_scan_data_disc_size, (uint8_t *)ble_app_scan_data_disc);

    // set advertising and scan response data for connectable mode
    AppAdvSetData(APP_ADV_DATA_CONNECTABLE, 0, NULL);
    AppAdvSetData(APP_SCAN_DATA_CONNECTABLE, ble_app_scan_data_disc_size, (uint8_t *)ble_app_scan_data_disc);

    // start advertising; automatically set connectable/discoverable mode and bondable mode
    if (auto_advertisement == TRUE)
    {
        AppAdvStart(APP_MODE_AUTO_INIT);
    }
}

static void ble_app_process_message(ble_app_message_type_t *pMsg)
{
    uint8_t uiEvent = APP_UI_NONE;

    switch (pMsg->hdr.event)
    {
    case ATTS_HANDLE_VALUE_CNF:
        break;

    case ATTS_CCC_STATE_IND:
        ble_app_process_ccc_state_change(&(pMsg->ccc));
        break;

    case ATTS_DB_HASH_CALC_CMPL_IND:
        uiEvent = APP_UI_RESET_CMPL;
        break;

    case ATT_MTU_UPDATE_IND:
        am_util_stdio_printf("Negotiated MTU %d\n", ((attEvt_t *)pMsg)->mtu);
        break;

    case DM_CONN_DATA_LEN_CHANGE_IND:
        break;

    case DM_RESET_CMPL_IND:
        ble_app_reset();
        break;

    case DM_ADV_SET_START_IND:
        uiEvent = APP_UI_ADV_SET_START_IND;
        break;

    case DM_ADV_SET_STOP_IND:
        uiEvent = APP_UI_ADV_SET_STOP_IND;
        break;

    case DM_ADV_START_IND:
        uiEvent = APP_UI_ADV_START;
        break;

    case DM_ADV_STOP_IND:
        uiEvent = APP_UI_ADV_STOP;
        break;

    case DM_CONN_OPEN_IND:
        uiEvent = APP_UI_CONN_OPEN;
        break;

    case DM_CONN_CLOSE_IND:
    {
        hciDisconnectCmplEvt_t *evt = (hciDisconnectCmplEvt_t *)pMsg;
        uiEvent = APP_UI_CONN_CLOSE;
        APP_TRACE_INFO1(">>> Connection closed reason 0x%x <<<", evt->reason);
        ble_app_close(pMsg);
    }
    break;

    case DM_SEC_PAIR_CMPL_IND:
        DmSecGenerateEccKeyReq();
        uiEvent = APP_UI_SEC_PAIR_CMPL;
        break;

    case DM_SEC_PAIR_FAIL_IND:
        DmSecGenerateEccKeyReq();
        uiEvent = APP_UI_SEC_PAIR_FAIL;
        break;

    case DM_SEC_ENCRYPT_IND:
        uiEvent = APP_UI_SEC_ENCRYPT;
        break;

    case DM_SEC_ENCRYPT_FAIL_IND:
        uiEvent = APP_UI_SEC_ENCRYPT_FAIL;
        break;

    case DM_SEC_AUTH_REQ_IND:
        AppHandlePasskey(&pMsg->dm.authReq);
        break;

    case DM_SEC_ECC_KEY_IND:
        DmSecSetEccKey(&pMsg->dm.eccMsg.data.key);
        break;

    case DM_SEC_COMPARE_IND:
        AppHandleNumericComparison(&pMsg->dm.cnfInd);
        break;

    case DM_PRIV_CLEAR_RES_LIST_IND:
        APP_TRACE_INFO1("Clear resolving list status 0x%02x", pMsg->hdr.status);
        break;

    case DM_HW_ERROR_IND:
        uiEvent = APP_UI_HW_ERROR;
        break;

    default:
        break;
    }

    if (uiEvent != APP_UI_NONE)
    {
        AppUiAction(uiEvent);
    }
}

/**
 * \brief  WSF event handler for application.
 *
 * \param  event   WSF event mask.
 * \param  pMsg    WSF message.
 *
 * \return None.
 */
void ble_app_handler(wsfEventMask_t event, wsfMsgHdr_t *pMsg)
{
    if (pMsg != NULL)
    {
        // process ATT messages
        if (pMsg->event >= ATT_CBACK_START && pMsg->event <= ATT_CBACK_END)
        {
            AppDiscProcAttMsg((attEvt_t *)pMsg);
            AppServerProcAttMsg(pMsg);
        }
        // process DM messages
        else if (pMsg->event >= DM_CBACK_START && pMsg->event <= DM_CBACK_END)
        {
            // process advertising and connection-related messages
            // custom disconnect processing to surpress advertisement
            // after connection is closed
            if ((pMsg->event == DM_CONN_CLOSE_IND)
             && (auto_advertisement == FALSE))
            {
                appConnCb_t *pCb = NULL;
                pCb = &appConnCb[((dmEvt_t *)pMsg)->hdr.param - 1];
                ble_app_conn_close_without_advertisement((dmEvt_t *)pMsg, pCb);
            }
            else
            {
                AppSlaveProcDmMsg((dmEvt_t *)pMsg);
            }

            // process security-related messages
            AppSlaveSecProcDmMsg((dmEvt_t *)pMsg);

            // process discovery-related messages
            AppDiscProcDmMsg((dmEvt_t *)pMsg);
        }

        ble_app_process_message((ble_app_message_type_t *)pMsg);
    }
}

/**
 * \brief  Application handler init function called during system initialization.
 *
 * \param  handlerID  WSF handler ID.
 *
 * \return None.
 */
void ble_app_handler_init(wsfHandlerId_t handlerId)
{
    // store handler ID
    ble_app_handler_id = handlerId;

    // Set configuration pointers
    pAppAdvCfg = (appAdvCfg_t *)&ble_app_adv_cfg;
    pAppSlaveCfg = (appSlaveCfg_t *)&ble_app_slave_cfg;
    pAppSecCfg = (appSecCfg_t *)&ble_app_sec_cfg;
    pAppUpdateCfg = (appUpdateCfg_t *)&ble_app_update_cfg;
    pAttCfg = (attCfg_t *)&ble_app_att_cfg;

    // Initialize application framework
    AppSlaveInit();
    AppServerInit();
}

/**
 * \brief  Start BLE application layer.
 *
 * \return None.
 */
void ble_app_start(void)
{
    ble_app_dm_setup();
    ble_app_att_setup();
    ble_app_ccc_setup();
    ble_app_dis_setup();

    // Initialize attribute server database
    SvcCoreGattCbackRegister(GattReadCback, GattWriteCback);
    SvcCoreAddGroup();
    SvcDisAddGroup();

    nm_dx_start();

    DmDevReset();
}

void ble_app_auto_advertisement(uint32_t enabled)
{
    auto_advertisement = enabled;
}

void ble_app_set_device_name(const char *name, size_t len)
{
    if (len > SCAN_DATA_DEVICE_NAME_MAX)
    {
        len = SCAN_DATA_DEVICE_NAME_MAX;
    }

    ble_app_scan_data_disc[18] = len + 1;
    memcpy(&ble_app_scan_data_disc[20], name, len);
    ble_app_scan_data_disc_size = 20 + len;
}
