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

#include "lrm.h"
#include "lrm_task.h"

#include "led.h"

#include "application.h"
#include "application_cfg.h"
#include "application_mesh.h"

#define UDP_PAYLOAD_MAX_SIZE (128)

typedef struct
{
    uint8_t addr[LRM_IP6_ADDRESS_SIZE];
    uint32_t port;
    uint32_t size;
    int32_t rssi;
    uint8_t *payload;
} mesh_packet_t;

static const uint16_t mesh_channel = 2;
static const uint16_t mesh_pan_id = 0xFDF3;
static const char mesh_network_name[] = "NM MeshConnect";
static const char mesh_extended_pan_id[] = "\x61\xc2\x0b\xcf\x65\xcb\x82\x56";
static const char mesh_local_prefix[] = "\xfd\x58\x47\xf8\x0c\xd8\x54\xc4";
static const char mesh_network_key[] =
    "\xcd\x2a\x30\xa1\x17\x1f\x30\x85\x7b\xb9\x54\x09\x01\xcc\x17\x58";
static const char mesh_pksc[] = "\x57\xc0\xe7\x78\x49\xc8\xd8\x4e\x72\x6c\x9a\x84\x91\x8d\x68\x51";

static const uint32_t radio_spreading_factor = 7;
static const uint32_t radio_bandwidth = 500;
static const uint32_t radio_transmit_power_dbm = 22;
static const uint32_t radio_frequency_hz = 915000000;

static char ip6_address_string[LRM_IP6_ADDRESS_STRING_SIZE+1];

static lrm_udp_socket udp_socket;
static char udp_bind_rx_address[] = "::";
static char udp_bind_tx_address[] = "ff03::1";
static uint16_t udp_bind_port = 3499;
static mesh_packet_t udp_downlink_packet;
static uint8_t udp_downlink_payload[UDP_PAYLOAD_MAX_SIZE];

static lrm_context_t *lrm_context_handle;

static mesh_decoder_handler_t mesh_decoder = NULL;

static uint32_t print_radio_message = 0;

static void on_mesh_role_changed(lrm_context_t *context, lrm_device_role_e role)
{
    switch (role)
    {
    case LRM_DEVICE_ROLE_DISABLED:
        application_led_set_effect(LED_EFFECT_OFF);
        break;

    case LRM_DEVICE_ROLE_DETACHED:
        application_led_set_effect(LED_EFFECT_BREATHING);
        break;

    case LRM_DEVICE_ROLE_LEADER:
        application_led_set_effect(LED_EFFECT_PULSE3);
        break;

    case LRM_DEVICE_ROLE_ROUTER:
        application_led_set_effect(LED_EFFECT_PULSE2);
        break;

    case LRM_DEVICE_ROLE_CHILD:
        application_led_set_effect(LED_EFFECT_PULSE1);
        break;

    default:
        application_led_set_effect(LED_EFFECT_SOS);
        break;
    }
}

static void
on_mesh_receive(void *context, lrm_message *message, const lrm_message_info *message_info)
{
    application_event_t application_message = {
        .type = APP_EVENT_RX_MESH,
    };

    udp_downlink_packet.payload = udp_downlink_payload;
    memcpy(udp_downlink_packet.addr,
           lrm_message_info_get_peer_addr(message_info),
           LRM_IP6_ADDRESS_SIZE);

    uint16_t offset = lrm_message_get_offset(message);
    udp_downlink_packet.port = lrm_message_info_get_peer_port(message_info);
    udp_downlink_packet.size = lrm_message_get_length(message) - offset;
    udp_downlink_packet.rssi = lrm_message_get_rss(message);

    lrm_message_read(message, offset, udp_downlink_packet.payload, udp_downlink_packet.size);

    application_event_send(&application_message);
}

static void mesh_network_config(void)
{
    lrm_network_config_t lrm_config;

    lrm_config.networkName = (char *)mesh_network_name;
    lrm_config.panId = mesh_pan_id;
    lrm_config.extendedPanId = mesh_extended_pan_id;
    lrm_config.meshLocalPrefix = mesh_local_prefix;

    lrm_config.channel = mesh_channel;
    lrm_config.networkKey = mesh_network_key;
    lrm_config.pskc = mesh_pksc;

    lrm_network_configure(lrm_context_handle, &lrm_config);
}

static void mesh_radio_config(void)
{
    lrm_radio_set_cfg(lrm_context_handle, LRM_RADIO_CFG_FREQUENCY, radio_frequency_hz);
    lrm_radio_set_cfg(lrm_context_handle, LRM_RADIO_CFG_SPREADING_FACTOR, radio_spreading_factor);
    lrm_radio_set_cfg(lrm_context_handle, LRM_RADIO_CFG_BANDWIDTH, radio_bandwidth);
    lrm_radio_set_cfg(lrm_context_handle, LRM_RADIO_CFG_TX_POWER, radio_transmit_power_dbm);
}

