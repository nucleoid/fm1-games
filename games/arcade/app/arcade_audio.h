/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#pragma once
#include "fm1.h"
void arcade_audio_select(unsigned game);
void arcade_audio_reset(void);
FM1_AUDIO_CODE void arcade_audio_render(int32_t *output);
