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

#include "att_api.h"
#include "util/bstream.h"
#include "svc_cfg.h"
#include "svc_nm_dx.h"

/*! Characteristic read permissions */
#ifndef NM_DX_SEC_PERMIT_READ
#define NM_DX_SEC_PERMIT_READ SVC_SEC_PERMIT_READ
#endif

/*! Characteristic write permissions */
#ifndef NM_DX_SEC_PERMIT_WRITE
#define NM_DX_SEC_PERMIT_WRITE SVC_SEC_PERMIT_WRITE
#endif

// Service declaration
static const uint8_t nm_dx_svc_val[] = { ATT_UUID_NM_DX_SERVICE };
static const uint16_t nm_dx_svc_val_len = sizeof(nm_dx_svc_val);

// Characteristic declaration
static const uint8_t ch_uuid_tx[] = { ATT_UUID_NM_DX_TX_CHAR };

// Characteristic value data
static uint8_t ch_val_data_tx[NM_DX_CH_MAX_SIZE] = { 0 };
static const uint16_t ch_val_data_len_tx = sizeof(ch_val_data_tx);

// Characteristic value declaration
static const uint8_t ch_val_tx[] = { ATT_PROP_READ | ATT_PROP_NOTIFY, UINT16_TO_BYTES(NM_DX_TX_HDL), ATT_UUID_NM_DX_TX_CHAR };
static const uint16_t ch_val_len_tx = sizeof(ch_val_tx);

// Client charateristic configuration
static uint8_t ch_ccc_tx[] = { 0x00, 0x00 };
static const uint16_t ch_ccc_len_tx = sizeof(ch_ccc_tx);


static const uint8_t ch_uuid_rx[] = { ATT_UUID_NM_DX_RX_CHAR };

static uint8_t ch_val_data_rx[NM_DX_CH_MAX_SIZE] = { 0 };
static const uint16_t ch_val_data_len_rx = sizeof(ch_val_data_rx);

static const uint8_t ch_val_rx[] = { ATT_PROP_WRITE_NO_RSP, UINT16_TO_BYTES(NM_DX_RX_HDL), ATT_UUID_NM_DX_RX_CHAR };
static const uint16_t ch_val_len_rx = sizeof(ch_val_rx);

static uint8_t ch_ccc_rx[] = { 0x00, 0x00 };
static const uint16_t ch_ccc_len_rx = sizeof(ch_ccc_rx);


static const attsAttr_t nm_dx_svc_list[] =
{
    {
        attPrimSvcUuid,
        (uint8_t *)nm_dx_svc_val,
        (uint16_t *)&nm_dx_svc_val_len,
        sizeof(nm_dx_svc_val),
        0,
        ATTS_PERMIT_READ
    },

    {
        attChUuid,
        (uint8_t *)ch_val_tx,
        (uint16_t *)&ch_val_len_tx,
        sizeof(ch_val_tx),
        0,
        ATTS_PERMIT_READ
    },
    {
        ch_uuid_tx,
        (uint8_t *)ch_val_data_tx,
        (uint16_t *)&ch_val_data_len_tx,
        ATT_VALUE_MAX_LEN,
        ATTS_SET_UUID_128 | ATTS_SET_READ_CBACK | ATTS_SET_VARIABLE_LEN,
        NM_DX_SEC_PERMIT_READ
    },
    {
        attCliChCfgUuid,
        (uint8_t *)ch_ccc_tx,
        (uint16_t *)&ch_ccc_len_tx,
        sizeof(ch_ccc_tx),
        ATTS_SET_CCC,
        (NM_DX_SEC_PERMIT_READ | NM_DX_SEC_PERMIT_WRITE)
    },

    {
        attChUuid,
        (uint8_t *)ch_val_rx,
        (uint16_t *)&ch_val_len_rx,
        sizeof(ch_val_rx),
        0,
        ATTS_PERMIT_READ
    },
    {
        ch_uuid_rx,
        (uint8_t *)ch_val_data_rx,
        (uint16_t *)&ch_val_data_len_rx,
        ATT_VALUE_MAX_LEN,
        ATTS_SET_UUID_128 | ATTS_SET_WRITE_CBACK | ATTS_SET_VARIABLE_LEN,
        NM_DX_SEC_PERMIT_WRITE
    },
    {
        attCliChCfgUuid,
        (uint8_t *)ch_ccc_rx,
        (uint16_t *)&ch_ccc_len_rx,
        sizeof(ch_ccc_rx),
        ATTS_SET_CCC,
        (NM_DX_SEC_PERMIT_READ | NM_DX_SEC_PERMIT_WRITE)
    },

};

static attsGroup_t svc_nm_dx_group =
{
    NULL,
    (attsAttr_t *)nm_dx_svc_list,
    NULL,
    NULL,
    NM_DX_START_HDL,
    NM_DX_END_HDL
};

void svc_nm_dx_add_group(void)
{
    AttsAddGroup(&svc_nm_dx_group);
}

void svc_nm_dx_remove_group(void)
{
    AttsRemoveGroup(NM_DX_START_HDL);
}

void svc_nm_dx_register_callback(attsReadCback_t readCback, attsWriteCback_t writeCback)
{
    svc_nm_dx_group.readCback = readCback;
    svc_nm_dx_group.writeCback = writeCback;
}
