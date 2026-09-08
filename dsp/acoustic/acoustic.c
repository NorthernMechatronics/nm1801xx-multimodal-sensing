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
#include <arm_math.h>

#include <am_mcu_apollo.h>
#include <am_util.h>

#include <FreeRTOS.h>
#include <task.h>

#include "application.h"
#include "microphone.h"

#include "acoustic.h"
#include "algo.h"

#define PDM_DMA_BUFFER_SIZE (5860)
#define PDM_DMA_BUFFER_NUM  (2)

static uint32_t pdm_dma_buffer[PDM_DMA_BUFFER_NUM][PDM_DMA_BUFFER_SIZE];
static uint32_t pdm_dma_buffer_index;

static dsp_algo_t default_algo;
static dsp_algo_t *pcurrent_algo;

void acoustic_setup(dma_complete_callback_t dma_complete_callback)
{
    uint32_t fs;
    float resolution;

    pdm_dma_buffer_index = 0;
    microphone_callback_register(dma_complete_callback);

    memset(&default_algo, 0, sizeof(dsp_algo_t));
    pcurrent_algo = &default_algo;
}

void acoustic_algo_register(dsp_algo_t *algo)
{
    pcurrent_algo = algo;
}

void acoustic_start(void)
{
    if (pcurrent_algo->setup)
    {
        pcurrent_algo->setup(pcurrent_algo);
    }

    microphone_init();
    microphone_sample_start(
        pdm_dma_buffer[pdm_dma_buffer_index],
        pcurrent_algo->sample_size
    );
}

void acoustic_stop(void)
{
    microphone_deinit();
}

void acoustic_step(void)
{
#if defined(AM_PART_APOLLO510)
    int32_t *pdm_dma_data = microphone_get_buffer();
    am_hal_cachectrl_range_t cache_range = {
        .ui32StartAddr = (uint32_t)pdm_dma_data,
        .ui32Size = PDM_DMA_BUFFER_SIZE,
    };
    am_hal_cachectrl_dcache_invalidate(&cache_range, false);
    if (pcurrent_algo->prestep)
    {
        pcurrent_algo->prestep(pcurrent_algo);
    }

    if (pcurrent_algo->step)
    {
        uint32_t start = xTaskGetTickCount();
        pcurrent_algo->step(pcurrent_algo, (int16_t *)pdm_dma_data);
        uint32_t stop = xTaskGetTickCount();

        uint32_t delta = stop - start;
        if (start > stop)
        {
            delta = stop + (portMAX_DELAY - start);
        }
        pcurrent_algo->step_duration = delta;
    }

    if (pcurrent_algo->poststep)
    {
        pcurrent_algo->poststep(pcurrent_algo);
    }
#else
    uint32_t processing_buffer_index;
    processing_buffer_index = pdm_dma_buffer_index;
    pdm_dma_buffer_index = pdm_dma_buffer_index ^ 1;
    microphone_sample_start(
        pdm_dma_buffer[pdm_dma_buffer_index],
        pcurrent_algo->sample_size
    );

    if (pcurrent_algo->prestep)
    {
        pcurrent_algo->prestep(pcurrent_algo);
    }

    if (pcurrent_algo->step)
    {
        uint32_t start = xTaskGetTickCount();
        pcurrent_algo->step(pcurrent_algo, (int16_t *)&pdm_dma_buffer[processing_buffer_index]);
        uint32_t stop = xTaskGetTickCount();

        uint32_t delta = stop - start;
        if (start > stop)
        {
            delta = stop + (portMAX_DELAY - start);
        }
        pcurrent_algo->step_duration = delta;
    }

    if (pcurrent_algo->poststep)
    {
        pcurrent_algo->poststep(pcurrent_algo);
    }
#endif

}
