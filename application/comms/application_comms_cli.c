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
#include <stdlib.h>
#include <string.h>

#include <am_mcu_apollo.h>
#include <am_util.h>
#include "nm_util.h"

#include <FreeRTOS.h>
#include <FreeRTOS_CLI.h>

#include "application_mesh.h"

#include "application_comms.h"
#include "application_comms_cli.h"

typedef enum {
    COMMS_CLI_ERR_MISSING_COMMAND,
    COMMS_CLI_ERR_MISSING_PAYLOAD,
    COMMS_CLI_ERR_INSUFFICIENT_ARGUMENTS,
} comms_cli_error_t;

#define COMMAND_LINE_ARG_MAX         (12)
#define COMMAND_LINE_BUFFER_MAX     (256)

static portBASE_TYPE comms_cli_entry(char *pui8OutBuffer,
                                     size_t ui32OutBufferLength,
                                     const char *pui8Command);

static CLI_Command_Definition_t comms_cli_definition = {
    (const char *const) "comms",
    (const char *const) "comms  :  Application layer communication control.\r\n",
    comms_cli_entry,
    -1};

static size_t argc;
static char *argv[COMMAND_LINE_ARG_MAX];
static char argz[COMMAND_LINE_BUFFER_MAX];

static uint8_t comms_cli_buffer[COMMAND_LINE_BUFFER_MAX];

void application_comms_cli_register()
{
    FreeRTOS_CLIRegisterCommand(&comms_cli_definition);
    argc = 0;
}

static void print_help(void)
{
    am_util_stdio_printf("\r\nusage: comms <rat> <cmd>\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("supported RATs are:\r\n");
    am_util_stdio_printf("  ble     <send> <payload>\r\n");
#if defined(RAT_LORAWAN_ENABLE)
    am_util_stdio_printf("  lorawan <send> <payload>\r\n");
    am_util_stdio_printf("          <start>\r\n");
    am_util_stdio_printf("          <stop>\r\n");
#endif
    am_util_stdio_printf("  mesh    <send> <payload>\r\n");
    am_util_stdio_printf("          <unicast> <addr> <payload>\r\n");
    am_util_stdio_printf("          <start>\r\n");
    am_util_stdio_printf("          <stop>\r\n");
}

static void print_error(comms_cli_error_t error)
{
    switch(error)
    {
    case COMMS_CLI_ERR_MISSING_COMMAND:
        am_util_stdio_printf("\r\nmissing command\r\n");
        break;

    case COMMS_CLI_ERR_MISSING_PAYLOAD:
        am_util_stdio_printf("\r\nmissing payload\r\n");
        break;

    case COMMS_CLI_ERR_INSUFFICIENT_ARGUMENTS:
        am_util_stdio_printf("\r\ninsufficient arguments\r\n");
        break;
    
    default:
        am_util_stdio_printf("\r\nunknown error\r\n");
        break;
    }

    print_help();
}

static void help(char *pui8OutBuffer, size_t argc, char **argv)
{
    print_help();
}

static void ble(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (argc < 3)
    {
        print_error(COMMS_CLI_ERR_MISSING_COMMAND);
        return;
    }

    if (strcmp(argv[2], "send") == 0)
    {
        if (argc < 4)
        {
            print_error(COMMS_CLI_ERR_MISSING_PAYLOAD);
            return;
        }

        size_t payload_len = 0;
        nm_util_hexstr_to_bin(argv[argc - 1], comms_cli_buffer, &payload_len);
        application_comms_transmit(APP_RAT_BLE, comms_cli_buffer, payload_len);
    }
}

#if defined(RAT_LORAWAN_ENABLE)
static void lorawan(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (argc < 3)
    {
        print_error(COMMS_CLI_ERR_MISSING_COMMAND);
        return;
    }

    if (strcmp(argv[2], "send") == 0)
    {
        if (argc < 4)
        {
            print_error(COMMS_CLI_ERR_MISSING_PAYLOAD);
            return;
        }

        size_t payload_len = 0;
        nm_util_hexstr_to_bin(argv[argc - 1], comms_cli_buffer, &payload_len);
        application_comms_transmit(APP_RAT_LORAWAN, comms_cli_buffer, payload_len);
    }
    else if (strcmp(argv[2], "start") == 0)
    {
        application_comms_rat_enable(APP_RAT_LORAWAN);
    }
    else if (strcmp(argv[2], "stop") == 0)
    {
        application_comms_rat_disable(APP_RAT_LORAWAN);
    }
}
#endif

static void mesh(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (argc < 3)
    {
        print_error(COMMS_CLI_ERR_MISSING_COMMAND);
        return;
    }

    if (strcmp(argv[2], "send") == 0)
    {
        if (argc < 4)
        {
            print_error(COMMS_CLI_ERR_MISSING_PAYLOAD);
            return;
        }

        size_t payload_len = 0;
        nm_util_hexstr_to_bin(argv[argc - 1], comms_cli_buffer, &payload_len);
        application_comms_transmit(APP_RAT_MESH, comms_cli_buffer, payload_len);
    }
    else if (strcmp(argv[2], "unicast") == 0)
    {
        if (argc < 5)
        {
            print_error(COMMS_CLI_ERR_INSUFFICIENT_ARGUMENTS);
            return;
        }

        size_t payload_len = 0;
        char *address = argv[3];
        nm_util_hexstr_to_bin(argv[argc - 1], comms_cli_buffer, &payload_len);
        application_mesh_transmit_unicast(address, comms_cli_buffer, payload_len);
    }
    else if (strcmp(argv[2], "start") == 0)
    {
        application_comms_rat_enable(APP_RAT_MESH);
    }
    else if (strcmp(argv[2], "stop") == 0)
    {
        application_comms_rat_disable(APP_RAT_MESH);
    }
}

portBASE_TYPE
comms_cli_entry(char *pui8OutBuffer, size_t ui32OutBufferLength, const char *pui8Command)
{
    pui8OutBuffer[0] = 0;

    memset(argz, 0, COMMAND_LINE_BUFFER_MAX);
    strcpy(argz, pui8Command);
    FreeRTOS_CLIExtractParameters(argz, &argc, argv);

    if (strcmp(argv[1], "help") == 0)
    {
        help(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "ble") == 0)
    {
        ble(pui8OutBuffer, argc, argv);
    }
#if defined(RAT_LORAWAN_ENABLE)
    else if (strcmp(argv[1], "lorawan") == 0)
    {
        lorawan(pui8OutBuffer, argc, argv);
    }
#endif
    else if (strcmp(argv[1], "mesh") == 0)
    {
        mesh(pui8OutBuffer, argc, argv);
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }

    return pdFALSE;
}
