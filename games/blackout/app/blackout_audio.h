/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#pragma once
#include "fm1.h"
enum blackout_cue { BO_TAP, BO_UNDO, BO_CLEAR };
void blackout_sound(enum blackout_cue cue, unsigned key);
void blackout_audio_reset(void);
FM1_AUDIO_CODE void blackout_audio_render(int32_t *output);
