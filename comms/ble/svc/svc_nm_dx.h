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
#ifndef _SVC_NM_DX_H_
#define _SVC_NM_DX_H_

#include "att_api.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NM_DX_CH_MAX_SIZE   (ATT_VALUE_MAX_LEN)

// NMI Data Exchange Service UUID: 5651aa1d-b86b-4183-b55e-87bb7cfc4c0d
#define ATT_UUID_NM_DX_SERVICE 0x0d, 0x4c, 0xfc, 0x7c, 0xbb, 0x87, \
                                0x5e, 0xb5, \
                                0x83, 0x41, \
                                0x6b, 0xb8, \
                                0x1d, 0xaa, 0x51, 0x56

// NMI Data Exchange Service Tx Characteristic: 5651aa1d-b86b-4183-b55e-87bb7cfc4c1d
#define ATT_UUID_NM_DX_TX_CHAR 0x1d, 0x4c, 0xfc, 0x7c, 0xbb, 0x87, \
                                0x5e, 0xb5, \
                                0x83, 0x41, \
                                0x6b, 0xb8, \
                                0x1d, 0xaa, 0x51, 0x56

// NMI Data Exchange Service Rx Characteristic: 5651aa1d-b86b-4183-b55e-87bb7cfc4c2d
#define ATT_UUID_NM_DX_RX_CHAR 0x2d, 0x4c, 0xfc, 0x7c, 0xbb, 0x87, \
                                0x5e, 0xb5, \
                                0x83, 0x41, \
                                0x6b, 0xb8, \
                                0x1d, 0xaa, 0x51, 0x56

#define NM_DX_START_HDL       0x1000
#define NM_DX_END_HDL         (NM_DX_MAX_HDL - 1)

enum
{
    NM_DX_SVC_HDL = NM_DX_START_HDL,

    NM_DX_TX_CH_HDL,
    NM_DX_TX_HDL,
    NM_DX_TX_CH_CCC_HDL,

    NM_DX_RX_CH_HDL,
    NM_DX_RX_HDL,
    NM_DX_RX_CH_CCC_HDL,

    NM_DX_MAX_HDL
};

extern void svc_nm_dx_add_group(void);
extern void svc_nm_dx_remove_group(void);
extern void svc_nm_dx_register_callback(attsReadCback_t read_callback, attsWriteCback_t write_callback);

#ifdef __cplusplus
};
#endif

#endif
