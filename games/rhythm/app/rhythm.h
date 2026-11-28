/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef FM1_RHYTHM_H
#define FM1_RHYTHM_H
#include <stdint.h>
enum { RH_TITLE, RH_PLAY, RH_PAUSE, RH_RESULTS };
enum { RH_NONE, RH_PERFECT, RH_GREAT, RH_GOOD, RH_MISS, RH_EMPTY };
enum { RH_SONGS = 4, RH_STEPS = 256, RH_INTRO = 8, RH_RATE = 44100,
       RH_WINDOW = 6174, RH_PERFECT_WINDOW = 1984, RH_GREAT_WINDOW = 3969,
       RH_SCROLL = 66150 };
struct rh_song { const char *title; unsigned bpm; };
extern const struct rh_song rh_songs[RH_SONGS];
struct rh_game {
    unsigned mode, hard, score, best, combo, max_combo, perfect, great, good, miss, stray;
    unsigned total, judgement, last_lane, feedback_until, position;
    int offset_ms;
    unsigned song;
    uint8_t judged[RH_STEPS];
    unsigned records[RH_SONGS][2];
};
static inline unsigned rh_due(unsigned song, unsigned step) { return (step + RH_INTRO) * 1323000U / rh_songs[song].bpm; }
static inline unsigned rh_end(unsigned song) { return rh_due(song,RH_STEPS) + RH_RATE; }
unsigned rh_chart(unsigned song, unsigned step, unsigned hard);
void rh_select(struct rh_game *g, unsigned song);
void rh_init(struct rh_game *g);
void rh_start(struct rh_game *g);
void rh_update(struct rh_game *g, unsigned samples, unsigned pressed);
unsigned rh_accuracy(const struct rh_game *g); /* tenths of one percent */
#endif
