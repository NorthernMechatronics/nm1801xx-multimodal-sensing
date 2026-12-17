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

#include "nm_util.h"
#include <am_bsp.h>
#include <am_mcu_apollo.h>
#include <am_util.h>


#include "lorawan.h"
#include "lorawan_task.h"

#include "application.h"
#include "application_cfg.h"
#include "application_lorawan.h"

#define LORAWAN_PM_ENABLE (1)

#define LORAWAN_BUFFER_SIZE   (256)
#define LORAWAN_DEFAULT_PORT  (1)
#define LORAWAN_DEFAULT_ACK   (0)
#define LORAWAN_DEFAULT_CLASS LORAWAN_CLASS_A

typedef struct
{
    uint32_t counter;
    uint32_t port;
    int32_t slot;
    int32_t dr;
    int32_t rssi;
    int32_t snr;
    uint32_t size;
    uint8_t *payload;
} lorawan_packet_t;

static uint8_t lorawan_downlink_payload[LORAWAN_BUFFER_SIZE];
static lorawan_packet_t lorawan_downlink_packet;
static volatile uint32_t lorawan_joining;

static uint32_t lorawan_stack_started = 0;

static lorawan_decoder_handler_t lorawan_decoder = NULL;

static uint32_t print_radio_message = 0;

static void on_lorawan_join_request(LmHandlerJoinParams_t *params)
{
    // Reset the joining flag.  It will be set
    // in the MLME Request callback.
    lorawan_joining = 0;
    if (params->Status == LORAMAC_HANDLER_ERROR)
    {
        lorawan_join();
    }
    else
    {
        lorawan_class_set(LORAWAN_DEFAULT_CLASS);
        lorawan_request_time_sync();
    }
}

static void on_lorawan_receive(LmHandlerAppData_t *data, LmHandlerRxParams_t *params)
{
    application_event_t message = {
        .type = APP_EVENT_RX_LORAWAN,
    };

    // Class B beacon messages has no data
    if (data == NULL)
    {
        return;
    }

    // Port 0 is reserved for MAC layer messages
    if (data->Port == 0)
    {
        return;
    }

    lorawan_downlink_packet.counter = params->DownlinkCounter;
    lorawan_downlink_packet.port = data->Port;
    lorawan_downlink_packet.slot = params->RxSlot;
    lorawan_downlink_packet.dr = params->Datarate;
    lorawan_downlink_packet.rssi = params->Rssi;
    lorawan_downlink_packet.snr = params->Snr;
    lorawan_downlink_packet.size = data->BufferSize;
    lorawan_downlink_packet.payload = lorawan_downlink_payload;
    memcpy(lorawan_downlink_payload, data->Buffer, data->BufferSize);

    application_event_send(&message);
}

static void on_lorawan_mlme_request(LoRaMacStatus_t status, MlmeReq_t *mlme, TimerTime_t delay)
{
    if (mlme->Type == MLME_JOIN)
    {
        if (status == LORAMAC_STATUS_DUTYCYCLE_RESTRICTED)
        {
            lorawan_joining = 0;
        }
        else
        {
            lorawan_joining = 1;
        }
    }
}

static void on_lorawan_sleep(LmHandlerNvmContextStates_t state, uint16_t size)
{
    if (lorawan_joining)
    {
        return;
    }

    if (state == LORAMAC_HANDLER_NVM_STORE)
    {
        lorawan_radio_port_power(false);
        am_hal_gpio_state_write(AM_BSP_GPIO_nLORA_EN, AM_HAL_GPIO_OUTPUT_SET);
    }
}

static void on_lorawan_wake(void)
{
    am_hal_gpio_state_write(AM_BSP_GPIO_nLORA_EN, AM_HAL_GPIO_OUTPUT_CLEAR);
}

void application_lorawan_setup(void)
{
    lorawan_stack_started = 0;
    lorawan_joining = 0;

    lorawan_task_create(5);
}

