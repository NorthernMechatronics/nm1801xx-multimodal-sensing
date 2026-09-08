/*
 *  BSD 3-Clause License
 *
 * Copyright (c) 2024, Northern Mechatronics, Inc.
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

#include "pmic.h"
#include "pmic_bq2515x_cli.h"

#define COMMAND_LINE_BUFFER_MAX     (128)

static portBASE_TYPE pmic_cli_entry(char *pui8OutBuffer,
                                                size_t ui32OutBufferLength,
                                                const char *pui8Command);

static CLI_Command_Definition_t pmic_cli_definition = {
    (const char *const) "pmic",
    (const char *const) "pmic   :  power management IC control\r\n",
    pmic_cli_entry,
    -1};

static size_t argc;
static char *argv[8];
static char argz[COMMAND_LINE_BUFFER_MAX];

struct bq2515x_dev_s bq2515x_dev;

void pmic_bq2515x_cli_register()
{
    FreeRTOS_CLIRegisterCommand(&pmic_cli_definition);
    argc = 0;
}

static void help(char *pui8OutBuffer, size_t argc, char **argv)
{
    am_util_stdio_printf("\r\nusage: pmic <command>\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("supported commands are:\r\n");
    am_util_stdio_printf("  help     display help message\r\n");
    am_util_stdio_printf("  cc       read or write [charge current]\r\n");
    am_util_stdio_printf("  id       display chip ID\r\n");
    am_util_stdio_printf("  init     init charger\r\n");
    am_util_stdio_printf("  ship     enter shipmode\r\n");
    am_util_stdio_printf("  status   display status\r\n");
    am_util_stdio_printf("  timer    read or write safety [timer value]\r\n");
    am_util_stdio_printf("  read     <reg_addr> read from register\r\n");
    am_util_stdio_printf("  write    <reg_addr> <value> write to register \r\n");
}

static void cc(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint32_t val;

    if (argc < 3)
    {
        pmic_constant_charge_current_read(&val);
        am_util_stdio_printf("BQ2515x Constant Charge Current: 0x%02X\r\n", val);
    }
    else
    {
        char *end_ptr;
        val = strtol(argv[2], &end_ptr, 10);
        pmic_constant_charge_current_write(val);
    }
}

static void id(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint32_t chip_id;
    pmic_chip_id_read(&chip_id);
    am_util_stdio_printf("BQ2515x Chip ID: 0x%02X\r\n", chip_id);
}

static void init(char *pui8OutBuffer, size_t argc, char **argv)
{
    pmic_setup();
}

static void ship(char *pui8OutBuffer, size_t argc, char **argv)
{
    pmic_enter_ship_mode();
}

static void status(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint32_t charging_status, battery_voltage_uv;
    uint32_t const_charge_current_ua, precharge_current_ua, ilim_ua;

    uint32_t const_charge_current_ma, precharge_current_ma, ilim_ma;
    float battery_voltage_v;

    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_get_charging_status(&charging_status, &bq2515x_dev);
    bq2515x_get_battery_voltage_blocking(&battery_voltage_uv, &bq2515x_dev);
    bq2515x_get_const_charge_current(&const_charge_current_ua, &bq2515x_dev);
    bq2515x_get_precharge_current(&precharge_current_ua, &bq2515x_dev);
    bq2515x_get_ilim_lvl(&ilim_ua, &bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);

    if (charging_status > BQ2515X_CHRG_STAT_FULL)
    {
        charging_status = BQ2515X_CHRG_STAT_UNKNOWN;
    }

    battery_voltage_v = (float)battery_voltage_uv / 1000000.0f;
    const_charge_current_ma = const_charge_current_ua / 1000;
    precharge_current_ma = precharge_current_ua / 1000;
    ilim_ma = ilim_ua / 1000;

    am_util_stdio_printf("Charging Status           : %s\r\n", bq2515x_charging_status_string[charging_status]);
    am_util_stdio_printf("Battery Voltage (V)       : %.4f\r\n", (double)battery_voltage_v);
    am_util_stdio_printf("Const Charge Current (mA) : %u\r\n", const_charge_current_ma);
    am_util_stdio_printf("Pre-Charge Current (mA)   : %u\r\n", precharge_current_ma);
    am_util_stdio_printf("Current Limit (mA)        : %u\r\n", ilim_ma);
}

static void timer(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint32_t val;

    if (argc < 3)
    {
        pmic_safety_timer_read(&val);
        am_util_stdio_printf("BQ2515x Safety Timer: %u\r\n", val);
    }
    else
    {
        char *end_ptr;
        val = strtol(argv[2], &end_ptr, 10);
        pmic_safety_timer_write(val);
    }
}

static void read(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint8_t reg_code;
    uint8_t reg_addr;
    char *end_ptr;
    
    if (argc < 3)
    {
        help(pui8OutBuffer, argc, argv);
        return;
    }

    reg_addr = (uint8_t)(strtoul(argv[2], &end_ptr, 16) & 0xFF);
    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_i2c_read(reg_addr, &reg_code, 1, bq2515x_dev.intf_ptr);
    bq2515x_interface_deinit(&bq2515x_dev);

    am_util_stdio_printf("BQ2515x Register: 0x%02X, Value: 0x%02X\r\n", reg_addr, reg_code);
}

static void write(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint8_t reg_code;
    uint8_t reg_addr;
    char *end_ptr;
    
    if (argc < 4)
    {
        help(pui8OutBuffer, argc, argv);
        return;
    }

    reg_addr = (uint8_t)(strtoul(argv[2], &end_ptr, 16) & 0xFF);
    reg_code = (uint8_t)(strtoul(argv[3], &end_ptr, 16) & 0xFF);
    bq2515x_interface_init(&bq2515x_dev);
    bq2515x_i2c_read(reg_addr, &reg_code, 1, bq2515x_dev.intf_ptr);
    bq2515x_interface_deinit(&bq2515x_dev);

    am_util_stdio_printf("BQ2515x Register: 0x%02X, Value: 0x%02X\r\n", reg_addr, reg_code);
}

static void wd(char *pui8OutBuffer, size_t argc, char **argv)
{
    uint8_t status;
    bq2515x_interface_init(&bq2515x_dev);
    status = bq2515x_disable_watchdog_timers(&bq2515x_dev);
    bq2515x_interface_deinit(&bq2515x_dev);

    am_util_stdio_printf("Status: 0x%02X\r\n", status);
}

portBASE_TYPE
pmic_cli_entry(char *pui8OutBuffer, size_t ui32OutBufferLength, const char *pui8Command)
{
    pui8OutBuffer[0] = 0;

    memset(argz, 0, COMMAND_LINE_BUFFER_MAX);
    strcpy(argz, pui8Command);
    FreeRTOS_CLIExtractParameters(argz, &argc, argv);

    if (strcmp(argv[1], "help") == 0)
    {
        help(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "cc") == 0)
    {
        cc(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "id") == 0)
    {
        id(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "init") == 0)
    {
        init(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "ship") == 0)
    {
        ship(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "status") == 0)
    {
        status(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "timer") == 0)
    {
        timer(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "read") == 0)
    {
        read(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "write") == 0)
    {
        write(pui8OutBuffer, argc, argv);
    }
    else if (strcmp(argv[1], "wd") == 0)
    {
        wd(pui8OutBuffer, argc, argv);
    }
    else
    {
        help(pui8OutBuffer, argc, argv);
    }

    return pdFALSE;
}
