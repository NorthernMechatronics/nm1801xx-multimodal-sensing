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

#include "att_api.h"
#include "svc_ch.h"
#include "svc_nm_dx.h"
#include "nm_dx_api.h"

static nm_dx_decoder_t nm_dx_decoder = NULL;

static dmConnId_t nm_dx_connection_id = DM_CONN_ID_NONE;
static uint8_t nm_dx_ccc_index;

#define NM_DX_ATTRIBUTE_SIZE    (NM_DX_CH_MAX_SIZE - ATT_VALUE_NTF_LEN)
static uint8_t nm_dx_tx_buffer[NM_DX_ATTRIBUTE_SIZE];
static uint8_t nm_dx_rx_buffer[NM_DX_ATTRIBUTE_SIZE];
static size_t nm_dx_tx_len;

static uint8_t nm_dx_callback_tx_read(
    dmConnId_t connection_id, uint16_t handle, uint8_t operation,
    uint16_t offset, attsAttr_t *pAttr)
{
    if (handle == NM_DX_TX_HDL)
    {
        size_t length = *pAttr->pLen;
        memcpy(&pAttr->pValue[0], nm_dx_tx_buffer, NM_DX_ATTRIBUTE_SIZE);
    }
    else
    {
        return ATT_ERR_NOT_SUP;
    }

    return ATT_SUCCESS;
}
static uint8_t nm_dx_callback_rx_write(
    dmConnId_t connection_id, uint16_t handle, uint8_t operation,
    uint16_t offset, uint16_t len, uint8_t *pValue,
    attsAttr_t *pAttr)
{
    if (handle == NM_DX_RX_HDL)
    {
        memcpy(nm_dx_rx_buffer, &pValue[offset], len);
        if (nm_dx_decoder)
        {
            nm_dx_decoder(nm_dx_rx_buffer, len);
        }
    }
    else
    {
        return ATT_ERR_NOT_SUP;
    }

    return ATT_SUCCESS;
}

void nm_dx_start(void)
{
    nm_dx_connection_id = DM_CONN_ID_NONE;
    nm_dx_ccc_index = 0;
    nm_dx_tx_len = 0;

    memset(nm_dx_tx_buffer, 0, NM_DX_ATTRIBUTE_SIZE);
    memset(nm_dx_rx_buffer, 0, NM_DX_ATTRIBUTE_SIZE);

    svc_nm_dx_register_callback(nm_dx_callback_tx_read, nm_dx_callback_rx_write);
    svc_nm_dx_add_group();
}

void nm_dx_conn_close(void)
{
    nm_dx_connection_id = DM_CONN_ID_NONE;
    nm_dx_ccc_index = 0;

    memset(nm_dx_tx_buffer, 0, NM_DX_ATTRIBUTE_SIZE);
    memset(nm_dx_rx_buffer, 0, NM_DX_ATTRIBUTE_SIZE);
}

bool_t nm_dx_notification_started(void)
{
    return nm_dx_connection_id != DM_CONN_ID_NONE;
}

void nm_dx_notification_enable(dmConnId_t connection_id, uint8_t ccc_index)
{
    nm_dx_connection_id = connection_id;
    nm_dx_ccc_index = ccc_index;
}

void nm_dx_notification_disable(void)
{
    nm_dx_connection_id = DM_CONN_ID_NONE;
    nm_dx_ccc_index = 0;
}

void nm_dx_attribute_set(const uint8_t *data, size_t len)
{
    nm_dx_tx_len = len;
    if (nm_dx_tx_len > NM_DX_ATTRIBUTE_SIZE)
    {
        nm_dx_tx_len = NM_DX_ATTRIBUTE_SIZE;
    }
    memcpy(nm_dx_tx_buffer, data, nm_dx_tx_len);
}

void nm_dx_attribute_notify(void)
{
    if (nm_dx_notification_started()
     || AttsCccEnabled(nm_dx_connection_id, nm_dx_ccc_index))
    {
        AttsHandleValueNtf(nm_dx_connection_id, NM_DX_TX_HDL, nm_dx_tx_len, nm_dx_tx_buffer);
    }

    nm_dx_tx_len = 0;
}

void nm_dx_register_decoder(nm_dx_decoder_t decoder)
{
    nm_dx_decoder = decoder;
}
