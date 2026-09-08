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
#include <stdint.h>

#include <am_mcu_apollo.h>
#include <am_util.h>
#include "am_bsp.h"

#include "microphone.h"

#if defined(AM_PART_APOLLO510)

#define CLOCK_SOURCE        (HFRC)
    #define HFRC            (0)
    #define PLL             (1)
    #define HF2ADJ          (2)

#define MICROPHONE_PIN_PDMDATA (51)
#define MICROPHONE_PIN_PDMCLK  (50)
#define MICROPHONE_PIN_PDMSEL  (17)

#define FIFO_THRESHOLD_CNT  (16)

static am_hal_pdm_config_t microphone_pdm_config = {
    //
    // Example setting:
    //  1.536 MHz PDM CLK OUT:
    //      PDM_CLK_OUT = ePDMClkSpeed / (eClkDivider + 1) / (ePDMAClkOutDivder + 1)
    //  16 kHz 24bit Sampling:
    //      DecimationRate = 48
    //      SAMPLEING_FREQ = PDM_CLK_OUT / (ui32DecimationRate * 2)
    //
    #if (CLOCK_SOURCE == HFRC)
    .eClkDivider         = AM_HAL_PDM_MCLKDIV_3,
    .ePDMAClkOutDivder   = AM_HAL_PDM_PDMA_CLKO_DIV15,
    .ePDMClkSpeed        = AM_HAL_PDM_CLK_HFRC_24MHZ,
    #elif (CLOCK_SOURCE == PLL)
    .eClkDivider         = AM_HAL_PDM_MCLKDIV_1,
    .ePDMAClkOutDivder   = AM_HAL_PDM_PDMA_CLKO_DIV3,
    .ePDMClkSpeed        = AM_HAL_PDM_CLK_PLL,
    #elif (CLOCK_SOURCE == HF2ADJ)
    .eClkDivider         = AM_HAL_PDM_MCLKDIV_1,
    .ePDMAClkOutDivder   = AM_HAL_PDM_PDMA_CLKO_DIV7,
    .ePDMClkSpeed        = AM_HAL_PDM_CLK_HFRC2_31MHZ,
    #endif
    .ui32DecimationRate  = 32,
    .eLeftGain           = AM_HAL_PDM_GAIN_0DB,
    .eRightGain          = AM_HAL_PDM_GAIN_0DB,
    .eStepSize           = AM_HAL_PDM_GAIN_STEP_0_13DB,
    .bHighPassEnable     = AM_HAL_PDM_HIGH_PASS_DISABLE,
    .ui32HighPassCutoff  = 0xB,
    .bDataPacking        = 1,
    .ePCMChannels        = AM_HAL_PDM_CHANNEL_RIGHT,
    .bPDMSampleDelay     = AM_HAL_PDM_CLKOUT_PHSDLY_NONE,
    .ui32GainChangeDelay = AM_HAL_PDM_CLKOUT_DELAY_NONE,
    .bSoftMute           = 0,
    .bLRSwap             = 0,

};

static void *microphone_pdm_handle;
static microphone_callback_t microphone_callback = NULL;
static am_hal_pdm_transfer_t transfer;

void microphone_init(void)
{
    am_hal_clkmgr_clock_config(AM_HAL_CLKMGR_CLK_ID_HFRC, AM_HAL_CLKMGR_HFRC_FREQ_ADJ_48MHZ, NULL);

    am_hal_pdm_initialize(0, &microphone_pdm_handle);
    am_hal_pdm_power_control(microphone_pdm_handle, AM_HAL_PDM_POWER_ON, false);
    am_hal_pdm_configure(microphone_pdm_handle, &microphone_pdm_config);
    am_hal_pdm_fifo_threshold_setup(microphone_pdm_handle, FIFO_THRESHOLD_CNT);
    am_hal_pdm_enable(microphone_pdm_handle);

    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMDATA, g_AM_BSP_GPIO_PDM0_DATA_CB);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMCLK, g_AM_BSP_GPIO_PDM0_CLK_CB);

    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMSEL, am_hal_gpio_pincfg_output);
    am_hal_gpio_state_write(MICROPHONE_PIN_PDMSEL, AM_HAL_GPIO_OUTPUT_CLEAR);

    am_hal_pdm_interrupt_enable(microphone_pdm_handle,
        AM_HAL_PDM_INT_DERR
      | AM_HAL_PDM_INT_DCMP
    );

    NVIC_EnableIRQ(PDM0_IRQn);
}

