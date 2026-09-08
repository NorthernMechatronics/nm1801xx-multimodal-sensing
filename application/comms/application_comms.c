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
#include <stddef.h>
#include <stdint.h>

#include "application_comms.h"
#include "application_comms_cli.h"

#include "application_ble.h"

#if defined(RAT_LORAWAN_ENABLE)
#include "application_lorawan.h"
#endif

#include "application_mesh.h"

void application_comms_setup(void)
{
    application_ble_setup();
#if defined(RAT_LORAWAN_ENABLE)
    application_lorawan_setup();
#endif
    application_mesh_setup();
}

void application_comms_rat_enable(application_rat_t rat)
{
    switch(rat)
    {
#if defined(RAT_LORAWAN_ENABLE)
    case APP_RAT_LORAWAN:
        if (application_mesh_is_active())
        {
            application_mesh_stop();
        }
        application_lorawan_start();
        break;
#endif

    case APP_RAT_MESH:
#if defined(RAT_LORAWAN_ENABLE)
        if (application_lorawan_is_active())
        {
            application_lorawan_stop();
        }
#endif
        application_mesh_start();
        break;

    default:
        break;
    }
}

void application_comms_rat_disable(application_rat_t rat)
{
    switch(rat)
    {
#if defined(RAT_LORAWAN_ENABLE)
    case APP_RAT_LORAWAN:
        if (application_lorawan_is_active())
        {
            application_lorawan_stop();
        }
        break;
#endif

    case APP_RAT_MESH:
        if (application_mesh_is_active())
        {
            application_mesh_stop();
        }
        break;

    default:
        break;
    }
}

bool application_comms_rat_is_active(application_rat_t rat)
{
    switch(rat)
    {
#if defined(RAT_LORAWAN_ENABLE)
    case APP_RAT_LORAWAN:
        return application_lorawan_is_active();
#endif

    case APP_RAT_MESH:
        return application_mesh_is_active();

    default:
        break;
    }

    return false;
}

void application_comms_transmit(application_rat_t rat, const uint8_t *data, size_t len)
{
    switch(rat)
    {
    case APP_RAT_BLE:
        application_ble_transmit(data, len);
        break;

#if defined(RAT_LORAWAN_ENABLE)
    case APP_RAT_LORAWAN:
        application_lorawan_transmit(data, len);
        break;
#endif

    case APP_RAT_MESH:
        application_mesh_transmit_multicast(data, len);
        break;

    default:
        break;
    }
}

void application_comms_process_receive(application_rat_t rat)
{
    switch(rat)
    {
    case APP_RAT_BLE:
        application_ble_process_receive();
        break;

#if defined(RAT_LORAWAN_ENABLE)
    case APP_RAT_LORAWAN:
        application_lorawan_process_receive();
        break;
#endif

    case APP_RAT_MESH:
        application_mesh_process_receive();

    default:
        break;
    }
}
