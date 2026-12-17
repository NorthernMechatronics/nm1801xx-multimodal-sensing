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

#include <FreeRTOS.h>
#include <FreeRTOS_CLI.h>

#include "application_cfg.h"
#include "application_message.h"
#include "application_message_cli.h"

typedef enum
{
    MSG_CLI_ERR_MISSING_COMMAND,
    MSG_CLI_ERR_MISSING_PAYLOAD,
    MSG_CLI_ERR_INSUFFICIENT_ARGUMENTS,
} msg_cli_error_t;

#define COMMAND_LINE_ARG_MAX    (12)
#define COMMAND_LINE_BUFFER_MAX (256)

static portBASE_TYPE application_message_cli_entry(char *pui8OutBuffer,
                                                   size_t ui32OutBufferLength,
                                                   const char *pui8Command);

static CLI_Command_Definition_t application_message_cli_definition = {
    (const char *const)"msg",
    (const char *const)"msg    :  Messaging sub-system user interface.\r\n",
    application_message_cli_entry,
    -1};

static size_t argc;
static char *argv[COMMAND_LINE_ARG_MAX];
static char argz[COMMAND_LINE_BUFFER_MAX];

static uint8_t msg_cli_buffer[COMMAND_LINE_BUFFER_MAX];

void application_message_cli_register()
{
    FreeRTOS_CLIRegisterCommand(&application_message_cli_definition);
    argc = 0;
}

static void print_help(void)
{
    am_util_stdio_printf("\r\nusage: msg <command>\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("supported commands are:\r\n");
    am_util_stdio_printf("  help     display help message\r\n");
    am_util_stdio_printf("  send     [sender] [ip6] <content>\r\n");
}

static void print_error(msg_cli_error_t error)
{
    switch (error)
    {
    case MSG_CLI_ERR_MISSING_COMMAND:
        am_util_stdio_printf("\r\nmissing command\r\n");
        break;

    case MSG_CLI_ERR_MISSING_PAYLOAD:
        am_util_stdio_printf("\r\nmissing payload\r\n");
        break;

    case MSG_CLI_ERR_INSUFFICIENT_ARGUMENTS:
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

static void send(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (argc < 3)
    {
        print_error(MSG_CLI_ERR_INSUFFICIENT_ARGUMENTS);
        return;
    }

    if (strcmp(argv[2], "report") == 0)
    {
        if (argc == 4)
        {
            // multicast: payload string only
            application_message_send_report_text(0, NULL, NULL, argv[argc - 1]);
        }
        else if (argc == 5)
        {
            // multicast: sender + payload string
            application_message_send_report_text(0, argv[argc - 2], NULL, argv[argc - 1]);
        }
        else if (argc == 6)
        {
            // unicast: sender + recipient ip6 + payload string
            application_message_send_report_text(0, argv[argc - 3], argv[argc - 2], argv[argc - 1]);
        }
    }
    else if (strcmp(argv[2], "request") == 0)
    {
        if (argc == 3)
        {
            // multicast: no additional arguments
            application_message_send_request_identify(0, NULL, true);
        }
        else if (argc == 4)
        {
            // unicast: recipient ip6 only
            application_message_send_request_identify(0, argv[argc - 1], true);
        }
    }
    else if (strcmp(argv[2], "response") == 0)
    {
        const char *device_name = NULL;
        application_cfg_load_nonpersist(APP_CFG_DEVICE_NAME_STR, (void *)&device_name);
        if (argc == 3)
        {
            // multicast: no additional arguments
            application_message_send_response_identify(0, NULL, device_name, true);
        }
        else if (argc == 4)
        {
            // unicast: recipient ip6 only
            application_message_send_response_identify(0, argv[argc - 1], device_name, true);
        }
    }
}

portBASE_TYPE application_message_cli_entry(char *pui8OutBuffer,
                                            size_t ui32OutBufferLength,
                                            const char *pui8Command)
{
    pui8OutBuffer[0] = 0;

    memset(argz, 0, COMMAND_LINE_BUFFER_MAX);
    strcpy(argz, pui8Command);
    FreeRTOS_CLIExtractParameters(argz, &argc, argv);

    if (strcmp(argv[1], "help") == 0)
    {
        help(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "send") == 0)
    {
        send(pui8OutBuffer, argc, argv);
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }

    return pdFALSE;
}
