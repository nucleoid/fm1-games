/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
/* Uses the screen module's clipped 16-row compositor and font. */
#include "invaders.h"
#include "invaders_core.inc"
#include "invaders_audio.h"
static struct inv_game inv, inv_picture;
/* The binary SDK validates the original control callbacks and their linked
 * Bluetooth dependencies. Keep that path linked, although this build boots
 * exclusively into the game and provides no instrument mode switch. */
static volatile unsigned inv_active = 1;
static uint32_t inv_time, inv_buttons, inv_keys;
static unsigned inv_band, inv_start, inv_bomb;
static void inv_draw(void)
{
    const struct inv_game *g = &inv_picture;
    paint_fill(0, 0, 240, 240, BACK);
    text(7, 7, "SCORE", 1, DIM, BACK);
    number(45, 7, g->score, 5, 1, ACCENT, BACK);
    text(133, 7, "BEST", 1, DIM, BACK);
    number(163, 7, g->best, 5, 1, AMBER, BACK);
    for (unsigned i = 0; i < 35; ++i)
        paint_fill((i * 73 + 19) % 238, 26 + (i * 41) % 187, 1, 1, PANEL);
    static const uint8_t alien[2][12] = {
        {0x18,0x3c,0x7e,0xdb,0xff,0x24,0x5a,0xa5,0,0,0,0},
        {0x18,0x3c,0x7e,0xdb,0xff,0x5a,0x81,0x42,0,0,0,0}
    };
    for (unsigned i = 0; i < 24; ++i) if (g->aliens & (1U << i)) {
        unsigned x = (unsigned)(g->fleet_x + (int)(i % 6) * 32);
        unsigned y = (unsigned)(g->fleet_y + (int)(i / 6) * 23);
        for (unsigned r = 0; r < 8; ++r) for (unsigned c = 0; c < 8; ++c)
            if (alien[(g->frame / 12) & 1][r] & (1U << c))
                paint_fill(x + c * 2, y + r, 2, 1, i < 6 ? AMBER : GREEN);
    }
    for (unsigned b = 0; b < 3; ++b) for (unsigned c = 0; c < 12; ++c)
        for (unsigned r = 0; r < 3; ++r) if (g->shields[b][c] & (1U << r))
            paint_fill(30 + b * 76 + c * 3, 174 + r * 4, 3, 4, GREEN);
    for (unsigned i = 0; i < 4; ++i) if (g->shots[i].active)
        paint_fill((unsigned)g->shots[i].x, (unsigned)g->shots[i].y, 2, 6, ACCENT);
    for (unsigned i = 0; i < 5; ++i) if (g->enemy[i].active)
        paint_fill((unsigned)g->enemy[i].x, (unsigned)g->enemy[i].y, 2, 5, AMBER);
    if (!g->immunity || (g->frame & 4)) {
        paint_fill((unsigned)g->player - 9, 205, 19, 7, ACCENT);
        paint_fill((unsigned)g->player - 3, 201, 7, 4, ACCENT);
        paint_fill((unsigned)g->player - 1, 198, 3, 3, TEXT);
    }
    paint_fill(0, 219, 240, 1, DIM);
    text(7, 228, "LIVES", 1, DIM, BACK);
    number(44, 228, g->lives, 1, 1, ACCENT, BACK);
    text(76, 228, "WAVE", 1, DIM, BACK);
    number(107, 228, g->wave, 2, 1, TEXT, BACK);
    text(156, 228, g->bomb ? "REC BOMB" : "NO BOMB", 1, AMBER, BACK);
    if (g->mode != INV_PLAY) {
        paint_fill(9, 70, 222, 95, PANEL);
        const char *title = g->mode == INV_TITLE ? "FM1 INVADERS" : g->mode == INV_OVER ? "GAME OVER" : "PAUSED";
        text(20, 81, title, 2, ACCENT, PANEL);
        text(23, 110, "OUTER KEYS TO MOVE", 1, TEXT, PANEL);
        text(23, 124, "NEXT KEYS TO FIRE", 1, TEXT, PANEL);
        text(23, 145, "PRESS PLAY", 1, AMBER, PANEL);
    }
    battery_draw(BACK);
}
static void inv_screen_init(void)
{
    inv_init(&inv); inv_picture = inv; inv_time = fm1_millis();
    inv_audio_update(inv.mode, inv.wave, 0);
    inv_buttons = inv_keys = inv_start = inv_bomb = inv_band = 0;
    for (unsigned i = 0; i < 41; ++i) fm1_led_set(i, 0);
}
static void inv_screen_control(void)
{
    struct fm1_controls c; fm1_controls_read(&c);
    groove_master_update(c.knob);
    battery_update(c.battery);
    uint32_t pressed = c.buttons & ~inv_buttons;
    inv_start |= !!(pressed & ((1U << PLAY) | (1U << HOME)));
    inv_bomb |= !!(pressed & (1U << REC));
    /* PLAY or a fresh middle key starts from the title. */
    if (inv.mode == INV_TITLE && (c.keys & ~inv_keys & ((1U << 1) | (1U << 25)))) inv_start = 1;
    inv_buttons = c.buttons; inv_keys = c.keys;
    uint32_t now = fm1_millis();
    unsigned elapsed = now - inv_time;
    if (elapsed > 100) { inv_time = now - 100; elapsed = 100; }
    while (elapsed >= 20) {
        int move = !!(c.keys & (1U << 26)) - !!(c.keys & 1U);
        inv_step(&inv, move, 0, !!(c.keys & ((1U << 1) | (1U << 25))), inv_start, inv_bomb);
        inv_audio_update(inv.mode, inv.wave, inv.events);
        inv_start = inv_bomb = 0;
        inv_time += 20; elapsed -= 20;
    }
    for (unsigned i = 0; i < 27; ++i) {
        int on = i <= 1 || i >= 25;
        fm1_led_set(i + 14, on);
    }
    fm1_led_set(PLAY,1); fm1_led_set(REC,inv.mode == INV_PLAY && inv.bomb);
    /* Freeze one scene across all bands; never overwrite a borrowed DMA buffer. */
    uint32_t started = fm1_millis();
    for (unsigned n = 0; n < PAINT_BANDS; ++n) {
        if (fm1_screen_pending()) break;
        if (!inv_band) inv_picture = inv;
        paint_rendering = 1; paint_top = inv_band * PAINT_ROWS; paint_x = 0; paint_end = 240;
        inv_draw(); paint_rendering = 0;
        if (fm1_screen_submit(0, paint_top, 240, PAINT_ROWS, paint_pixels, 240 * PAINT_ROWS)) break;
        inv_band = (inv_band + 1) % PAINT_BANDS;
        if (fm1_millis() - started >= 4) break;
    }
}
