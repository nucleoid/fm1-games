/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#pragma once
#include "fm1.h"
void extras_sound(unsigned pitch,unsigned duration);
void extras_audio_mode(unsigned game,unsigned playing,unsigned value);
void extras_audio_reset(void);
FM1_AUDIO_CODE void extras_audio_render(int32_t *output);
