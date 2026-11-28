/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "invaders_audio.h"
#include "invaders.h"
#define HZ(f) ((uint32_t)(((uint64_t)(f) << 32) / 44100U))
/* ISR lookup tables must remain readable while firmware flash is busy. */
static const uint32_t pitches[12] FM1_AUDIO_DATA = {
    HZ(220), HZ(247), HZ(262), HZ(294), HZ(330), HZ(349),
    HZ(392), HZ(440), HZ(494), HZ(523), HZ(587), HZ(659)
};
/* Original four-bar A-minor arcade loop: pulse lead and triangle bass. */
static const uint8_t melody[32] FM1_AUDIO_DATA = {
    7,4,7,9, 7,4,3,4, 6,3,6,7, 6,3,2,3,
    5,2,5,7, 5,2,0,2, 4,1,4,6, 4,3,1,4
};
static const uint8_t bass[4] FM1_AUDIO_DATA = {0,6,5,4};
struct voice { uint32_t phase, step; int32_t sweep; unsigned level, decay, left, shape; };
static struct voice voices[6];
static volatile uint32_t state, events[7];
static uint32_t seen[7], noise;
static unsigned tick, beat, phrase, phrase_step, last_mode;
void inv_audio_update(unsigned mode, unsigned wave, unsigned flags)
{
    state = (mode & 3U) | ((wave > 32 ? 32 : wave) << 8);
    for (unsigned i = 0; i < 7; ++i) if (flags & (1U << i)) ++events[i];
}
void inv_audio_reset(void)
{
    for (unsigned i = 0; i < 6; ++i) voices[i] = (struct voice){0};
    for (unsigned i = 0; i < 7; ++i) seen[i] = events[i];
    noise = 1; tick = beat = phrase = phrase_step = 0; last_mode = INV_TITLE;
}
static FM1_AUDIO_CODE void tone(unsigned channel, uint32_t step, int32_t sweep,
                               unsigned samples, unsigned volume, unsigned shape)
{
    struct voice *v = &voices[channel];
    v->phase = 0; v->step = step; v->sweep = sweep; v->left = samples;
    v->level = volume << 8; v->decay = v->level / samples + 1; v->shape = shape;
}
FM1_AUDIO_CODE void inv_audio_render(int32_t *output)
{
    unsigned flags = 0, snapshot = state, mode = snapshot & 3U;
    for (unsigned i = 0; i < 7; ++i) {
        uint32_t next = events[i];
        if (next != seen[i]) { seen[i] = next; flags |= 1U << i; }
    }
    if (mode != last_mode) {
        if (mode != INV_PLAY) {
            phrase = 0;
            for (unsigned i = 0; i < 6; ++i) voices[i].decay = (voices[i].level >> 7) + 1;
        }
        if (mode == INV_PLAY && last_mode != INV_PAUSE) tick = beat = 0;
        last_mode = mode;
    }
    if (flags & INV_FIRE) tone(3, HZ(1600), -8000, 7000, 180, 0);
    if (flags & INV_HIT) tone(4, HZ(360), -1500, 7000, 200, 2);
    if (flags & INV_HURT) tone(4, HZ(180), -150, 18000, 260, 2);
    if (flags & INV_BOMB) tone(4, HZ(90), -60, 28000, 300, 2);
    if (flags & (INV_BEGIN | INV_WAVE | INV_LOST)) {
        phrase = flags & INV_LOST ? 2 : 1; phrase_step = 0;
    }
    for (unsigned frame = 0; frame < FM1_BLOCK_FRAMES; ++frame) {
        if (mode == INV_PLAY && !tick) {
            tone(0, pitches[melody[beat & 31]], 0, 4900, 65, 0);
            if (!(beat & 1)) tone(1, pitches[bass[(beat >> 3) & 3]] >> 1, 0, 8500, 110, 1);
            tone(2, HZ(75), -150, beat & 1 ? 1600 : 3200, beat & 1 ? 45 : 85, beat & 1 ? 2 : 1);
            ++beat;
            unsigned wave = snapshot >> 8;
            tick = 5512 - wave * 45; /* Slightly faster on later waves. */
        }
        if (mode == INV_PLAY && tick) --tick;
        if (phrase && !voices[5].left) {
            unsigned note = phrase == 2 ? 7 - phrase_step * 2 : 4 + phrase_step * 2;
            tone(5, pitches[note], 0, 6000, 170, 1);
            if (++phrase_step == 4) phrase = 0;
        }
        noise = (noise >> 1) ^ ((0U - (noise & 1U)) & 0xd0000001U);
        int32_t sample = 0;
        for (unsigned i = 0; i < 6; ++i) {
            struct voice *v = &voices[i];
            if (!v->left) continue;
            v->phase += v->step;
            /* Clamp downward sweeps before unsigned frequency underflow. */
            int32_t next = (int32_t)v->step + v->sweep;
            v->step = next > (int32_t)HZ(30) ? (uint32_t)next : HZ(30);
            int32_t value;
            if (v->shape == 2) value = noise & 1 ? 2047 : -2048;
            else if (!v->shape) value = v->phase < 0x40000000U ? 2047 : -2048;
            else {
                unsigned phase = v->phase >> 19;
                value = phase < 4096 ? (int32_t)phase - 2048 : 6143 - (int32_t)phase;
            }
            sample += (value * (int32_t)v->level) >> 8;
            v->level = v->level > v->decay ? v->level - v->decay : 0;
            --v->left;
        }
        output[frame * 2] = output[frame * 2 + 1] = sample;
    }
}
