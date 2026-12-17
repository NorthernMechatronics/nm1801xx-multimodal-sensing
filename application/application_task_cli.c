/*
 * BSD 3-Clause License
 *
 * Copyright (c) 2026, Northern Mechatronics, Inc.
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

#include "nm_app_version.h"
#include "nm_sdk_version.h"

#include "application.h"
#include "application_cfg.h"
#include "application_dsp.h"
#include "application_task_cli.h"

#include "visual_notification.h"

#define COMMAND_LINE_BUFFER_MAX (128)

static portBASE_TYPE application_task_cli_entry(char *pui8OutBuffer,
                                                size_t ui32OutBufferLength,
                                                const char *pui8Command);

static CLI_Command_Definition_t application_task_cli_definition = {
    (const char *const)"app",
    (const char *const)"app    :  application control\r\n",
    application_task_cli_entry,
    -1};

static size_t argc;
static char *argv[8];
static char argz[COMMAND_LINE_BUFFER_MAX];

void application_task_cli_register()
{
    FreeRTOS_CLIRegisterCommand(&application_task_cli_definition);
    argc = 0;
}

static void help(char *pui8OutBuffer, size_t argc, char **argv)
{
    am_util_stdio_printf("\r\nusage: app <command>\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("supported commands are:\r\n");
    am_util_stdio_printf("  help     display help message\r\n");
    am_util_stdio_printf("  cfg      <parameter_name> [value]\r\n");
    am_util_stdio_printf("  dsp      <start|stop|config|data>\r\n");
    am_util_stdio_printf("  reset    perform a soft reset\r\n");
    am_util_stdio_printf("  version  output version information\r\n\r\n");
}

static void version(char *pui8OutBuffer, size_t argc, char **argv)
{
    am_util_stdio_printf("\r\nSDK version %s\r\n", nm_sdk_version);
    am_util_stdio_printf("Application template version %s\r\n", nm_app_version);
}

static void cfg_list(void)
{
    for (size_t i = 0; i < APP_CFG_PARAM_MAX; i++)
    {
        am_util_stdio_printf("  %s\r\n", app_cfg_parameters[i].name);
    }
}

static uint32_t cfg_id(const char *name)
{
    size_t i;
    for (i = 0; i < APP_CFG_PARAM_MAX; i++)
    {
        if (strcmp(app_cfg_parameters[i].name, name) == 0)
        {
            break;
        }
    }

    return i;
}

static bool cfg_is_suffix(const char *name, const char *suffix)
{
    size_t str_len = strlen(name);
    size_t suffix_len = strlen(suffix);
    if (str_len <= suffix_len)
    {
        return false;
    }

    return strncmp(name + str_len - suffix_len, suffix, suffix_len) == 0;
}

static bool cfg_is_hex(const char *value)
{
    if ((value[0] == 'x') || (value[0] == 'X'))
    {
        return true;
    }

    return false;
}

static void cfg(char *pui8OutBuffer, size_t argc, char **argv)
{
    if (argc < 3)
    {
        am_util_stdio_printf("\r\nParameter name not specified. Valid names are:\r\n\r\n");
        cfg_list();
        return;
    }

    if (strcmp(argv[2], "reset") == 0)
    {
        application_cfg_reset();
        am_util_stdio_printf("Configuration reset to default values.\r\n");
        return;
    }

    size_t id = cfg_id(argv[2]);
    if (id >= APP_CFG_PARAM_MAX)
    {
        am_util_stdio_printf("\r\nInvalid parameter name. Valid names are:\r\n\r\n");
        cfg_list();
        return;
    }

    if (cfg_is_suffix(argv[2], "_STR"))
    {
        if (argc == 3)
        {
            const char *str;
            application_cfg_load_persist(id, (void *)&str);
            am_util_stdio_printf("%s\r\n", str);
        }
        else
        {
            application_cfg_store_persist(id, argv[3]);
            switch (id)
            {
            case APP_CFG_DEVICE_NAME_STR:
                am_util_stdio_printf(
                    "Reboot device for the new BLE device name to take effect.\r\n");
                break;

            default:
                break;
            }
        }
    }
    else if (cfg_is_suffix(argv[2], "_F"))
    {
        if (argc == 3)
        {
            float value;
            application_cfg_load_persist(id, (void *)&value);
            am_util_stdio_printf("%f\r\n", (double)value);
        }
        else
        {
            float value = 0.0f;
            value = strtof(argv[3], NULL);
            application_cfg_store_persist(id, (void *)&value);
            switch (id)
            {
            case APP_CFG_ALERT_INTERVAL_BACKOFF_FACTOR_F:
                application_alert_update_parameters();
                break;

            default:
                break;
            }
        }
    }
    else
    {
        if (argc == 3)
        {
            uint32_t value = 0;
            application_cfg_load_persist(id, &value);
            am_util_stdio_printf("%u\r\n", value);
        }
        else
        {
            uint32_t value;
            if (cfg_is_hex(argv[3]))
            {
                value = strtoul(argv[3], NULL, 16);
            }
            else
            {
                value = strtoul(argv[3], NULL, 10);
            }
            application_cfg_store_persist(id, &value);

            switch (id)
            {
            case APP_CFG_VISUAL_INDICATION_DURATION_MS:
                visual_notification_duration_set(value);
                break;

            case APP_CFG_ALERT_INTERVAL_MAX_MS:
            case APP_CFG_ALERT_INTERVAL_INITIAL_MS:
            case APP_CFG_ALERT_DURATION_MAX_MS:
                application_alert_update_parameters();
                break;

            default:
                break;
            }
        }
    }
}

static void dsp(char *pui8OutBuffer, size_t argc, char **argv)
{
    application_event_t event;
    if (strcmp(argv[2], "start") == 0)
    {
        uint32_t iteration, options;
        options = 0;
        if (argc > 2)
        {
            iteration = strtoul(argv[3], NULL, 10);
        }
        if (argc > 3)
        {
            options = strtoul(argv[4], NULL, 10);
        }
        application_dsp_config(iteration, options);

        event.type = APP_EVENT_DSP_START;
        application_event_send(&event);
    }
    else if (strcmp(argv[2], "stop") == 0)
    {
        event.type = APP_EVENT_DSP_STOP;
        application_event_send(&event);
    }
    else if (strcmp(argv[2], "config") == 0)
    {
        application_dsp_print_config();
    }
    else if (strcmp(argv[2], "data") == 0)
    {
        uint32_t binary_mode = 0;
        if (argc > 2)
        {
            binary_mode = strtoul(argv[3], NULL, 10);
        }
        application_dsp_print_data(binary_mode);
    }
    else if (strcmp(argv[2], "print") == 0)
    {
        uint32_t print_mode = 0;
        if (argc > 2)
        {
            print_mode = strtoul(argv[3], NULL, 10);
        }
        application_dsp_print_mode(print_mode);
    }
}

portBASE_TYPE
application_task_cli_entry(char *pui8OutBuffer, size_t ui32OutBufferLength, const char *pui8Command)
{
    pui8OutBuffer[0] = 0;

    memset(argz, 0, COMMAND_LINE_BUFFER_MAX);
    strcpy(argz, pui8Command);
    FreeRTOS_CLIExtractParameters(argz, &argc, argv);

    if (strcmp(argv[1], "help") == 0)
    {
        help(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "cfg") == 0)
    {
        cfg(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "dsp") == 0)
    {
        dsp(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "reset") == 0)
    {
        NVIC_SystemReset();
    }
    else if (strcmp(argv[1], "version") == 0)
    {
        version(pui8OutBuffer, argc, argv);
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }

    return pdFALSE;
}
