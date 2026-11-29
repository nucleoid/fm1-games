/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef FM1_RHYTHM_AUDIO_H
#define FM1_RHYTHM_AUDIO_H
#include "fm1.h"
void rh_audio_command(unsigned running, unsigned epoch, unsigned song);
unsigned rh_audio_position(unsigned epoch);
void rh_audio_feedback(unsigned judgement);
void rh_audio_reset(void); /* Before start or while audio ISR is excluded. */
FM1_AUDIO_CODE void rh_audio_render(int32_t *output);
#endif
