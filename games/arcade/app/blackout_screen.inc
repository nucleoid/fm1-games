/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "blackout_audio.h"

enum { BO_MENU, BO_PLAY, BO_CLEARED };
/* Each list scrambles a dark board with a shortest solution, in physical key IDs. */
static const struct { uint8_t par, keys[12]; } circuits[] = {
    {1, {0}},
    {1, {1}},
    {2, {2, 24}},
    {2, {5, 22}},
    {3, {3, 12, 25}},
    {4, {4, 9, 14, 19}},
    {4, {1, 8, 15, 25}},
    {5, {0, 6, 13, 20, 26}},
    {5, {3, 5, 11, 17, 23}},
    {6, {2, 7, 10, 16, 21, 24}},
    {6, {1, 4, 8, 14, 20, 25}},
    {7, {0, 3, 9, 12, 17, 22, 26}},
    {7, {2, 5, 7, 13, 18, 21, 24}},
    {8, {0, 4, 8, 11, 15, 19, 22, 26}},
    {8, {1, 3, 6, 10, 14, 17, 23, 25}},
    {9, {2, 5, 7, 9, 13, 16, 20, 24, 26}},
    {10, {0, 3, 6, 8, 12, 15, 18, 21, 23, 25}},
    {11, {1, 4, 5, 9, 11, 14, 17, 19, 22, 24, 26}},
    {11, {0, 6, 7, 10, 18, 19, 20, 21, 24, 25, 26}},
    {12, {0, 2, 5, 7, 10, 12, 13, 16, 18, 21, 23, 25}},
};
enum { CIRCUITS = sizeof circuits / sizeof circuits[0], UNDO_LIMIT = 128 };
struct blackout_view { unsigned mode, level, lights, moves, can_undo; };
static struct blackout_view board, picture;
static unsigned effects[27], best_moves[CIRCUITS], picture_best;
static uint8_t history[UNDO_LIMIT];
static unsigned history_end, bo_band, bo_dirty;
static volatile unsigned blackout_active = 1;

static void connect_row(const uint8_t *row, unsigned count, int upper)
{
    for (unsigned i = 0; i < count; ++i) {
        unsigned key = row[i], mask = 1U << key;
        if (i) mask |= 1U << row[i-1];
        if (i+1 < count) mask |= 1U << row[i+1];
        if (upper) mask |= (1U << (key-1)) | (1U << (key+1));
        effects[key] = mask;
    }
}
static void load_circuit(unsigned level, unsigned mode)
{
    board = (struct blackout_view){ .mode = mode, .level = level };
    for (unsigned i = 0; i < circuits[level].par; ++i)
        board.lights ^= effects[circuits[level].keys[i]];
    history_end = 0;
}
static void blackout_screen_init(void)
{
    static const uint8_t upper[] = {1,3,5,8,10,13,15,17,20,22,25};
    connect_row(white_keys,16,0);
    connect_row(upper,11,1);
    memset(best_moves,0,sizeof best_moves);
    load_circuit(0,BO_MENU);
    bo_band = 0;
    bo_dirty = 1;
}

