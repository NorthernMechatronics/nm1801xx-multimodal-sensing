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
#include <am_mcu_apollo.h>
#include <am_util.h>

#include <FreeRTOS.h>
#include <task.h>

#define TF_LITE_STATIC_MEMORY

#include "tensorflow/lite/core/c/common.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include "application.h"
#include "application_ai.h"
#include "application_cfg.h"

#include "acoustic_model.h"

#define INFERENCE_DETECTION_THRESHOLD  (5)
#define INFERENCE_HYSTERESIS_THRESHOLD (1)

static const char *labels[] = {
    "neg",
    "pos",
};

using AcousticOpResolver = tflite::MicroMutableOpResolver<5>;

static constexpr int kTensorArenaSize = 64 * 1024;
alignas(32) static uint8_t tensor_arena[kTensorArenaSize];

static tflite::MicroInterpreter *interpreter = nullptr;
static TfLiteTensor *input_tensor = nullptr;
static TfLiteTensor *output_tensor = nullptr;

static AcousticOpResolver *resolver = nullptr;

alignas(tflite::MicroInterpreter) static uint8_t
    interpreter_buffer[sizeof(tflite::MicroInterpreter)];
alignas(AcousticOpResolver) static uint8_t resolver_buffer[sizeof(AcousticOpResolver)];

static uint32_t frame_energy_threshold;
static uint32_t detection_threshold;
static uint32_t detection_hysteresis;
static uint32_t detection_hysteresis_threshold;

TfLiteStatus RegisterOps(AcousticOpResolver *op_resolver)
{
    TF_LITE_ENSURE_STATUS(op_resolver->AddQuantize());
    TF_LITE_ENSURE_STATUS(op_resolver->AddConv2D());
    TF_LITE_ENSURE_STATUS(op_resolver->AddMaxPool2D());
    TF_LITE_ENSURE_STATUS(op_resolver->AddMean());
    TF_LITE_ENSURE_STATUS(op_resolver->AddFullyConnected());

    return kTfLiteOk;
}

void application_ai_setup(void)
{
    detection_hysteresis = 0;
    detection_hysteresis_threshold = INFERENCE_HYSTERESIS_THRESHOLD;

    const tflite::Model *model = tflite::GetModel(acoustic_tflite);

    am_util_stdio_printf("\n\r");
    am_util_stdio_printf("TFLM model version: %d\n\r", model->version());
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
        am_util_stdio_printf("ERROR: TFLM model schema mismatch.\n\r");
        return;
    }

    resolver = new (resolver_buffer) AcousticOpResolver();
    TfLiteStatus status = RegisterOps(resolver);
    if (status != kTfLiteOk)
    {
        am_util_stdio_printf("ERROR: TFLM ops registration error.\n\r");
        return;
    }

    interpreter = new (interpreter_buffer)
        tflite::MicroInterpreter(model, *resolver, tensor_arena, kTensorArenaSize);

    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk)
    {
        am_util_stdio_printf("ERROR: TFLM memory allocation error, %d\n\r", allocate_status);
        return;
    }

    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);
    am_util_stdio_printf("TFLM model parameters:\n\r");
    am_util_stdio_printf(" input size : %d\n\r", input_tensor->bytes);
    am_util_stdio_printf(" input rows : %d\n\r", input_tensor->dims->data[1]);
    am_util_stdio_printf(" input cols : %d\n\r", input_tensor->dims->data[2]);
    am_util_stdio_printf(" input ch   : %d\n\r", input_tensor->dims->data[3]);
    am_util_stdio_printf(" output size: %d\n\r", output_tensor->bytes);

    uint32_t start = xTaskGetTickCount();
    interpreter->Invoke();
    uint32_t stop = xTaskGetTickCount();
    uint32_t delta = stop - start;

    am_util_stdio_printf("TFLM model initialised successfully. Inference time: %d\n\r", delta);
}

void application_ai_reset(void)
{
    detection_hysteresis = 0;
}

void application_ai_infer(uint8_t *frame_data, uint32_t frame_energy)
{
    int32_t delta = 0;

    application_cfg_load_nonpersist(APP_CFG_ACOUSTIC_FRAME_ENERGY_THRESHOLD, &frame_energy_threshold);
    application_cfg_load_nonpersist(APP_CFG_ACOUSTIC_INFERENCE_DETECTION_THRESHOLD, &detection_threshold);
    application_cfg_load_nonpersist(APP_CFG_ACOUSTIC_INFERENCE_HYSTERESIS_THRESHOLD, &detection_hysteresis_threshold);

    if (frame_energy <= frame_energy_threshold)
    {
        // am_util_stdio_printf("\x1b[2K\r");
        // am_util_stdio_printf("Frame Energy below threshold: %7u                             \r", frame_energy);
        if (detection_hysteresis > 0)
        {
            detection_hysteresis--;
        }
        return;
    }

    memcpy(input_tensor->data.uint8, frame_data, input_tensor->bytes);
    interpreter->Invoke();

    uint8_t *out = tflite::GetTensorData<uint8_t>(output_tensor);

    if (out[1] > out[0])
    {
        delta = out[1] - out[0];
        if (delta < detection_threshold)
        {
            return;
        }

        if (detection_hysteresis < detection_hysteresis_threshold)
        {
            detection_hysteresis++;
        }
    }
    else
    {
        if (detection_hysteresis > 0)
        {
            detection_hysteresis--;
        }
    }

    if (detection_hysteresis >= detection_hysteresis_threshold)
    {
        application_event_t event = {
            .type = APP_EVENT_SIGNAL_DETECTED,
            .payload = (uint8_t *)frame_energy
        };
        application_event_send(&event);
        am_util_stdio_printf("\r\n\r\nSignal Detected: %d, Frame energy: %u, %s: %3u, %s: %3u\r\n\r\n", detection_hysteresis, frame_energy, labels[0], out[0], labels[1], out[1]);
    }
}