void microphone_deinit(void)
{
    am_hal_pdm_dma_stop(microphone_pdm_handle);

    am_hal_pdm_interrupt_disable(microphone_pdm_handle,
        AM_HAL_PDM_INT_DERR
      | AM_HAL_PDM_INT_DCMP
    );

    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMSEL, am_hal_gpio_pincfg_disabled);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMCLK, am_hal_gpio_pincfg_disabled);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMDATA, am_hal_gpio_pincfg_disabled);

    am_hal_pdm_disable(microphone_pdm_handle);
    am_hal_pdm_power_control(microphone_pdm_handle, AM_HAL_PDM_POWER_OFF, false);
    am_hal_pdm_deinitialize(microphone_pdm_handle);
}

void microphone_sampling_frequency(float *frequency, float *resolution, uint32_t fft_size)
{
    uint32_t ui32PDMClk;
    uint32_t ui32MClkDiv;
    uint32_t ui32DivClkQ;

    //
    // Read the config structure to figure out what our internal clock is set
    // to.
    //

    switch (microphone_pdm_config.eClkDivider)
    {
        case AM_HAL_PDM_MCLKDIV_3: ui32MClkDiv = 3; break;
        case AM_HAL_PDM_MCLKDIV_2: ui32MClkDiv = 2; break;
        case AM_HAL_PDM_MCLKDIV_1: ui32MClkDiv = 1; break;

        default:
            ui32MClkDiv = 0;
    }

    switch (microphone_pdm_config.ePDMAClkOutDivder)
    {
        case AM_HAL_PDM_PDMA_CLKO_DIV1:  ui32DivClkQ =  1; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV2:  ui32DivClkQ =  2; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV3:  ui32DivClkQ =  3; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV4:  ui32DivClkQ =  4; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV5:  ui32DivClkQ =  5; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV6:  ui32DivClkQ =  6; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV7:  ui32DivClkQ =  7; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV8:  ui32DivClkQ =  8; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV9:  ui32DivClkQ =  9; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV10: ui32DivClkQ = 10; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV11: ui32DivClkQ = 11; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV12: ui32DivClkQ = 12; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV13: ui32DivClkQ = 13; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV14: ui32DivClkQ = 14; break;
        case AM_HAL_PDM_PDMA_CLKO_DIV15: ui32DivClkQ = 15; break;
        default:                         ui32DivClkQ =  1; break;
    }

    switch (microphone_pdm_config.ePDMClkSpeed)
    {
        case AM_HAL_PDM_CLK_HFXTAL:      ui32PDMClk = 32000000; break;
        case AM_HAL_PDM_CLK_HFRC_24MHZ:  ui32PDMClk = 24000000; break;
        // Since HF2ADJ was enabled, HFRC2_31MHZ frequency changed.
        case AM_HAL_PDM_CLK_HFRC2_31MHZ: ui32PDMClk = 24576000; break;
        case AM_HAL_PDM_CLK_PLL:         ui32PDMClk = 12288000; break;
        default:                         ui32PDMClk = 24000000; break;
    }

    //
    // Record the effective sample frequency. We'll need it later to print the
    // loudest frequency from the sample.
    //
    *frequency = (ui32PDMClk /
                        ((ui32MClkDiv + 1.0f) * (ui32DivClkQ + 1.0f) * 2.0f * microphone_pdm_config.ui32DecimationRate));

    *resolution = (*frequency) / (float)fft_size;
}

