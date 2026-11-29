/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "arcade_audio.h"
#include "invaders_audio.h"
#include "rhythm_audio.h"
#include "blackout_audio.h"
#include "extras_audio.h"
static volatile unsigned audio_game;
void arcade_audio_select(unsigned game) { audio_game = game; }
void arcade_audio_reset(void)
{
    audio_game = 0;
    inv_audio_reset();
    rh_audio_reset();
    blackout_audio_reset();
    extras_audio_reset();
}
FM1_AUDIO_CODE void arcade_audio_render(int32_t *output)
{
    switch (audio_game) {
    case 1: inv_audio_render(output); break;
    case 2: rh_audio_render(output); break;
    case 3: blackout_audio_render(output); break;
    case 4: case 5: case 6: case 7: case 8: extras_audio_render(output); break;
    default:
        /* Keep clearing in SRAM rather than emitting a flash-resident memset. */
        for (unsigned i = 0; i < FM1_BLOCK_WORDS; ++i) ((volatile int32_t *)output)[i] = 0;
        break;
    }
}
