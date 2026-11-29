/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "rhythm.h"
#include "rhythm_audio.h"
static struct rh_game rhythm, rh_picture;
/* Retain the original SDK control dependencies, as in the Invaders integration. */
static volatile unsigned rh_active = 1;
static const uint8_t rh_keys[4] = {0,2,24,26}; /* Two bottom-row white keys at each end, left to right. */
static const uint16_t rh_colors[4] = {0x07ff,0xc29f,0xfd20,0x07e0};
static unsigned rh_epoch, rh_band, rh_frame_time, rh_previous_buttons, rh_previous_keys, rh_held, rh_picture_held;
static const char *rh_rank(unsigned accuracy)
{
    return accuracy >= 950 ? "S" : accuracy >= 850 ? "A" : accuracy >= 700 ? "B" : accuracy >= 550 ? "C" : "D";
}
static void rh_screen_draw(void)
{
    const struct rh_game *g = &rh_picture;
    paint_fill(0,0,240,240,BACK);
    text(8,6,"PULSEFALL",1,ACCENT,BACK);
    number(164,6,g->score,6,1,TEXT,BACK);
    text(8,19,g->hard ? "HARD" : "NORMAL",1,DIM,BACK);
    text(105,19,"COMBO",1,DIM,BACK); number(144,19,g->combo,3,1,AMBER,BACK);
    number(195,19,g->song+1,1,1,DIM,BACK); text(201,19,"/4",1,DIM,BACK);
    for (unsigned lane = 0; lane < 4; ++lane) {
        unsigned x = 12 + lane * 54;
        paint_fill(x,34,52,179,0x0841);
        paint_fill(x,34,1,179,0x2104);
        paint_fill(x+4,191,44,14,rh_picture_held & (1U << lane) ? rh_colors[lane] : PANEL);
        paint_fill(x+4,191,44,2,rh_colors[lane]);
        const char *labels[4] = {"1","2","3","4"};
        text(x+23,208,labels[lane],1,rh_colors[lane],BACK);
    }
    int adjusted = (int)g->position - g->offset_ms * 441 / 10;
    /* Beat lines and notes share the music's exact rational sample timestamps. */
    for (unsigned step = 0; step < RH_STEPS; ++step) {
        int delta = (int)rh_due(g->song,step) - adjusted;
        if (delta > RH_SCROLL || delta < -RH_WINDOW) continue;
        int y = 191 - delta * 150 / RH_SCROLL;
        if (y < 34 || y > 203) continue;
        if (!(step & 1)) paint_fill(12,(unsigned)y,214,1,0x2104);
        unsigned mask = rh_chart(g->song,step,g->hard) & ~g->judged[step];
        for (unsigned lane = 0; lane < 4; ++lane) if (mask & (1U << lane)) {
            unsigned x = 18 + lane * 54;
            paint_fill(x,(unsigned)y,40,7,rh_colors[lane]);
            paint_fill(x+4,(unsigned)y+1,32,1,TEXT);
        }
    }
    if (g->mode == RH_PLAY && g->position < rh_due(g->song,0)) {
        unsigned beat = g->position * rh_songs[g->song].bpm / 2646000U;
        text(91,70,"READY",2,TEXT,BACK); number(112,93,4-(int)beat,1,2,AMBER,BACK);
    }
    if (g->mode == RH_PLAY && g->position < g->feedback_until) {
        const char *names[] = {"","PERFECT","GREAT","GOOD","MISS","EMPTY"};
        text(79,50,names[g->judgement],1,g->judgement <= RH_GOOD ? ACCENT : AMBER,BACK);
    }
    unsigned end = rh_end(g->song);
    unsigned progress = g->position >= end ? 224 : g->position * 224U / end;
    paint_fill(8,225,224,3,PANEL); paint_fill(8,225,progress,3,ACCENT);
    text(8,232,rh_songs[g->song].title,1,DIM,BACK);
    number(173,232,rh_songs[g->song].bpm,3,1,DIM,BACK); text(197,232,"BPM",1,DIM,BACK);
    if (g->mode == RH_TITLE || g->mode == RH_PAUSE) {
        paint_fill(14,57,212,123,PANEL);
        text(g->mode == RH_TITLE ? 24 : 72,68,g->mode == RH_TITLE ? "PULSEFALL" : "PAUSED",2,ACCENT,PANEL);
        text(35,94,"BOTTOM ROW END KEYS",1,TEXT,PANEL);
        text(29,108,rh_songs[g->song].title,1,TEXT,PANEL);
        text(29,121,g->mode == RH_TITLE ? "FX PREV / SEQ NEXT" : "HOME FOR TRACK MENU",1,DIM,PANEL);
        text(29,134,g->hard ? "HARD" : "NORMAL",1,AMBER,PANEL);
        text(88,134,g->mode == RH_TITLE ? "OCT TO CHANGE" : "HIT AT THE LINE",1,DIM,PANEL);
        text(35,147,"OFFSET",1,DIM,PANEL); number(84,147,g->offset_ms,4,1,TEXT,PANEL);
        text(120,147,"MS K1",1,DIM,PANEL);
        text(53,165,g->mode == RH_TITLE ? "PLAY TO START" : "PLAY TO RESUME",1,ACCENT,PANEL);
    } else if (g->mode == RH_RESULTS) {
        paint_fill(14,45,212,166,PANEL);
        text(47,56,"TRACK CLEAR",2,ACCENT,PANEL);
        text(24,84,"RANK",1,DIM,PANEL); text(63,80,rh_rank(rh_accuracy(g)),3,AMBER,PANEL);
        text(109,84,"ACCURACY",1,DIM,PANEL);
        unsigned accuracy = rh_accuracy(g);
        number(109,99,accuracy/10,3,1,TEXT,PANEL); text(128,99,".",1,TEXT,PANEL);
        number(134,99,accuracy%10,1,1,TEXT,PANEL); text(143,99,"%",1,TEXT,PANEL);
        text(24,121,"MAX COMBO",1,DIM,PANEL); number(160,121,g->max_combo,3,1,TEXT,PANEL);
        text(24,136,"PERFECT",1,DIM,PANEL); number(160,136,g->perfect,3,1,TEXT,PANEL);
        text(24,151,"GREAT GOOD",1,DIM,PANEL); number(118,151,g->great,3,1,TEXT,PANEL); number(160,151,g->good,3,1,TEXT,PANEL);
        text(24,166,"MISSED",1,DIM,PANEL); number(160,166,g->miss,3,1,AMBER,PANEL);
        text(24,181,"BEST",1,DIM,PANEL); number(136,181,g->best,6,1,TEXT,PANEL);
        text(23,198,"PLAY RETRY / SEQ NEXT",1,ACCENT,PANEL);
    }
    battery_draw(BACK);
}
static void rh_screen_init(void)
{
    rh_init(&rhythm); rh_picture = rhythm;
    rh_epoch = 1; rh_audio_command(0,rh_epoch,rhythm.song);
    rh_band = rh_frame_time = rh_previous_buttons = rh_previous_keys = rh_held = 0;
    for (unsigned i = 0; i < 41; ++i) fm1_led_set(i,0);
}
static void rh_screen_control(void)
{
    struct fm1_controls c; fm1_controls_read(&c); groove_master_update(c.knob);
    battery_update(c.battery);
    unsigned pressed = c.buttons & ~rh_previous_buttons;
    unsigned keydown = c.keys & ~rh_previous_keys, lanes = 0;
    rh_previous_buttons = c.buttons; rh_previous_keys = c.keys; rh_held = 0;
    for (unsigned lane = 0; lane < 4; ++lane) {
        if (keydown & (1U << rh_keys[lane])) lanes |= 1U << lane;
        if (c.keys & (1U << rh_keys[lane])) rh_held |= 1U << lane;
        fm1_led_set(rh_keys[lane]+14,1);
    }
    if (pressed & BUTTON(HOME)) {
        rhythm.mode = RH_TITLE; rhythm.position = 0; rh_audio_command(0,++rh_epoch,rhythm.song);
    } else if (rhythm.mode == RH_RESULTS && (pressed & BUTTON(SEQ))) {
        rh_select(&rhythm,rhythm.song+1); rh_start(&rhythm); rh_audio_command(1,++rh_epoch,rhythm.song);
    } else if ((pressed & BUTTON(REC)) || ((pressed & BUTTON(PLAY)) && (rhythm.mode == RH_TITLE || rhythm.mode == RH_RESULTS))) {
        rh_start(&rhythm); rh_audio_command(1,++rh_epoch,rhythm.song);
    } else if (pressed & BUTTON(PLAY)) {
        rhythm.mode = rhythm.mode == RH_PAUSE ? RH_PLAY : RH_PAUSE;
        rh_audio_command(rhythm.mode == RH_PLAY,rh_epoch,rhythm.song);
    }
    if (rhythm.mode == RH_TITLE || rhythm.mode == RH_PAUSE) {
        /* Difficulty changes apply to the next run; an active chart stays fixed. */
        if (rhythm.mode == RH_TITLE) {
            if (pressed & (BUTTON(FX)|BUTTON(SEQ))) {
                rh_select(&rhythm,rhythm.song + (pressed & BUTTON(FX) ? RH_SONGS-1 : 1));
                rh_audio_command(0,++rh_epoch,rhythm.song);
            }
            if (pressed & (BUTTON(OCT_DOWN)|BUTTON(OCT_UP))) { rhythm.hard ^= 1; rh_select(&rhythm,rhythm.song); }
        }
        rhythm.offset_ms = clamp(rhythm.offset_ms + c.encoders[2]*5,-150,150);
    }
    unsigned count = rhythm.perfect+rhythm.great+rhythm.good+rhythm.miss+rhythm.stray;
    rh_update(&rhythm,rh_audio_position(rh_epoch),lanes);
    if (count != rhythm.perfect+rhythm.great+rhythm.good+rhythm.miss+rhythm.stray) rh_audio_feedback(rhythm.judgement);
    if (rhythm.mode == RH_RESULTS) rh_audio_command(0,rh_epoch,rhythm.song);
    /* Light every usable panel button, clearing lights when its action is inactive. */
    unsigned buttons = BUTTON(HOME)|BUTTON(PLAY)|BUTTON(REC);
    if (rhythm.mode == RH_TITLE) buttons |= BUTTON(FX)|BUTTON(SEQ)|BUTTON(OCT_DOWN)|BUTTON(OCT_UP);
    if (rhythm.mode == RH_RESULTS) buttons |= BUTTON(SEQ);
    for (unsigned i = 0; i < 14; ++i) fm1_led_set(i,!!(buttons & (1U << i)));
    uint32_t now = fm1_millis();
    if (!rh_band && now-rh_frame_time < 33) return;
    for (unsigned n = 0; n < PAINT_BANDS; ++n) {
        if (fm1_screen_pending()) break;
        if (!rh_band) { rh_picture=rhythm; rh_picture_held=rh_held; rh_frame_time=now; }
        paint_rendering=1; paint_top=rh_band*PAINT_ROWS; paint_x=0; paint_end=240;
        rh_screen_draw(); paint_rendering=0;
        if (fm1_screen_submit(0,paint_top,240,PAINT_ROWS,paint_pixels,240*PAINT_ROWS)) break;
        rh_band=(rh_band+1)%PAINT_BANDS;
        if (!rh_band || fm1_millis()-now >= 4) break;
    }
    /* Advance LCD DMA without waiting for the next 10 ms input polling tick. */
    if (rh_band) fm1_control_request();
}
#ifdef FM1_OPEN_WEB
__attribute__((export_name("rh_state"))) const struct rh_game *rh_state(void) { return &rhythm; }
__attribute__((export_name("rh_clock"))) unsigned rh_clock(void) { return rh_audio_position(rh_epoch); }
__attribute__((export_name("rh_due"))) unsigned rh_web_due(unsigned step) { return rh_due(rhythm.song,step); }
__attribute__((export_name("rh_chart"))) unsigned rh_web_chart(unsigned step, unsigned hard) { return rh_chart(rhythm.song,step,hard); }
#endif