void microphone_sample_start(uint32_t *buffer, uint32_t sample_number)
{
    uint32_t end_address = (uint32_t)buffer + (sample_number * sizeof(float32_t));
    transfer.ui32TargetAddr = (uint32_t)buffer,
    transfer.ui32TargetAddrReverse = end_address,
    transfer.ui32TotalCount = (sample_number << 1),

    am_hal_pdm_fifo_flush(microphone_pdm_handle);
    am_hal_pdm_dma_start(microphone_pdm_handle, &transfer);
}

void microphone_callback_register(microphone_callback_t callback)
{
    microphone_callback = callback;
}

uint32_t *microphone_get_buffer()
{
    return (uint32_t *)am_hal_pdm_dma_get_buffer(microphone_pdm_handle);
}

void am_pdm0_isr(void)
{
    uint32_t ui32Status;

    //
    // Read the interrupt status.
    //
    am_hal_pdm_interrupt_status_get(microphone_pdm_handle, &ui32Status, true);
    am_hal_pdm_interrupt_clear(microphone_pdm_handle, ui32Status);
    am_hal_pdm_interrupt_service(microphone_pdm_handle, ui32Status, &transfer);
    if (ui32Status & AM_HAL_PDM_INT_DCMP)
    {
        if (microphone_callback)
        {
            microphone_callback();
        }
    }

    if (ui32Status & AM_HAL_PDM_INT_OVF)
    {
        am_hal_pdm_fifo_flush(microphone_pdm_handle);
    }
}

#else
#define MICROPHONE_PIN_PDMDATA AM_BSP_GPIO_MIC_DATA
#define MICROPHONE_PIN_PDMCLK  AM_BSP_GPIO_MIC_CLK
#define MICROPHONE_PIN_PDMSEL  AM_BSP_GPIO_MIC_SEL

static am_hal_pdm_config_t microphone_pdm_config = {
    .eClkDivider = AM_HAL_PDM_MCLKDIV_2,
    .eLeftGain = AM_HAL_PDM_GAIN_0DB,
    .eRightGain = AM_HAL_PDM_GAIN_0DB,
    .ui32DecimationRate = 32,
    .bHighPassEnable = 0,
    .ui32HighPassCutoff = 0xB,
    .ePDMClkSpeed = AM_HAL_PDM_CLK_750KHZ,
    .bInvertI2SBCLK = 0,
    .ePDMClkSource = AM_HAL_PDM_INTERNAL_CLK,
    .bPDMSampleDelay = 0,
    .bDataPacking = 1,
    .ePCMChannels = AM_HAL_PDM_CHANNEL_RIGHT,
    .ui32GainChangeDelay = 1,
    .bI2SEnable = 0,
    .bSoftMute = 0,
    .bLRSwap = 0,
};

static void *microphone_pdm_handle;
static microphone_callback_t microphone_callback = NULL;

void microphone_init(void)
{
    am_hal_gpio_pinconfig(AM_BSP_GPIO_nMIC_EN, g_AM_BSP_GPIO_nMIC_EN);
    am_hal_gpio_state_write(AM_BSP_GPIO_nMIC_EN, AM_HAL_GPIO_OUTPUT_CLEAR);

    am_hal_pdm_initialize(0, &microphone_pdm_handle);
    am_hal_pdm_power_control(microphone_pdm_handle, AM_HAL_PDM_POWER_ON, false);
    am_hal_pdm_configure(microphone_pdm_handle, &microphone_pdm_config);
    am_hal_pdm_enable(microphone_pdm_handle);

    am_hal_gpio_pincfg_t pin_config = { 0 };

    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMDATA, g_AM_BSP_GPIO_MIC_DATA);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMCLK, g_AM_BSP_GPIO_MIC_CLK);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMSEL, g_AM_HAL_GPIO_OUTPUT);
    am_hal_gpio_state_write(MICROPHONE_PIN_PDMSEL, AM_HAL_GPIO_OUTPUT_CLEAR);

    am_hal_pdm_interrupt_enable(microphone_pdm_handle,
        AM_HAL_PDM_INT_DERR
      | AM_HAL_PDM_INT_DCMP
      | AM_HAL_PDM_INT_UNDFL
      | AM_HAL_PDM_INT_OVF
    );

    NVIC_EnableIRQ(PDM_IRQn);
}