void application_lorawan_transmit(const uint8_t *data, size_t len)
{
    if (lorawan_stack_started == 0)
    {
        return;
    }

    lorawan_transmit(LORAWAN_DEFAULT_PORT, LORAWAN_DEFAULT_ACK, len, data);
}

void application_lorawan_start(void)
{
    lorawan_tracing_set(1);

    lorawan_network_config(LORAWAN_REGION_US915, LORAWAN_DATARATE_0, true, true);

    lorawan_activation_config(LORAWAN_ACTIVATION_OTAA, NULL);

    lorawan_key_set_by_str(LORAWAN_KEY_JOIN_EUI, "b4c231a359bc2e3d");
    lorawan_key_set_by_str(LORAWAN_KEY_APP, "01c3f004a2d6efffe32c4eda14bcd2b4");
    lorawan_key_set_by_str(LORAWAN_KEY_NWK, "3f4ca100e2fc675ea123f4eb12c4a012");

    // While callbacks are executed outside of interrupt context, they are
    // called by the LoRaWAN stack transport layer.  Avoid blocking or
    // performing excessive processing in these callbacks.
    lorawan_event_callback_register(LORAWAN_EVENT_MAC_MLME_REQUEST, on_lorawan_mlme_request);
    lorawan_event_callback_register(LORAWAN_EVENT_JOIN_REQUEST, on_lorawan_join_request);
    lorawan_event_callback_register(LORAWAN_EVENT_RX_DATA, on_lorawan_receive);

#if (LORAWAN_PM_ENABLE == 1)
    lorawan_event_callback_register(LORAWAN_EVENT_NVM_DATA_CHANGE, on_lorawan_sleep);
    lorawan_event_callback_register(LORAWAN_EVENT_WAKE, on_lorawan_wake);
#endif

    // Start the LoRaWAN stack.
    // There is no need to explicitly turn on the radio,
    // radio power management is handled by the stack.
    lorawan_start();

    // If the device had already joined the network, switch to the
    // default LoRaWAN class.
    if (lorawan_get_join_state())
    {
        lorawan_class_set(LORAWAN_DEFAULT_CLASS);
    }

    on_lorawan_sleep(LORAMAC_HANDLER_NVM_STORE, 0);

    lorawan_stack_started = 1;
}

void application_lorawan_stop(void)
{
    lorawan_stop();
}

bool application_lorawan_is_active(void)
{
    return lorawan_is_started();
}

void application_lorawan_process_receive(void)
{
    if (print_radio_message)
    {
        am_util_stdio_printf("\r\n");
        am_util_stdio_printf("LoRaWAN RAW RX\r\n");
        am_util_stdio_printf("COUNTER : %d\r\n", lorawan_downlink_packet.counter);
        am_util_stdio_printf("SLOT    : %d\r\n", lorawan_downlink_packet.slot);
        am_util_stdio_printf("DR      : %d\r\n", lorawan_downlink_packet.dr);
        am_util_stdio_printf("PORT    : %d\r\n", lorawan_downlink_packet.port);
        am_util_stdio_printf("RSSI    : %d\r\n", lorawan_downlink_packet.rssi);
        am_util_stdio_printf("SNR     : %d\r\n", lorawan_downlink_packet.snr);
        am_util_stdio_printf("PAYLOAD : %d\r\n", lorawan_downlink_packet.size);
        nm_util_print_byte_array(lorawan_downlink_payload, lorawan_downlink_packet.size, ' ', 16);
        am_util_stdio_printf("\r\n");
    }

    if (lorawan_decoder)
    {
        lorawan_decoder(lorawan_downlink_packet.counter,
                        lorawan_downlink_packet.slot,
                        lorawan_downlink_packet.dr,
                        lorawan_downlink_packet.port,
                        lorawan_downlink_packet.rssi,
                        lorawan_downlink_packet.snr,
                        lorawan_downlink_payload,
                        lorawan_downlink_packet.size);
    }
}

void application_lorawan_register_decoder(lorawan_decoder_handler_t decoder)
{
    lorawan_decoder = decoder;
}
