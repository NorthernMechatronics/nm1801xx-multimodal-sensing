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
#include <am_bsp.h>

#include <FreeRTOS.h>
#include <queue.h>
#include <task.h>

#include "application.h"
#include "application_dsp.h"

#include "acoustic.h"
#include "microphone.h"

#include "algo.h"
#include "algo_spectrogram.h"

#define SAMPLE_SIZE      (5860)
#define FFT_SIZE         (512)
#define WINDOW_SIZE      (256)
#define OVERLAP_SIZE     (128)
#define STEP_SIZE        (WINDOW_SIZE - OVERLAP_SIZE)
#define TIMESTEPS        ((SAMPLE_SIZE / STEP_SIZE) - 1)
#define MAGNITUDE_SIZE   (WINDOW_SIZE / 2)
#define SPECTROGRAM_SIZE (MAGNITUDE_SIZE * TIMESTEPS)

static float32_t time_domain_buffer[WINDOW_SIZE];
static float32_t freq_domain_buffer[WINDOW_SIZE];
static float32_t mag_buffer[MAGNITUDE_SIZE];

static float32_t window[WINDOW_SIZE];
static float32_t windowed_signal[WINDOW_SIZE];
static float32_t spectrogram_buffer[SPECTROGRAM_SIZE];
static uint8_t   spectrogram_quantized_buffer[SPECTROGRAM_SIZE];

static algo_acoustic_spectrogram_context_t spectrogram_context;
static dsp_algo_t spectrogram;

static uint32_t dsp_options, dsp_iteration;
static bool dsp_active;

static void spectrogram_stream_step(dsp_algo_t *algo);

static void setup_spectrogram(void)
{
    algo_acoustic_spectrogram_factory(&spectrogram);

    spectrogram.sample_size = SAMPLE_SIZE;
    spectrogram.context = &spectrogram_context;

    spectrogram_context.fft_size         = FFT_SIZE;
    spectrogram_context.window_size      = WINDOW_SIZE;
    spectrogram_context.overlap_size     = OVERLAP_SIZE;
    spectrogram_context.step_size        = STEP_SIZE;
    spectrogram_context.magnitude_size   = MAGNITUDE_SIZE;
    spectrogram_context.timesteps        = TIMESTEPS;
    spectrogram_context.spectrogram_size = SPECTROGRAM_SIZE;

    spectrogram_context.window          = window;
    spectrogram_context.windowed_signal = windowed_signal;
    spectrogram_context.time_domain     = time_domain_buffer;
    spectrogram_context.freq_domain     = freq_domain_buffer;
    spectrogram_context.magnitude       = mag_buffer;
    spectrogram_context.spectrogram     = spectrogram_buffer;
    spectrogram_context.spectrogram_quantized = spectrogram_quantized_buffer;
    spectrogram_context.stream_step     = spectrogram_stream_step;

    spectrogram_context.frame_energy        = 0.0f;

    spectrogram_context.print_mode      = 0;
}

static void spectrogram_stream_step(dsp_algo_t *algo)
{
    if (spectrogram_context.print_mode == ALGO_SPECTROGRAM_PRINT_MODE_STREAMING)
    {
        uint32_t bytes_transferred = 0;
        am_hal_uart_transfer_t transfer = {
            .ui32Direction = AM_HAL_UART_WRITE,
            .pui8Data = (uint8_t *)spectrogram_context.magnitude,
            .ui32NumBytes = MAGNITUDE_SIZE * sizeof(float32_t),
            .ui32TimeoutMs = AM_HAL_UART_WAIT_FOREVER,
            .pui32BytesTransferred = &bytes_transferred,
        };

        am_util_stdio_printf("\xDE\xAD");
        am_bsp_com_uart_transfer(&transfer);
        am_util_stdio_printf("\xBE\xEF");
    }
}

static void on_dma_complete(void)
{
    application_event_t event;

    event.type = APP_EVENT_DSP_DMA_COMPLETE;
    application_event_send(&event);
}

void application_dsp_setup(void)
{
    dsp_active = false;
    dsp_options = 0;
    dsp_iteration = 0;

    setup_spectrogram();

    acoustic_setup(on_dma_complete);
    acoustic_algo_register(&spectrogram);
}

void application_dsp_config(uint32_t iteration, uint32_t options)
{
    dsp_iteration = iteration;
    dsp_options = options;
}

