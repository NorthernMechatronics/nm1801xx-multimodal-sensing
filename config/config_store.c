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

#include "lfs.h"
#include "lfs_hal.h"

#include "config_store.h"

#define CONFIG_STORE_CACHE_SIZE     64
#define CONFIG_STORE_LOOKAHEAD_SIZE 64

static lfs_t config_store_lfs;
static uint8_t config_store_read_buffer[CONFIG_STORE_CACHE_SIZE];
static uint8_t config_store_prog_buffer[CONFIG_STORE_CACHE_SIZE];
static uint8_t config_store_lookahead_buffer[CONFIG_STORE_LOOKAHEAD_SIZE];

static struct lfs_config config_store_settings = {
    .context = (void *)0, // starting page number
    .read = littlefs_hal_read,
    .prog = littlefs_hal_prog,
    .erase = littlefs_hal_erase,
    .sync = littlefs_hal_sync,
    .read_size = 4,                       // minimum number of bytes per read
    .prog_size = 4,                       // minimum number of bytes per write
    .block_size = AM_HAL_FLASH_PAGE_SIZE, // size per page
    .block_count = 0,                     // number of pages used for the file system
    .cache_size = CONFIG_STORE_CACHE_SIZE,
    .lookahead_size = CONFIG_STORE_LOOKAHEAD_SIZE,
    .block_cycles = 500,
    .read_buffer = config_store_read_buffer,
    .prog_buffer = config_store_prog_buffer,
    .lookahead_buffer = config_store_lookahead_buffer,
};

static void config_store_format(void)
{
    lfs_format(&config_store_lfs, &config_store_settings);
    lfs_mount(&config_store_lfs, &config_store_settings);
}

enum lfs_error config_store_read(const uint8_t *name, uint8_t *data, size_t len)
{
    enum lfs_error err;
    lfs_file_t config_store_file;

    err = lfs_file_open(&config_store_lfs, &config_store_file, name, LFS_O_RDWR);
    if (err != LFS_ERR_OK)
    {
        return err;
    }

    size_t size = lfs_file_read(&config_store_lfs, &config_store_file, data, len);
    lfs_file_close(&config_store_lfs, &config_store_file);

    if (size == 0)
    {
        err = LFS_ERR_NOATTR;
    }

    return err;
}

void config_store_write(const uint8_t *name, const uint8_t *data, size_t len)
{
    lfs_file_t config_store_file;
    lfs_file_open(
        &config_store_lfs, &config_store_file, name, LFS_O_RDWR | LFS_O_CREAT | LFS_O_TRUNC);
    lfs_file_write(&config_store_lfs, &config_store_file, data, len);
    lfs_file_close(&config_store_lfs, &config_store_file);
}

void config_store_clear(const uint8_t *name)
{
    lfs_file_t config_store_file;
    lfs_file_open(
        &config_store_lfs, &config_store_file, name, LFS_O_RDWR | LFS_O_CREAT | LFS_O_TRUNC);
    lfs_file_close(&config_store_lfs, &config_store_file);
}

static bool config_store_exist(const uint8_t *name)
{
    struct lfs_info info;
    if (lfs_stat(&config_store_lfs, name, &info) == LFS_ERR_OK)
    {
        return true;
    }

    return false;
}

void config_store_setup(uint32_t start_page, uint32_t num_pages)
{
    enum lfs_error error;

    config_store_settings.context = (void *)start_page;
    config_store_settings.block_count = num_pages;

    error = lfs_mount(&config_store_lfs, &config_store_settings);
    if (error != LFS_ERR_OK)
    {
        config_store_format();
    }
}

void config_store_info(uint32_t *start, uint32_t *end, uint32_t *block_size)
{
    if (config_store_settings.context == 0)
    {
        return;
    }

    *start = (uint32_t)config_store_settings.context * AM_HAL_FLASH_PAGE_SIZE;
    *end = ((uint32_t)config_store_settings.context + config_store_settings.block_count) *
           AM_HAL_FLASH_PAGE_SIZE;
    *block_size = config_store_settings.block_size;
}

void config_store_reset(void)
{
    config_store_format();
}
