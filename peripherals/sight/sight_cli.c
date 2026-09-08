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

#include "bq2515x.h"
#include "bq2515x_hal.h"

#include "application_task.h"

#include "sight.h"
#include "sight_cli.h"

#define COMMAND_LINE_BUFFER_MAX     (128)

static portBASE_TYPE sight_cli_entry(char *pui8OutBuffer,
                                    size_t ui32OutBufferLength,
                                    const char *pui8Command);

static CLI_Command_Definition_t sight_cli_definition = {
    (const char *const) "sight",
    (const char *const) "sight  :  sight LED control\r\n",
    sight_cli_entry,
    -1};

static size_t argc;
static char *argv[8];
static char argz[COMMAND_LINE_BUFFER_MAX];

void sight_cli_register()
{
    FreeRTOS_CLIRegisterCommand(&sight_cli_definition);
    argc = 0;
}

static void help(char *pui8OutBuffer, size_t argc, char **argv)
{
    am_util_stdio_printf("\r\nusage: sight <command>\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("supported commands are:\r\n");
    am_util_stdio_printf("  power <enable|disable>\r\n");
    am_util_stdio_printf("  led <off|r g b>\r\n");
    am_util_stdio_printf("  test\r\n\r\n");
}

static void power(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (strcmp(argv[2], "enable") == 0)
    {
        sight_power_set(1);
    }
    else if (strcmp(argv[2], "disable") == 0)
    {
        sight_power_set(0);
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }
}

static void led(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (strcmp(argv[2], "off") == 0)
    {
        sight_led_off();
        return;
    }

    if (argc < 4)
    {
        help(pui8OutBuffer, argc, argv);
        return;
    }

    char *end_ptr;
    uint8_t r, g, b;
    r = strtol(argv[2], &end_ptr, 10);
    g = strtol(argv[3], &end_ptr, 10);
    b = strtol(argv[4], &end_ptr, 10);

    sight_led_on(r, g, b);
 }

portBASE_TYPE
sight_cli_entry(char *pui8OutBuffer, size_t ui32OutBufferLength, const char *pui8Command)
{
    pui8OutBuffer[0] = 0;

    memset(argz, 0, COMMAND_LINE_BUFFER_MAX);
    strcpy(argz, pui8Command);
    FreeRTOS_CLIExtractParameters(argz, &argc, argv);

    if (strcmp(argv[1], "help") == 0)
    {
        help(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "power") == 0)
    {
        power(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "led") == 0)
    {
        led(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "test") == 0)
    {
        sight_led_test();
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }

    return pdFALSE;
}