void application_dsp_start(void)
{
    if (dsp_active == true)
    {
        return;
    }

    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("DSP started\r\n");
    acoustic_start();

    dsp_active = true;
}

void application_dsp_stop(void)
{
    if (dsp_active == false)
    {
        return;
    }

    acoustic_stop();
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("DSP stopped\r\n");

    dsp_active = false;
}

void application_dsp_step(void)
{
    application_event_t event;
    uint32_t tick_start, tick_end;

    tick_start = xTaskGetTickCount();
    acoustic_step();
    tick_end = xTaskGetTickCount();

    spectrogram.step_duration = tick_end - tick_start;

    if (dsp_options & APP_DSP_OPT_COUNT_ENABLED)
    {
        dsp_iteration--;
        if (dsp_iteration == 0)
        {
            event.type = APP_EVENT_DSP_STOP;
            application_event_send(&event);
        }
    }
    else
    {
        dsp_iteration++;
    }

    application_dsp_print_data();

    if (dsp_options & APP_DSP_OPT_SIGNAL_PROCESSING_ONLY)
    {
        return;
    }

    event.type = APP_EVENT_DSP_PROCESSING_COMPLETE;
    application_event_send(&event);
}

uint8_t* application_dsp_frame_data(void)
{
    return spectrogram_context.spectrogram_quantized;
}

uint32_t application_dsp_frame_energy(void)
{
    return spectrogram_context.frame_energy;
}

bool application_dsp_is_active(void)
{
    return dsp_active;
}

void application_dsp_print_config(void)
{
    float32_t frequency, resolution;

    microphone_sampling_frequency(&frequency, &resolution, WINDOW_SIZE);
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("Active DSP Algorithm: Spectrogram\r\n");
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("Sampling Frequency   : %f Hz\r\n", (double)frequency);
    am_util_stdio_printf("Frequency Resolution : %f Hz\r\n", (double)resolution);
    am_util_stdio_printf("Sample Size          : %d\r\n", spectrogram.sample_size);
    am_util_stdio_printf("Window Size          : %d\r\n", spectrogram_context.window_size);
    am_util_stdio_printf("Overlap Size         : %d\r\n", spectrogram_context.overlap_size);
    am_util_stdio_printf("Spectrogram Dimensions :\r\n");
    am_util_stdio_printf("  Time slices     : %d\r\n", spectrogram_context.timesteps);
    am_util_stdio_printf("  Frequency bins  : %d\r\n", spectrogram_context.magnitude_size);
    am_util_stdio_printf("  Processing Time : %dms\r\n", spectrogram.step_duration);
    am_util_stdio_printf("  Buffer Size     : %d\r\n", spectrogram_context.spectrogram_size);
    am_util_stdio_printf("\r\n");
    am_util_stdio_printf("Frame Energy Inference Threshold : %f\r\n", (double)spectrogram_context.inference_threshold);
    am_util_stdio_printf("\r\n");
}

void application_dsp_print_data(void)
{
    if (spectrogram_context.print_mode == ALGO_SPECTROGRAM_PRINT_MODE_BATCH_BINARY)
    {
        uint32_t bytes_transferred = 0;
        am_hal_uart_transfer_t transfer = {
            .ui32Direction = AM_HAL_UART_WRITE,
            .pui8Data = (uint8_t *)spectrogram_context.spectrogram,
            .ui32NumBytes = SPECTROGRAM_SIZE * sizeof(float32_t),
            .ui32TimeoutMs = AM_HAL_UART_WAIT_FOREVER,
            .pui32BytesTransferred = &bytes_transferred,
        };

        am_util_stdio_printf("\xDE\xAD");
        am_bsp_com_uart_transfer(&transfer);
        am_util_stdio_printf("\xBE\xEF");
    }
    else if (spectrogram_context.print_mode == ALGO_SPECTROGRAM_PRINT_MODE_BATCH_TEXT)
    {
        for (uint32_t t = 0; t < TIMESTEPS; t++)
        {
            for (uint32_t f = 0; f < MAGNITUDE_SIZE; f++)
            {
                am_util_stdio_printf("%0.2f ", (double)spectrogram_context.spectrogram[t*MAGNITUDE_SIZE + f]);
            }
            am_util_stdio_printf("\r\n");
        }
    }
}

void application_dsp_print_mode(algo_acoustic_spectrogram_print_mode_t print_mode)
{
    spectrogram_context.print_mode = print_mode;
}