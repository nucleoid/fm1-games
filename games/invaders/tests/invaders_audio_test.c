/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "invaders_audio.h"
#include "invaders.h"
#include <assert.h>
#include <stdio.h>
static int32_t pcm[FM1_BLOCK_WORDS];
static unsigned block(void)
{
    unsigned energy = 0;
    inv_audio_render(pcm);
    for (unsigned i = 0; i < FM1_BLOCK_WORDS; i += 2) {
        assert(pcm[i] == pcm[i+1]);
        assert(pcm[i] > -3000000 && pcm[i] < 3000000);
        energy |= (unsigned)pcm[i];
    }
    return energy;
}
int main(void)
{
    inv_audio_update(INV_TITLE, 1, 0); inv_audio_reset(); assert(!block());
    inv_audio_update(INV_PLAY, 1, 0); assert(block());
    for (unsigned i = 0; i < 1500; ++i) block();
    inv_audio_update(INV_PAUSE, 1, 0);
    for (unsigned i = 0; i < 10; ++i) block();
    assert(!block());
    for (unsigned effect = 1; effect <= INV_BEGIN; effect <<= 1) {
        inv_audio_update(INV_TITLE, 1, 0); inv_audio_reset();
        inv_audio_update(INV_TITLE, 1, effect); assert(block());
        for (unsigned i = 0; i < 400; ++i) block();
        assert(!block());
    }
    inv_audio_update(INV_PLAY, 1, INV_BEGIN); block();
    inv_audio_update(INV_PAUSE, 1, 0);
    for (unsigned i = 0; i < 300; ++i) block();
    assert(!block()); /* Pausing a fanfare must not schedule more notes. */
    inv_audio_update(INV_PLAY, 1000000, INV_FIRE|INV_HIT|INV_HURT|INV_BOMB|INV_WAVE);
    for (unsigned i = 0; i < 1000; ++i) block();
    puts("PASS: music, all 7 effects, stereo bounds, decay, pause/fanfare silence, high-wave tempo");
    return 0;
}
