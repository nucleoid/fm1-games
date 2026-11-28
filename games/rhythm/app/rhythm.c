/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "rhythm.h"
#include <string.h>
unsigned rh_chart(unsigned song, unsigned step, unsigned hard)
{
    /* Authored eight-beat phrases; variations follow the song's four sections. */
    static const uint8_t patterns[RH_SONGS][4][16] = {{
        {1,0,2,0,4,0,8,4, 2,0,1,0,4,2,8,0},
        {1,2,4,0,8,4,2,0, 1,0,4,8,2,0,4,8},
        {8,0,4,2,1,0,2,4, 8,4,2,0,1,2,4,0},
        {1,0,4,2,8,0,2,4, 1,4,2,0,8,4,2,8}
    },{
        {1,0,4,0,2,0,8,0, 1,2,4,0,8,0,2,0},
        {4,0,1,0,8,0,2,4, 1,0,2,0,8,4,2,0},
        {8,0,2,0,4,0,1,2, 4,0,8,0,2,4,1,0},
        {2,0,8,0,1,4,2,0, 4,0,1,0,8,0,4,2}
    },{
        {1,2,4,8,4,2,1,0, 8,4,2,1,2,4,8,0},
        {2,4,8,0,1,2,4,0, 8,4,2,0,1,2,8,4},
        {4,2,1,0,8,4,2,0, 1,2,4,8,1,4,2,0},
        {8,4,1,2,4,8,2,0, 1,4,8,2,4,1,8,0}
    },{
        {1,0,8,4,2,0,4,8, 1,2,8,0,4,2,1,8},
        {4,8,2,0,1,2,4,8, 2,1,8,4,1,0,2,4},
        {8,2,4,1,2,4,8,0, 1,8,2,4,8,1,4,2},
        {2,4,1,8,4,2,8,1, 4,0,2,8,1,4,2,8}
    }};
    if (step >= RH_STEPS) return 0;
    unsigned mask = patterns[song][(step / 32) & 3][step & 15];
    if (!hard && (step & 1) && (step & 15) != 15) return 0;
    if (hard && (step & 31) == 24) mask = 9;
    if (hard && (step & 31) == 28) mask = 6;
    return mask;
}
void rh_init(struct rh_game *g) { memset(g, 0, sizeof *g); }
void rh_select(struct rh_game *g, unsigned song)
{
    g->song = song % RH_SONGS; g->best = g->records[g->song][g->hard];
    g->score = g->combo = g->position = 0;
}
void rh_start(struct rh_game *g)
{
    unsigned song = g->song, hard = g->hard, records[RH_SONGS][2];
    memcpy(records,g->records,sizeof records);
    int offset = g->offset_ms;
    rh_init(g); memcpy(g->records,records,sizeof records);
    g->song = song; g->best = records[song][hard]; g->hard = hard; g->offset_ms = offset; g->mode = RH_PLAY;
    for (unsigned i = 0; i < RH_STEPS; ++i)
        for (unsigned lane = 0; lane < 4; ++lane) g->total += (rh_chart(song,i,hard) >> lane) & 1;
}
static void feedback(struct rh_game *g, unsigned judgement, unsigned lane, unsigned samples)
{
    g->judgement = judgement; g->last_lane = lane; g->feedback_until = samples + 13230;
}
void rh_update(struct rh_game *g, unsigned samples, unsigned pressed)
{
    if (g->mode != RH_PLAY) return;
    g->position = samples;
    int adjusted = (int)samples - g->offset_ms * 441 / 10;
    for (unsigned step = 0; step < RH_STEPS; ++step) {
        unsigned pending = rh_chart(g->song,step,g->hard) & ~g->judged[step];
        if (pending && adjusted > (int)rh_due(g->song,step) + RH_WINDOW) {
            for (unsigned lane = 0; lane < 4; ++lane) if (pending & (1U << lane)) {
                ++g->miss; g->combo = 0; feedback(g, RH_MISS, lane, samples);
            }
            g->judged[step] |= (uint8_t)pending;
        }
    }
    for (unsigned lane = 0; lane < 4; ++lane) if (pressed & (1U << lane)) {
        unsigned best = RH_WINDOW + 1, selected = RH_STEPS;
        for (unsigned step = 0; step < RH_STEPS; ++step) {
            if (!(rh_chart(g->song,step,g->hard) & ~g->judged[step] & (1U << lane))) continue;
            int delta = adjusted - (int)rh_due(g->song,step);
            unsigned distance = (unsigned)(delta < 0 ? -delta : delta);
            if (distance < best) { best = distance; selected = step; }
        }
        if (selected == RH_STEPS) {
            /* Ignore count-in taps; extra presses during the song cost points. */
            if (adjusted + RH_WINDOW >= (int)rh_due(g->song,0)) {
                ++g->stray; g->combo = 0; g->score = g->score > 100 ? g->score - 100 : 0;
                feedback(g, RH_EMPTY, lane, samples);
            }
            continue;
        }
        g->judged[selected] |= (uint8_t)(1U << lane);
        unsigned judgement;
        if (best <= RH_PERFECT_WINDOW) { judgement = RH_PERFECT; ++g->perfect; g->score += 1000; }
        else if (best <= RH_GREAT_WINDOW) { judgement = RH_GREAT; ++g->great; g->score += 700; }
        else { judgement = RH_GOOD; ++g->good; g->score += 400; }
        if (++g->combo > g->max_combo) g->max_combo = g->combo;
        feedback(g, judgement, lane, samples);
    }
    if (samples >= rh_end(g->song)) {
        g->mode = RH_RESULTS;
        if (g->score > g->best) g->best = g->score;
        g->records[g->song][g->hard] = g->best;
    }
}
unsigned rh_accuracy(const struct rh_game *g)
{
    unsigned denominator = g->total * 10 + g->stray;
    return denominator ? (g->perfect * 10000 + g->great * 7000 + g->good * 4000) / denominator : 0;
}
