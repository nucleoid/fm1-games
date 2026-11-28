/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "invaders.h"
#include <string.h>
static void wave(struct inv_game *g)
{
    g->aliens = 0xffffffU; g->fleet_x = 25; g->fleet_y = 39; g->direction = 1;
    g->bomb = 1; g->frame = 0;
    memset(g->shots, 0, sizeof g->shots); memset(g->enemy, 0, sizeof g->enemy);
    memset(g->shields, 7, sizeof g->shields);
}
void inv_init(struct inv_game *g)
{
    memset(g, 0, sizeof *g); g->random = 791; g->player = 120;
    g->lives = 3; g->wave = 1; wave(g);
}
static int shield(struct inv_game *g, int x, int y)
{
    if (y < 174 || y >= 186) return 0;
    for (unsigned b = 0; b < 3; ++b) {
        int col = (x - (30 + (int)b * 76)) / 3;
        if (x < 30 + (int)b * 76 || col >= 12) continue;
        unsigned row = (unsigned)(y - 174) / 4;
        if (g->shields[b][col] & (1U << row)) {
            g->shields[b][col] &= (uint8_t)~(1U << row); return 1;
        }
    }
    return 0;
}
void inv_step(struct inv_game *g, int movement, int encoder, int fire, int start, int bomb)
{
    g->events = 0;
    if (start) {
        if (g->mode == INV_TITLE) { g->mode = INV_PLAY; g->events = INV_BEGIN; }
        else if (g->mode == INV_OVER) {
            unsigned best = g->best; inv_init(g); g->best = best; g->mode = INV_PLAY; g->events = INV_BEGIN;
        } else g->mode = g->mode == INV_PAUSE ? INV_PLAY : INV_PAUSE;
        return;
    }
    if (g->mode != INV_PLAY) return;
    ++g->frame;
    g->player += movement * 3 + encoder * 4;
    if (g->player < 10) g->player = 10;
    if (g->player > 229) g->player = 229;
    if (g->immunity) --g->immunity;
    if (g->cooldown) --g->cooldown;
    if (fire && !g->cooldown) for (unsigned i = 0; i < 4; ++i) if (!g->shots[i].active) {
        g->shots[i] = (struct inv_shot){g->player, 199, 1}; g->cooldown = 10; g->events |= INV_FIRE; break;
    }
    if (bomb && g->bomb) {
        g->events |= INV_BOMB;
        g->bomb = 0; memset(g->enemy, 0, sizeof g->enemy);
        /* Remove the lowest surviving row. */
        for (int row = 3; row >= 0; --row) {
            uint32_t mask = 63U << (row * 6);
            if (!(g->aliens & mask)) continue;
            for (unsigned i = 0; i < 24; ++i) if (g->aliens & mask & (1U << i)) g->score += 10;
            g->aliens &= ~mask; break;
        }
    }
    unsigned alive = 0;
    for (unsigned i = 0; i < 24; ++i) alive += (g->aliens >> i) & 1U;
    unsigned pace = 5 + alive / 3;
    if (pace > g->wave) pace -= g->wave; else pace = 2;
    if (!(g->frame % pace)) {
        int edge = 0;
        for (unsigned i = 0; i < 24; ++i) if (g->aliens & (1U << i)) {
            int x = g->fleet_x + (int)(i % 6) * 32 + g->direction * 3;
            if (x < 8 || x + 16 > 232) edge = 1;
        }
        if (edge) { g->direction = -g->direction; g->fleet_y += 8; }
        else g->fleet_x += g->direction * 3;
    }
    for (unsigned b = 0; b < 4; ++b) if (g->shots[b].active) {
        struct inv_shot *s = &g->shots[b]; s->y -= 6;
        if (s->y < 24 || shield(g, s->x, s->y)) { s->active = 0; continue; }
        for (unsigned i = 0; i < 24; ++i) if (g->aliens & (1U << i)) {
            int x = g->fleet_x + (int)(i % 6) * 32, y = g->fleet_y + (int)(i / 6) * 23;
            if (s->x >= x && s->x < x + 16 && s->y <= y + 12 && s->y + 6 >= y) {
                g->aliens &= ~(1U << i); g->score += (4 - i / 6) * 10; s->active = 0; g->events |= INV_HIT; break;
            }
        }
    }
    if (!(g->frame % (g->wave < 8 ? 30 - g->wave * 2 : 14))) {
        g->random = g->random * 1664525U + 1013904223U;
        unsigned col = (g->random >> 16) % 6;
        for (int row = 3; row >= 0; --row) if (g->aliens & (1U << (row * 6 + col))) {
            for (unsigned b = 0; b < 5; ++b) if (!g->enemy[b].active) {
                g->enemy[b] = (struct inv_shot){g->fleet_x + (int)col * 32 + 8, g->fleet_y + row * 23 + 12, 1}; break;
            }
            break;
        }
    }
    for (unsigned b = 0; b < 5; ++b) if (g->enemy[b].active) {
        struct inv_shot *s = &g->enemy[b]; s->y += 3 + (g->wave > 4);
        if (shield(g, s->x, s->y) || s->y > 215) s->active = 0;
        else if (!g->immunity && s->y >= 198 && s->y <= 214 && s->x >= g->player - 9 && s->x <= g->player + 9) {
            s->active = 0; --g->lives; g->immunity = 75;
            g->events |= INV_HURT;
            if (!g->lives) g->mode = INV_OVER;
        }
    }
    for (unsigned i = 0; i < 24; ++i) if ((g->aliens & (1U << i)) && g->fleet_y + (int)(i / 6) * 23 + 12 >= 174) g->mode = INV_OVER;
    if (g->score > g->best) g->best = g->score;
    if (g->mode == INV_OVER) g->events |= INV_LOST;
    if (!g->aliens && g->mode == INV_PLAY) { ++g->wave; wave(g); g->events |= INV_WAVE; }
}
