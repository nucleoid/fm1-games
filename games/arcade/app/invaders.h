/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#ifndef FM1_INVADERS_H
#define FM1_INVADERS_H
#include <stdint.h>
enum { INV_TITLE, INV_PLAY, INV_PAUSE, INV_OVER };
enum { INV_FIRE = 1, INV_HIT = 2, INV_HURT = 4, INV_BOMB = 8,
       INV_WAVE = 16, INV_LOST = 32, INV_BEGIN = 64 };
struct inv_shot { int x, y, active; };
struct inv_game {
    unsigned mode, score, best, wave, lives, bomb, frame, cooldown, immunity, events;
    int player, fleet_x, fleet_y, direction;
    uint32_t aliens, random;
    uint8_t shields[3][12];
    struct inv_shot shots[4], enemy[5];
};
void inv_init(struct inv_game *g);
/* One fixed 20 ms step. movement -1/0/+1, action inputs edge-triggered. */
void inv_step(struct inv_game *g, int movement, int encoder, int fire, int start, int bomb);
#endif
