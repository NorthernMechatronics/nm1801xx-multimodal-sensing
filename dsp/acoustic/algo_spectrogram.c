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

#include "algo.h"
#include "algo_spectrogram.h"

typedef algo_acoustic_spectrogram_context_t context_t;

static void setup(dsp_algo_t *algo)
{
    context_t *context = (context_t *)algo->context;

    arm_rfft_fast_init_f32(&(context->rffti), context->window_size);
    arm_hamming_f32(context->window, context->window_size);
}

static void step(dsp_algo_t *algo, int16_t *data)
{
    context_t *context = (context_t *)algo->context;

    context->frame_energy = 0.0f;
    for (uint32_t offset = 0, m = 0;
        (offset < (algo->sample_size - context->step_size)) && (m < context->timesteps);
        offset += context->step_size, m++
    )
    {
        for (uint32_t i = 0; i < context->window_size; i++)
        {
            context->time_domain[i] = data[offset + i];
        }

        arm_mult_f32(context->time_domain, context->window, context->windowed_signal, context->window_size);
        arm_rfft_fast_f32(&(context->rffti), context->windowed_signal, context->freq_domain, 0);
        arm_cmplx_mag_f32(context->freq_domain, context->magnitude, context->magnitude_size);

        for (uint32_t j = 0; j < context->magnitude_size; j++)
        {
            context->spectrogram[m*context->magnitude_size + j] = context->magnitude[j];
            context->frame_energy += context->magnitude[j];
        }

        // uncomment below for log scale amplitude
        // arm_offset_f32(context->magnitude, 1e-12, context->magnitude, context->magnitude_size);
        // arm_vlog_f32(context->magnitude, &(context->spectrogram[m*context->magnitude_size]), context->magnitude_size);
        // arm_scale_f32(context->magnitude, 4.3429448190325176f, &(context->spectrogram[m*context->magnitude_size]), context->magnitude_size);

        if (context->stream_step)
        {
            context->stream_step(algo);
        }
    }

    float32_t max_value;
    uint32_t  max_index;
    arm_max_f32(context->spectrogram, context->spectrogram_size, &max_value, &max_index);
    for (uint32_t i = 0; i < context->spectrogram_size; i++)
    {
        context->spectrogram_quantized[i] = (uint8_t)(context->spectrogram[i] * 255.0f / max_value);
    }
}

void algo_acoustic_spectrogram_factory(dsp_algo_t *algo)
{
    algo->setup = setup;
    algo->step = step;
}
