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
#ifndef _ALGO_ACOUSTIC_SPECTROGRAM_H_
#define _ALGO_ACOUSTIC_SPECTROGRAM_H_

#include <arm_math.h>
#include "algo.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ALGO_SPECTROGRAM_PRINT_MODE_DISABLE = 0,
    ALGO_SPECTROGRAM_PRINT_MODE_BATCH_BINARY,
    ALGO_SPECTROGRAM_PRINT_MODE_BATCH_TEXT,
    ALGO_SPECTROGRAM_PRINT_MODE_STREAMING,
} algo_acoustic_spectrogram_print_mode_t;

typedef struct algo_acoustic_spectrogram_context_s {
    arm_rfft_fast_instance_f32 rffti;
    uint32_t fft_size;
    uint32_t window_size;
    uint32_t overlap_size;
    uint32_t step_size;
    uint32_t magnitude_size;
    uint32_t spectrogram_size;
    uint32_t timesteps;
    uint32_t step_duration;
    float32_t *window;
    float32_t *windowed_signal;
    float32_t *time_domain;
    float32_t *freq_domain;
    float32_t *magnitude;
    float32_t *spectrogram;
    uint8_t *spectrogram_quantized;
    float32_t frame_energy;
    float32_t inference_threshold;
    dsp_fptr_t stream_step;
    algo_acoustic_spectrogram_print_mode_t print_mode;
} algo_acoustic_spectrogram_context_t;

extern void algo_acoustic_spectrogram_factory(dsp_algo_t *algo);

#ifdef __cplusplus
}
#endif

#endif
