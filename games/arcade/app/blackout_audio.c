/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "blackout_audio.h"

/* Publish the pitch and cue together. Only the audio callback owns the voice. */
static volatile uint32_t request;
static uint32_t applied, phase, increment;
static unsigned elapsed, length;

void blackout_sound(enum blackout_cue cue, unsigned key)
{
    request = ((request + 256U) & ~255U) | ((unsigned)cue << 5) | key;
}
void blackout_audio_reset(void)
{
    request = applied = phase = increment = elapsed = length = 0;
}
FM1_AUDIO_CODE void blackout_audio_render(int32_t *output)
{
    uint32_t next = request;
    unsigned cue = (next >> 5) & 3;
    if (next != applied) {
        applied = next;
        elapsed = phase = 0;
        length = cue == BO_CLEAR ? 16384 : 4096;
        unsigned hz = cue == BO_UNDO ? 196 : cue == BO_CLEAR ? 392 : 280 + (next & 31) * 14;
        increment = hz * 97392U; /* 2^32 / 44100 */
    }
    for (unsigned i = 0; i < FM1_BLOCK_FRAMES; ++i) {
        int32_t sample = 0;
        if (elapsed < length) {
            if (cue == BO_CLEAR && (elapsed == 4096 || elapsed == 8192))
                increment += increment >> 2;
            phase += increment;
            int triangle = (int)(phase >> 20);
            if (triangle >= 2048) triangle = 4095 - triangle;
            unsigned envelope = length - elapsed;
            if (elapsed < 128) envelope = elapsed * (length >> 7);
            sample = (triangle - 1024) * (int)envelope / 8;
            ++elapsed;
        }
        output[2*i] = output[2*i+1] = sample;
    }
}
