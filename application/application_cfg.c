/*
 *  BSD 3-Clause License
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
#include <string.h>

#include <am_mcu_apollo.h>
#include <am_util.h>

#include "config_store.h"

#include "application_cfg.h"

#define CONFIG_STORE_NUM_PAGES (4)
#define CONFIG_STORE_START_PAGE \
    ((AM_HAL_FLASH_INSTANCE_PAGES * AM_HAL_FLASH_NUM_INSTANCES) - 8 - CONFIG_STORE_NUM_PAGES)

static bool param_is_str(const char *name)
{
    size_t str_len = strlen(name);
    if (str_len <= 4)
    {
        return false;
    }

    return strncmp(name + str_len - 4, "_STR", 4) == 0;
}

static void load_config_values(void)
{
    enum lfs_error status;

    for (size_t i = 0; i < APP_CFG_PARAM_MAX; i++)
    {
        if (param_is_str(app_cfg_parameters[i].name))
        {
            status = config_store_read(app_cfg_parameters[i].name,
                                       app_cfg_parameters[i].value,
                                       app_cfg_parameters[i].size);
            if (status == LFS_ERR_NOENT)
            {
                config_store_write(app_cfg_parameters[i].name,
                                   app_cfg_parameters[i].default_value,
                                   app_cfg_parameters[i].size);
            }
        }
        else
        {
            uint32_t value;
            status = config_store_read(
                app_cfg_parameters[i].name, (uint8_t *)&value, app_cfg_parameters[i].size);
            if (status == LFS_ERR_OK)
            {
                app_cfg_parameters[i].value = (void *)value;
            }
            else
            {
                value = (uint32_t)app_cfg_parameters[i].default_value;
                config_store_write(
                    app_cfg_parameters[i].name, (uint8_t *)&value, app_cfg_parameters[i].size);
            }
        }
    }
}

void application_cfg_init(void)
{
    config_store_setup(CONFIG_STORE_START_PAGE, CONFIG_STORE_NUM_PAGES);
    load_config_values();
}

void application_cfg_store_persist(const app_cfg_param_id_t id, const void *data)
{
    if (param_is_str(app_cfg_parameters[id].name))
    {
        memcpy(app_cfg_parameters[id].value, data, app_cfg_parameters[id].size);
        config_store_write(
            app_cfg_parameters[id].name, (uint8_t *)app_cfg_parameters[id].value, app_cfg_parameters[id].size);
    }
    else
    {
        uint32_t value = *((uint32_t *)data);
        app_cfg_parameters[id].value = (void *)value;
        config_store_write(
            app_cfg_parameters[id].name, (uint8_t *)&value, app_cfg_parameters[id].size);
    }
}

void application_cfg_store_nonpersist(const app_cfg_param_id_t id, const void *data)
{
    if (param_is_str(app_cfg_parameters[id].name))
    {
        memcpy(app_cfg_parameters[id].value, data, app_cfg_parameters[id].size);
    }
    else
    {
        uint32_t value = *((uint32_t *)data);
        app_cfg_parameters[id].value = (void *)value;
    }
}

void application_cfg_load_persist(const app_cfg_param_id_t id, void *data)
{
    enum lfs_error status;

    if (param_is_str(app_cfg_parameters[id].name))
    {
        status = config_store_read(app_cfg_parameters[id].name, (uint8_t *)app_cfg_parameters[id].value, app_cfg_parameters[id].size);
        const char *str = (const char *)app_cfg_parameters[id].value;
        memcpy(data, &str, sizeof(void *));
    }
    else
    {
        uint32_t value;
        status = config_store_read(app_cfg_parameters[id].name, (uint8_t *)&value, app_cfg_parameters[id].size);
        if (status == LFS_ERR_OK)
        {
            memcpy(data, &value, app_cfg_parameters[id].size);
            app_cfg_parameters[id].value = (void *)value;
        }
    }
}

void application_cfg_load_nonpersist(const app_cfg_param_id_t id, void *data)
{
    if (param_is_str(app_cfg_parameters[id].name))
    {
        const char *str = (const char *)app_cfg_parameters[id].value;
        memcpy(data, &str, sizeof(void *));
    }
    else
    {
        uint32_t value = (uint32_t)app_cfg_parameters[id].value;
        memcpy(data, &value, app_cfg_parameters[id].size);
    }
}

void application_cfg_reset(void)
{
    config_store_reset();
    load_config_values();
}
