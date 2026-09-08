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
#include "algo_peak_search.h"

typedef algo_acoustic_peak_search_context_t context_t;

static void setup(dsp_algo_t *algo)
{
    context_t *context = (context_t *)algo->context;
    arm_rfft_fast_init_f32(&(context->rffti), context->sample_size);
}

static void step(dsp_algo_t *algo, int16_t *data)
{
    context_t *context = (context_t *)algo->context;

    for (uint32_t i = 0; i < context->sample_size; i++)
    {
        context->time_domain[i] = (float32_t)data[i];
    }

    arm_rfft_fast_f32(&(context->rffti), context->time_domain, context->freq_domain, 0);
    arm_cmplx_mag_f32(context->freq_domain, context->magnitude, context->magnitude_size);
    arm_max_f32(context->magnitude, context->magnitude_size, &(context->peak_magnitude), &(context->peak_index));

    context->peak_frequency = (context->sampling_frequency * context->peak_index) / context->sample_size;
}

void acoustic_algo_peak_search_factory(dsp_algo_t *algo)
{
    algo->setup = setup;
    algo->step = step;
}
