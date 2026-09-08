/*
 * BSD 3-Clause License
 *
 * Copyright (c) 2022, Northern Mechatronics, Inc.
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
#ifndef _BLE_H_
#define _BLE_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ble_event_callback_t)(uint8_t event, uint32_t param);

/**
 * @brief Start BLE advertisement.
 * 
 */
extern void ble_advertise_start(void);

/**
 * @brief Stop BLE advertisement.
 * 
 */
extern void ble_advertise_stop(void);

/**
 * @brief Auto start BLE advertisement on startup and disconnect.
 * 
 */
extern void ble_advertise_auto(uint32_t enabled);

/**
 * @brief Start BLE pairing.
 * 
 */
extern void ble_pairing_start(void);

/**
 * @brief Clear BLE pairing info.
 * 
 */
extern void ble_pairing_clear(void);

/**
 * @brief Close the BLE connection.
 * 
 */
extern void ble_connection_close(void);

/**
 * @brief Enable/disable debug messages printing.
 * 
 * @param ui32Enabled 
 */
extern void ble_tracing_set(uint32_t ui32Enabled);

extern void ble_register_event_callback(ble_event_callback_t callback);

#ifdef __cplusplus
}
#endif

#endif