static void mesh_start(void)
{
    if (lrm_context_handle != NULL)
    {
        return;
    }

    lrm_context_handle = lrm_init();
    if (!lrm_is_configured(lrm_context_handle))
    {
        mesh_network_config();
    }
    mesh_radio_config();
    lrm_set_role_changed_callback(lrm_context_handle, on_mesh_role_changed);

    lrm_radio_on();
    lrm_error_e ret = lrm_network_start(lrm_context_handle);
    if (ret != LRM_ERROR_NONE)
    {
        lrm_radio_off();
        return;
    }

    if (lrm_is_network_started(lrm_context_handle))
    {
        lrm_udp_open(lrm_context_handle, &udp_socket, on_mesh_receive, NULL);
        lrm_udp_bind(lrm_context_handle, &udp_socket, udp_bind_rx_address, udp_bind_port);
    }
    else
    {
        lrm_radio_off();
    }
}

static void mesh_stop(void)
{
    if (lrm_context_handle == NULL)
    {
        return;
    }

    if (lrm_is_network_started(lrm_context_handle) == false)
    {
        return;
    }

    lrm_udp_close(lrm_context_handle, &udp_socket);
    lrm_network_stop(lrm_context_handle);
    lrm_radio_off();

    lrm_context_handle == NULL;
}

static void mesh_radio_on(void)
{
    // TODO: use power management interface
    am_hal_gpio_state_write(AM_BSP_GPIO_nLORA_EN, AM_HAL_GPIO_OUTPUT_CLEAR);
    lrm_radio_start(lrm_context_handle);
}

static void mesh_radio_off(void)
{
    // TODO: use power management interface
    am_hal_gpio_state_write(AM_BSP_GPIO_nLORA_EN, AM_HAL_GPIO_OUTPUT_SET);
    lrm_radio_stop(lrm_context_handle);
}

void application_mesh_setup(void)
{
    lrm_context_handle = NULL;
    lrm_register_callback(LRM_CALLBACK_RADIO_ON, mesh_radio_on);
    lrm_register_callback(LRM_CALLBACK_RADIO_OFF, mesh_radio_off);

    lrm_task_create(5);
}

void application_mesh_factory_reset()
{
    lrm_factory_reset(lrm_context_handle);
}

void application_mesh_transmit_multicast(const uint8_t *data, size_t len)
{
    lrm_udp_send(lrm_context_handle,
                 &udp_socket,
                 (char *)udp_bind_tx_address,
                 udp_bind_port,
                 (uint8_t *)data,
                 len);
}

void application_mesh_transmit_unicast(const char *addr, const uint8_t *data, size_t len)
{
    lrm_udp_send(
        lrm_context_handle, &udp_socket, (char *)addr, udp_bind_port, (uint8_t *)data, len);
}

void application_mesh_start(void)
{
    mesh_start();
}

void application_mesh_stop(void)
{
    mesh_stop();
}

bool application_mesh_is_active(void)
{
    if (lrm_context_handle == false)
    {
        return false;
    }

    lrm_device_role_e role = lrm_get_device_role(lrm_context_handle);

    if ((role != LRM_DEVICE_ROLE_DISABLED) && (role != LRM_DEVICE_ROLE_DETACHED))
    {
        return true;
    }

    return false;
}

const lrm_ip6_address *application_mesh_address_get(void)
{
    const lrm_ip6_address *address = NULL;

    if (lrm_is_network_started(lrm_context_handle) == false)
    {
        return NULL;
    }

    lrm_ip6_address_get(lrm_context_handle, LRM_IP6_ADDR_TYPE_MESH_LOCAL, &address);

    return address;
}

const char *application_mesh_address_string_get(void)
{
    const lrm_ip6_address *address = NULL;

    if (lrm_is_network_started(lrm_context_handle) == false)
    {
        return NULL;
    }

    lrm_ip6_address_get(lrm_context_handle, LRM_IP6_ADDR_TYPE_MESH_LOCAL, &address);

    memset(ip6_address_string, 0, LRM_IP6_ADDRESS_STRING_SIZE+1);
    lrm_ip6_address_to_string(address, ip6_address_string, LRM_IP6_ADDRESS_STRING_SIZE);

    return ip6_address_string;
}

void application_mesh_process_receive(void)
{
    char ip6_str[LRM_IP6_ADDRESS_STRING_SIZE];
    lrm_ip6_address_to_string(
        (const lrm_ip6_address *)udp_downlink_packet.addr, ip6_str, LRM_IP6_ADDRESS_STRING_SIZE);

    application_cfg_load_nonpersist(APP_CFG_COMMS_PRINT_RADIO_MESSAGE, &print_radio_message);

    if (print_radio_message)
    {
        am_util_stdio_printf("\r\n");
        am_util_stdio_printf("MESH RAW RX\r\n");
        am_util_stdio_printf("FROM    : %s\r\n", ip6_str);
        am_util_stdio_printf("PORT    : %d\r\n", udp_downlink_packet.port);
        am_util_stdio_printf("RSSI    : %d\r\n", udp_downlink_packet.rssi);
        am_util_stdio_printf("PAYLOAD : %d\r\n", udp_downlink_packet.size);
        nm_util_print_byte_array(udp_downlink_payload, udp_downlink_packet.size, ' ', 16);
        am_util_stdio_printf("\r\n");
    }

    if (mesh_decoder)
    {
        mesh_decoder(udp_downlink_packet.addr,
                     udp_downlink_packet.port,
                     udp_downlink_packet.rssi,
                     udp_downlink_payload,
                     udp_downlink_packet.size);
    }
}

void application_mesh_register_decoder(mesh_decoder_handler_t decoder)
{
    mesh_decoder = decoder;
}
