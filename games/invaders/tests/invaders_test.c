/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "invaders.h"
#include "invaders_core.inc"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void)
{
    struct inv_game g, paused;
    inv_init(&g); assert(g.mode == INV_TITLE && g.lives == 3);
    inv_step(&g, 0, 0, 0, 1, 0); assert(g.mode == INV_PLAY);
    inv_step(&g, -1, -100, 0, 0, 0); assert(g.player == 10);
    inv_step(&g, 1, 100, 0, 0, 0); assert(g.player == 229);
    inv_step(&g, 0, 0, 0, 1, 0); paused = g;
    inv_step(&g, 1, 5, 1, 0, 1); assert(!memcmp(&paused, &g, sizeof g));
    inv_step(&g, 0, 0, 0, 1, 0);
    inv_step(&g, 0, 0, 0, 0, 1); assert(!g.bomb && g.score == 60 && g.aliens == 0x3ffffU);
    inv_step(&g, 0, 0, 0, 0, 1); assert(g.score == 60);
    inv_init(&g); g.mode = INV_PLAY; g.aliens = 1;
    g.shots[0] = (struct inv_shot){g.fleet_x + 8, g.fleet_y + 14, 1};
    inv_step(&g, 0, 0, 0, 0, 0); assert(g.wave == 2 && g.score == 40 && g.bomb);
    inv_init(&g); g.mode = INV_PLAY;
    g.enemy[0] = (struct inv_shot){g.player, 195, 1};
    g.enemy[1] = g.enemy[0];
    inv_step(&g, 0, 0, 0, 0, 0); assert(g.lives == 2 && g.immunity);
    g.immunity = 0; g.lives = 1; g.enemy[0] = (struct inv_shot){g.player, 195, 1};
    inv_step(&g, 0, 0, 0, 0, 0); assert(g.mode == INV_OVER && !g.lives);
    g.best = 500; inv_step(&g, 0, 0, 0, 1, 0); assert(g.best == 500 && g.lives == 3 && g.mode == INV_PLAY);
    g.shots[0] = (struct inv_shot){31, 190, 1};
    inv_step(&g, 0, 0, 0, 0, 0); assert(!g.shots[0].active && g.shields[0][0] == 3);
    g.fleet_y = 100; inv_step(&g, 0, 0, 0, 0, 0); assert(g.mode == INV_OVER);
    for (unsigned i = 0; i < 100000; ++i) {
        inv_step(&g, (int)(i % 3) - 1, 0, 1, g.mode == INV_OVER, i % 73 == 0);
        assert(g.player >= 10 && g.player <= 229 && g.lives <= 3 && !(g.aliens & ~0xffffffU));
    }
    puts("PASS: start, movement, pause, bomb, collision, waves, damage, immunity, restart, shields, invasion, 100000 steps");
    return 0;
}
