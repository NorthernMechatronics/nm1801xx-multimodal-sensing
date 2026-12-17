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
#ifndef _VISUAL_NOTIFICATION_H_
#define _VISUAL_NOTIFICATION_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VISUAL_NOTIFICATION_DSP_START = 0,
    VISUAL_NOTIFICATION_DSP_STOP,
    VISUAL_NOTIFICATION_MOTION_START,
    VISUAL_NOTIFICATION_MOTION_STOP,
    VISUAL_NOTIFICATION_CHARGING,
    VISUAL_NOTIFICATION_CHARGING_COMPLETE,
    VISUAL_NOTIFICATION_NOT_CHARGING,
    VISUAL_NOTIFICATION_SIGNAL_DETECTION_TRIGGER,
    VISUAL_NOTIFICATION_SIGNAL_DETECTION_RECEIVE,
    VISUAL_NOTIFICATION_IDENTIFY_UNICAST,
    VISUAL_NOTIFICATION_MAX,
} visual_notification_event_t;

extern void visual_notification_event_send(visual_notification_event_t event);
extern void visual_notification_duration_set(uint32_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif
