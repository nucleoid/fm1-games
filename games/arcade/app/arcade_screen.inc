/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "arcade_audio.h"

/* Read hardware once, then give each game the filtered input snapshot. */
static struct fm1_controls arcade_input;
static void arcade_controls_read(struct fm1_controls *c) { *c = arcade_input; }
#define fm1_controls_read arcade_controls_read
#include "invaders_screen.inc"
#include "rhythm_screen.inc"
#include "blackout_screen.inc"
#undef fm1_controls_read

static volatile unsigned arcade_active = 1;
static unsigned arcade_game, arcade_selection, arcade_band;
static unsigned arcade_previous, arcade_blocked_buttons, arcade_blocked_keys;
static unsigned arcade_home_down, arcade_home_since;
static unsigned arcade_pending;

static void arcade_draw(void)
{
    static const char *const names[] = {"INVADERS","PULSEFALL","BLACKOUT"};
    static const char *const descriptions[] = {"ARCADE SHOOTER","4 TRACKS / NORMAL + HARD","27 KEYS / 20 CIRCUITS"};
    paint_fill(0,0,240,240,0x0862);
    text(12,13,"FM1 ARCADE",3,ACCENT,0x0862);
    text(12,43,"CHOOSE A GAME",1,TEXT,0x0862);
    for (unsigned i = 0; i < 3; ++i) {
        unsigned y = 67+i*44;
        unsigned bg = i == arcade_selection ? PANEL : 0x0862;
        paint_fill(9,y,222,39,bg);
        if (i == arcade_selection) paint_fill(9,y,3,39,ACCENT);
        text(21,y+5,names[i],2,i == arcade_selection ? ACCENT : TEXT,bg);
        text(21,y+25,descriptions[i],1,DIM,bg);
    }
    text(12,207,"SELECT CHOOSE   PLAY OPEN",1,TEXT,0x0862);
    text(12,225,"HOLD HOME TO RETURN HERE",1,AMBER,0x0862);
    battery_draw(0x0862);
}
static void arcade_init(void)
{
    inv_screen_init();
    rh_screen_init();
    blackout_screen_init();
    arcade_game = arcade_selection = arcade_band = arcade_previous = 0;
    arcade_blocked_buttons = arcade_blocked_keys = arcade_home_down = 0;
    arcade_pending = 0;
    arcade_audio_select(0);
}
/* Control task owns game state. The audio ISR only observes the selected renderer. */
static void arcade_switch(unsigned game, const struct fm1_controls *raw)
{
    if (inv.mode == INV_PLAY) inv.mode = INV_PAUSE;
    inv_audio_update(inv.mode,inv.wave,0);
    if (rhythm.mode == RH_PLAY) rhythm.mode = RH_PAUSE;
    rh_audio_command(0,rh_epoch,rhythm.song);
    arcade_game = game;
    arcade_audio_select(game);
    arcade_blocked_buttons = raw->buttons;
    arcade_blocked_keys = raw->keys;
    inv_band = rh_band = bo_band = arcade_band = 0;
    inv_time = fm1_millis();
    inv_start = inv_bomb = inv_buttons = inv_keys = 0;
    rh_previous_buttons = rh_previous_keys = rh_held = 0;
    previous_buttons = previous_keys = 0;
    bo_dirty = 1;
    for (unsigned i = 0; i < 41; ++i) fm1_led_set(i,0);
}
static void arcade_control(void)
{
    struct fm1_controls raw;
    fm1_controls_read(&raw);
    groove_master_update(raw.knob);
    if (battery_update(raw.battery)) bo_dirty = 1;
    if (arcade_pending) {
        if (fm1_screen_pending()) { fm1_control_request(); return; }
        arcade_switch(arcade_pending-1,&raw);
        arcade_pending = 0;
        return;
    }
    arcade_input = raw;
    arcade_blocked_buttons &= raw.buttons;
    arcade_blocked_keys &= raw.keys;
    arcade_input.buttons &= ~arcade_blocked_buttons;
    arcade_input.keys &= ~arcade_blocked_keys;
    unsigned pressed = arcade_input.buttons & ~arcade_previous;
    unsigned home = arcade_input.buttons & BUTTON(HOME);
    arcade_previous = arcade_input.buttons;
    arcade_input.buttons &= ~BUTTON(HOME);
    if (home && !arcade_home_down) {
        arcade_home_down = 1;
        arcade_home_since = fm1_millis();
    }
    if (arcade_home_down && home && fm1_millis()-arcade_home_since >= 750) {
        /* A submitted LCD band retains ownership of the shared buffer until DMA completes. */
        arcade_home_down = 0;
        arcade_pending = 1;
        fm1_control_request();
        return;
    }
    if (arcade_home_down && !home) {
        arcade_home_down = 0;
        arcade_input.buttons |= BUTTON(HOME);
    }
    if (!arcade_game) {
        int selected = ((int)arcade_selection + raw.encoders[0]) % 3;
        arcade_selection = (unsigned)(selected < 0 ? selected+3 : selected);
        if (pressed & BUTTON(PLAY)) {
            arcade_pending = arcade_selection+2;
            fm1_control_request();
            return;
        }
        for (unsigned i = 0; i < 14; ++i)
            fm1_led_set(i,i == PLAY);
        unsigned started = fm1_millis();
        for (unsigned n = 0; n < PAINT_BANDS; ++n) {
            if (fm1_screen_pending()) break;
            paint_rendering = 1; paint_top = arcade_band*PAINT_ROWS; paint_x = 0; paint_end = 240;
            arcade_draw();
            paint_rendering = 0;
            if (fm1_screen_submit(0,paint_top,240,PAINT_ROWS,paint_pixels,240*PAINT_ROWS)) break;
            arcade_band = (arcade_band+1)%PAINT_BANDS;
            if (!arcade_band || fm1_millis()-started >= 4) break;
        }
        if (arcade_band) fm1_control_request();
        return;
    }
    if (arcade_game == 1) inv_screen_control();
    else if (arcade_game == 2) rh_screen_control();
    else blackout_screen_control();
    fm1_led_set(HOME,1);
}
#ifdef FM1_OPEN_WEB
__attribute__((export_name("arcade_state"))) unsigned arcade_state(void) { return arcade_game; }
__attribute__((export_name("arcade_selected"))) unsigned arcade_selected(void) { return arcade_selection; }
__attribute__((export_name("arcade_inv"))) const struct inv_game *arcade_inv(void) { return &inv; }
#endif