void microphone_deinit(void)
{
    am_hal_pdm_interrupt_disable(microphone_pdm_handle,
        AM_HAL_PDM_INT_DERR
      | AM_HAL_PDM_INT_DCMP
      | AM_HAL_PDM_INT_UNDFL
      | AM_HAL_PDM_INT_OVF
    );

    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMSEL, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMCLK, g_AM_HAL_GPIO_DISABLE);
    am_hal_gpio_pinconfig(MICROPHONE_PIN_PDMDATA, g_AM_HAL_GPIO_DISABLE);

    am_hal_pdm_disable(microphone_pdm_handle);
    am_hal_pdm_power_control(microphone_pdm_handle, AM_HAL_PDM_POWER_OFF, false);
    am_hal_pdm_deinitialize(microphone_pdm_handle);

    am_hal_gpio_state_write(AM_BSP_GPIO_nMIC_EN, AM_HAL_GPIO_OUTPUT_SET);
}

void microphone_sampling_frequency(float *frequency, float *resolution, uint32_t fft_size)
{
    uint32_t ui32PDMClk;
    uint32_t ui32MClkDiv;

    //
    // Read the config structure to figure out what our internal clock is set
    // to.
    //
    switch (microphone_pdm_config.eClkDivider)
    {
        case AM_HAL_PDM_MCLKDIV_4: ui32MClkDiv = 4; break;
        case AM_HAL_PDM_MCLKDIV_3: ui32MClkDiv = 3; break;
        case AM_HAL_PDM_MCLKDIV_2: ui32MClkDiv = 2; break;
        case AM_HAL_PDM_MCLKDIV_1: ui32MClkDiv = 1; break;

        default:
            ui32MClkDiv = 0;
    }

    switch (microphone_pdm_config.ePDMClkSpeed)
    {
        case AM_HAL_PDM_CLK_12MHZ:  ui32PDMClk = 12000000; break;
        case AM_HAL_PDM_CLK_6MHZ:   ui32PDMClk =  6000000; break;
        case AM_HAL_PDM_CLK_3MHZ:   ui32PDMClk =  3000000; break;
        case AM_HAL_PDM_CLK_1_5MHZ: ui32PDMClk =  1500000; break;
        case AM_HAL_PDM_CLK_750KHZ: ui32PDMClk =   750000; break;
        case AM_HAL_PDM_CLK_375KHZ: ui32PDMClk =   375000; break;
        case AM_HAL_PDM_CLK_187KHZ: ui32PDMClk =   187000; break;

        default:
            ui32PDMClk = 0;
    }

    //
    // Record the effective sample frequency. We'll need it later to print the
    // loudest frequency from the sample.
    //
    *frequency = (ui32PDMClk /
                        (ui32MClkDiv * 2.0f * microphone_pdm_config.ui32DecimationRate));

    *resolution = (*frequency) / (float)fft_size;
}

void microphone_sample_start(uint32_t *buffer, uint32_t sample_number)
{
    am_hal_pdm_transfer_t transfer = {
        .ui32TargetAddr = (uint32_t)buffer,
        .ui32TotalCount = (sample_number << 1),
    };

    am_hal_pdm_fifo_flush(microphone_pdm_handle);
    am_hal_pdm_dma_start(microphone_pdm_handle, &transfer);
}

void microphone_callback_register(microphone_callback_t callback)
{
    microphone_callback = callback;
}

void am_pdm0_isr(void)
{
    uint32_t ui32Status;

    //
    // Read the interrupt status.
    //
    am_hal_pdm_interrupt_status_get(microphone_pdm_handle, &ui32Status, true);
    am_hal_pdm_interrupt_clear(microphone_pdm_handle, ui32Status);

    if (ui32Status & AM_HAL_PDM_INT_DCMP)
    {
        if (microphone_callback)
        {
            microphone_callback();
        }
    }
}

uint32_t *microphone_get_buffer()
{
    return 0;
}

#endif
