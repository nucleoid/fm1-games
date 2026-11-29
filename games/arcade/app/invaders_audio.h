/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef INVADERS_AUDIO_H
#define INVADERS_AUDIO_H
#include "fm1.h"
/* Single control-task producer; publish counters, never touch audio voices. */
void inv_audio_update(unsigned mode, unsigned wave, unsigned events);
/* Reset only before audio starts or while its interrupt is excluded. */
void inv_audio_reset(void);
/* Fixed-size, allocation-free stereo Q23 generation in the audio ISR. */
FM1_AUDIO_CODE void inv_audio_render(int32_t *output);
#endif