enum { INK = 0x0862, SLATE = 0x21a6, WIRE = 0x528b, LAMP = 0xff06, PAPER = 0xf7be, MINT = 0x6754 };
static void draw_keyboard(const struct blackout_view *g)
{
    unsigned whites = 0;
    for (unsigned key = 0; key < 27; ++key) {
        int lower = whites < 16 && white_keys[whites] == key;
        unsigned x = 9 + whites * 14 - (lower ? 0 : 7);
        unsigned y = lower ? 116 : 88;
        unsigned h = lower ? 32 : 22;
        unsigned lit = g->lights & (1U << key);
        paint_fill(x,y,12,h,lit ? LAMP : WIRE);
        paint_fill(x+1,y+1,10,h-2,lit ? LAMP : SLATE);
        if (lit) paint_fill(x+3,y+4,6,2,PAPER);
        if (g->mode == BO_PLAY && g->level < 2 && !g->moves && key == circuits[g->level].keys[0]) {
            paint_fill(x+2,y-5,8,2,MINT);
            paint_fill(x+4,y-3,4,2,MINT);
        }
        if (lower) ++whites;
    }
}
static void blackout_screen_draw(void)
{
    const struct blackout_view *g = &picture;
    paint_fill(0,0,240,240,INK);
    text(10,9,"CIRCUIT",1,MINT,INK);
    number(58,9,g->level+1,2,1,PAPER,INK);
    text(73,9,"/ 20",1,WIRE,INK);
    text(142,9,"PAR",1,MINT,INK);
    number(167,9,circuits[g->level].par,2,1,PAPER,INK);
    paint_fill(10,23,220,1,WIRE);
    text(10,33,g->mode == BO_CLEARED ? "ALL DARK" : "BLACKOUT",3,
         g->mode == BO_CLEARED ? MINT : LAMP,INK);
    const char *subtitle = g->mode == BO_CLEARED ? "CIRCUIT CLEARED" : "TURN EVERY KEY LIGHT OFF";
    text(11,65,subtitle,1,PAPER,INK);
    draw_keyboard(g);
    paint_fill(10,159,220,1,WIRE);
    if (g->mode == BO_MENU) {
        text(10,172,"KEYS FLIP THEIR ROW NEIGHBORS",1,PAPER,INK);
        text(10,186,"UPPER KEYS ALSO FLIP TWO BELOW",1,PAPER,INK);
        text(10,207,"FX / SEQ   CHOOSE CIRCUIT",1,MINT,INK);
        text(10,222,"PLAY       START",1,LAMP,INK);
    } else {
        text(10,171,"MOVES",1,MINT,INK);
        number(50,169,(int)(g->moves > 9999 ? 9999 : g->moves),4,2,PAPER,INK);
        if (picture_best) {
            text(145,171,"BEST",1,MINT,INK);
            number(180,171,picture_best,4,1,PAPER,INK);
        }
        if (g->mode == BO_CLEARED) {
            text(10,196,g->level+1 == CIRCUITS ? "FINAL CIRCUIT CLEAR" :
                 g->moves == circuits[g->level].par ? "SOLVED AT PAR" : "POWER DOWN COMPLETE",1,MINT,INK);
            text(10,214,"SEQ NEXT / PLAY RETRY / REC UNDO",1,LAMP,INK);
            text(10,228,"HOME MENU",1,PAPER,INK);
        } else {
            const char *hint = g->moves || g->level > 1 ? "ANY KEY CAN BE PRESSED" :
                               g->level ? "TRY THE FAR LEFT UPPER KEY" : "TRY THE FAR LEFT LOWER KEY";
            text(10,195,hint,1,LAMP,INK);
            text(10,215,g->can_undo ? "REC UNDO / PLAY RESTART" :
                 g->moves ? "PLAY RESTART" : "PRESS A PIANO KEY",1,PAPER,INK);
            text(10,228,"HOME MENU",1,PAPER,INK);
        }
    }
    battery_draw(INK);
}
static unsigned blackout_buttons(void)
{
    if (board.mode == BO_MENU) return BUTTON(FX) | BUTTON(SEQ) | BUTTON(PLAY);
    unsigned mask = BUTTON(HOME);
    if (board.moves) mask |= BUTTON(PLAY);
    if (board.can_undo) mask |= BUTTON(REC);
    if (board.mode == BO_CLEARED) mask |= BUTTON(SEQ);
    return mask;
}
static void blackout_input(unsigned buttons, unsigned keys)
{
    if (buttons & BUTTON(HOME)) load_circuit(board.level,BO_MENU);
    else if (buttons & (BUTTON(FX) | BUTTON(SEQ))) {
        unsigned delta = buttons & BUTTON(FX) ? CIRCUITS-1 : 1;
        load_circuit((board.level+delta) % CIRCUITS,board.mode == BO_MENU ? BO_MENU : BO_PLAY);
    } else if (buttons & BUTTON(PLAY)) load_circuit(board.level,BO_PLAY);
    else if (buttons & BUTTON(REC)) {
        history_end = (history_end + UNDO_LIMIT-1) % UNDO_LIMIT;
        board.lights ^= effects[history[history_end]];
        --board.can_undo;
        --board.moves;
        board.mode = BO_PLAY;
        blackout_sound(BO_UNDO,0);
    } else if (board.mode == BO_PLAY && keys) {
        unsigned last = 0;
        for (unsigned key = 0; key < 27; ++key) if (keys & (1U << key)) {
            board.lights ^= effects[key];
            history[history_end] = (uint8_t)key;
            history_end = (history_end+1) % UNDO_LIMIT;
            if (board.can_undo < UNDO_LIMIT) ++board.can_undo;
            ++board.moves;
            last = key;
        }
        if (!board.lights) {
            unsigned *best = &best_moves[board.level];
            if (!*best || board.moves < *best) *best = board.moves;
            board.mode = BO_CLEARED;
        }
        blackout_sound(board.lights ? BO_TAP : BO_CLEAR,last);
    } else return;
    bo_dirty = 1;
}
static void blackout_screen_control(void)
{
    struct fm1_controls c;
    fm1_controls_read(&c);
    groove_master_update(c.knob);
    if (battery_update(c.battery)) bo_dirty = 1;
    blackout_input((c.buttons & ~previous_buttons) & blackout_buttons(),c.keys & ~previous_keys);
    previous_buttons = c.buttons;
    previous_keys = c.keys;
    if (!bo_band && !bo_dirty) return;
    if (fm1_screen_pending()) { fm1_control_request(); return; }
    if (!bo_band) {
        picture = board;
        picture_best = best_moves[board.level];
        bo_dirty = 0;
        unsigned panel = blackout_buttons();
        for (unsigned i = 0; i < 14; ++i) fm1_led_set(i,!!(panel & (1U << i)));
        for (unsigned i = 0; i < 27; ++i) fm1_led_set(14+i,!!(board.lights & (1U << i)));
    }
    unsigned now = fm1_millis();
    while (!fm1_screen_pending()) {
        paint_rendering = 1; paint_top = bo_band*PAINT_ROWS; paint_x = 0; paint_end = 240;
        blackout_screen_draw();
        paint_rendering = 0;
        if (fm1_screen_submit(0,paint_top,240,PAINT_ROWS,paint_pixels,240*PAINT_ROWS)) {
            if (!bo_band) bo_dirty = 1;
            break;
        }
        bo_band = (bo_band+1) % PAINT_BANDS;
        if (!bo_band || fm1_millis()-now >= 4) break;
    }
    if (bo_band || bo_dirty || fm1_screen_pending()) fm1_control_request();
}
