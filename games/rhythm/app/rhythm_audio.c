/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "rhythm_audio.h"
#include "rhythm.h"
#define HZ(f) ((uint32_t)(((uint64_t)(f) << 32) / RH_RATE))
/* NEON CURRENT: original 128 BPM electro track, 32 bars + four-beat count-in.
 * All event times are integer sample positions shared with the note chart. */
static const uint32_t notes[16] FM1_AUDIO_DATA = {
    HZ(147),HZ(165),HZ(175),HZ(196),HZ(220),HZ(233),HZ(262),HZ(294),
    HZ(330),HZ(349),HZ(392),HZ(440),HZ(466),HZ(523),HZ(587),HZ(659)
};
static const uint8_t lead[4][16] FM1_AUDIO_DATA = {
    {7,0,10,0,11,10,8,7, 10,0,7,0,6,7,8,10},
    {5,0,9,0,11,9,6,5, 9,0,5,0,6,9,11,13},
    {6,0,10,0,13,10,8,6, 10,0,8,0,7,8,10,13},
    {4,0,8,0,11,8,7,4, 8,0,7,0,6,7,8,11}
};
static const uint8_t roots[4] FM1_AUDIO_DATA = {0,5,6,4};
struct voice { unsigned phase, step, left, level, decay, shape; int sweep; };
static struct voice voices[7];
static volatile uint32_t command, position, applied_epoch, feedback_counter, feedback_kind;
static unsigned local_epoch, last_feedback, noise, next_step, step_index;
void rh_audio_command(unsigned running, unsigned epoch) { command = (epoch << 1) | !!running; }
unsigned rh_audio_position(unsigned epoch) { return applied_epoch == epoch ? position : 0; }
void rh_audio_feedback(unsigned judgement) { feedback_kind = judgement; ++feedback_counter; }
void rh_audio_reset(void)
{
    for (unsigned i = 0; i < 7; ++i) voices[i] = (struct voice){0};
    noise = 1; position = 0; applied_epoch = local_epoch = 0;
    next_step = step_index = 0; last_feedback = feedback_counter;
}
static FM1_AUDIO_CODE void tone(unsigned channel, unsigned frequency, unsigned length,
                                unsigned volume, unsigned shape, int sweep)
{
    struct voice *v = &voices[channel];
    v->phase = 0; v->step = frequency; v->left = length; v->level = volume << 8;
    v->decay = v->level / length + 1; v->shape = shape; v->sweep = sweep;
}
static FM1_AUDIO_CODE void music(unsigned step)
{
    if (step < RH_INTRO) {
        if (!(step & 1)) tone(6, step == 6 ? HZ(1320) : HZ(880), 2500, 110, 1, 0);
        return;
    }
    step -= RH_INTRO;
    if (step >= RH_STEPS) return;
    unsigned section = (step >> 5) & 3, bar = step & 15;
    /* Four-on-the-floor kick; offbeat hat; snare on beats two and four. */
    if (!(step & 1)) tone(0, HZ(120), 6500, 190, 0, -1600);
    if ((step & 7) == 2 || (step & 7) == 6) tone(1, HZ(180), 3600, 100, 2, 0);
    tone(2, HZ(1000), step & 1 ? 2600 : 1300, step & 1 ? 30 : 16, 2, 0);
    if (step & 1) tone(3, notes[roots[section]] >> 1, 7800, 130, 3, 0);
    unsigned note = lead[section][bar];
    if (note) tone(4, notes[note], 7500, 78, 1, 0);
    /* A second arpeggio opens up in the latter half of the track. */
    if (step >= 128 && (step & 1)) tone(5, notes[lead[section][bar ^ 1] ? lead[section][bar ^ 1] : 7] << 1, 3500, 26, 0, 0);
}
FM1_AUDIO_CODE void rh_audio_render(int32_t *output)
{
    unsigned request = command, epoch = request >> 1, running = request & 1;
    if (epoch != local_epoch) {
        for (unsigned i = 0; i < 7; ++i) voices[i] = (struct voice){0};
        position = 0; next_step = step_index = 0; noise = 1;
        local_epoch = epoch; applied_epoch = epoch; last_feedback = feedback_counter;
    }
    unsigned feedback = feedback_counter;
    if (feedback != last_feedback) {
        last_feedback = feedback;
        if (running) tone(6, feedback_kind <= RH_GOOD ? HZ(1760) : HZ(110), 1600, 65, 0, 0);
    }
    unsigned sample_position = position;
    for (unsigned frame = 0; frame < FM1_BLOCK_FRAMES; ++frame) {
        if (running && sample_position < RH_END && sample_position >= next_step) {
            music(step_index++); next_step = (step_index * 661500U) >> 6;
        }
        noise = (noise >> 1) ^ ((0U - (noise & 1U)) & 0xd0000001U);
        int32_t sample = 0;
        for (unsigned i = 0; i < 7; ++i) {
            struct voice *v = &voices[i];
            if (!v->left) continue;
            v->phase += v->step;
            int next = (int)v->step + v->sweep;
            v->step = next > (int)HZ(35) ? (unsigned)next : HZ(35);
            int value;
            if (v->shape == 2) value = noise & 1 ? 2047 : -2048;
            else if (v->shape == 1) value = v->phase < 0x40000000U ? 2047 : -2048;
            else if (v->shape == 3) value = (int)(v->phase >> 20) - 2048;
            else { unsigned p = v->phase >> 19; value = p < 4096 ? (int)p - 2048 : 6143 - (int)p; }
            sample += (value * (int)v->level) >> 8;
            unsigned decay = !running || sample_position >= RH_END ? (v->level >> 5) + 1 : v->decay;
            v->level = v->level > decay ? v->level - decay : 0; --v->left;
        }
        output[frame * 2] = output[frame * 2 + 1] = sample;
        if (running && sample_position < RH_END) ++sample_position;
    }
    position = sample_position;
}
