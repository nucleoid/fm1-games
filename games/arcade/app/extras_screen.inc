/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "extras.h"
#include "extras_audio.h"
static const char *const ex_names[]={"RICOCHET","ECHO CHAMBER","COIL","STACKFALL","AFTERBURN"};
static const uint16_t ex_colors[]={0x07ff,0xfd20,0x6754,0xf81f,0xff06,0x05ff,0xf986};
static struct extras_game ex_picture;
static unsigned ex_band,ex_time,ex_accum,ex_buttons,ex_keys;
static unsigned ex_kind;
/* Four outer white keys, in physical order. Stackfall also uses the middle white key. */
static const uint8_t ex_keys4[]={0,2,24,26};
static unsigned ex_logical(unsigned kind,unsigned keys)
{
    unsigned bits=0;
    for(unsigned i=0;i<4;++i)if(keys&(1U<<ex_keys4[i]))bits|=1U<<i;
    if(kind==EX_RICOCHET)return (bits?EX_A:0) | ((keys&(1U<<14))?EX_B:0);
    if(kind==EX_AFTERBURN)return (bits&1) | ((bits&8)?EX_RIGHT:0) | ((bits&6)?EX_A:0);
    if(kind==EX_COIL) {
        /* Left pair: left/up; right pair: down/right. Core directions: up/right/down/left. */
        return ((bits&1)?8:0)|((bits&2)?1:0)|((bits&4)?4:0)|((bits&8)?2:0);
    }
    return bits | ((keys&(1U<<14))?EX_DROP:0);
}
static void ex_tile(int x,int y,unsigned size,uint16_t color)
{
    if(x<0||y<0)return;
    paint_fill((unsigned)x,(unsigned)y,size,size,color);
    if(size>3)paint_fill((unsigned)x+1,(unsigned)y+1,size-2,1,TEXT);
}
static void ex_draw(void)
{
    const struct extras_game *g=&ex_picture;
    uint16_t color=ex_colors[ex_kind];
    paint_fill(0,0,240,240,INK);
    text(8,7,ex_names[ex_kind],2,color,INK);
    text(8,27,"SCORE",1,DIM,INK);number(44,27,g->score%100000,5,1,TEXT,INK);
    text(116,27,"BEST",1,DIM,INK);number(146,27,g->best%100000,5,1,TEXT,INK);
    if(ex_kind==EX_RICOCHET) {
        for(unsigned i=0;i<40;++i)if(g->u.ric.bricks[i]) {
            unsigned type=g->u.ric.bricks[i];
            paint_fill(12+(i%8)*27,45+(i/8)*12,25,10,type==2?AMBER:type==3?ACCENT:ex_colors[i/8]);
        }
        paint_fill((unsigned)g->u.ric.paddle,199,40,5,ACCENT);
        if(g->u.ric.waiting)ex_tile(g->u.ric.paddle+18,191,4,TEXT);
        for(unsigned i=0;i<3;++i)if(g->u.ric.balls[i].active)ex_tile(g->u.ric.balls[i].x/16-2,g->u.ric.balls[i].y/16-2,5,TEXT);
        text(8,213,"LIVES",1,DIM,INK);number(44,213,g->u.ric.lives,1,1,TEXT,INK);
        text(70,213,"WAVE",1,DIM,INK);number(102,213,g->u.ric.wave,2,1,TEXT,INK);
        if(g->u.ric.power)text(130,213,"CENTRE +LIFE",1,AMBER,INK);
    } else if(ex_kind==EX_ECHO) {
        text(14,48,g->u.echo.show?"WATCH AND LISTEN":"YOUR TURN",2,color,INK);
        for(unsigned i=0;i<4;++i) {
            unsigned x=18+(i%2)*108,y=76+(i/2)*58,lit=g->u.echo.lit&(1U<<i);
            paint_fill(x,y,96,48,lit?ex_colors[i]:SLATE);
            number(x+36,y+13,i+1,1,3,lit?INK:TEXT,lit?ex_colors[i]:SLATE);
        }
        text(20,200,"PATTERN",1,DIM,INK);number(72,200,g->u.echo.length,2,2,TEXT,INK);
        text(120,200,"STEP",1,DIM,INK);number(152,200,g->u.echo.position+1,2,2,TEXT,INK);
    } else if(ex_kind==EX_COIL) {
        paint_fill(38,39,164,164,WIRE);paint_fill(40,41,160,160,BACK);
        for(unsigned cell=0;cell<256;++cell)if(extras_obstacle(cell))
            ex_tile(40+(int)(cell%16)*10,41+(int)(cell/16)*10,9,WIRE);
        unsigned food=g->u.coil.food;
        ex_tile(40+(int)(food%16)*10,41+(int)(food/16)*10,9,AMBER);
        for(unsigned i=0;i<g->u.coil.length;++i) {
            unsigned at=g->u.coil.body[i];ex_tile(40+(int)(at%16)*10,41+(int)(at/16)*10,9,i?MINT:TEXT);
        }
        text(12,212,"LENGTH",1,DIM,INK);number(58,212,g->u.coil.length,3,1,TEXT,INK);
        text(114,212,"LOOP",1,DIM,INK);number(148,212,g->u.coil.notes,3,1,ACCENT,INK);
    } else if(ex_kind==EX_STACK) {
        paint_fill(37,36,104,182,WIRE);paint_fill(39,37,100,180,BACK);
        for(unsigned i=0;i<180;++i)if(g->u.stack.cells[i])ex_tile(39+(int)(i%10)*10,37+(int)(i/10)*10,9,ex_colors[g->u.stack.cells[i]-1]);
        unsigned bits=extras_shape(g->u.stack.piece,g->u.stack.rotation);
        for(int y=0;y<4;++y)for(int x=0;x<4;++x)if(bits&(1U<<(y*4+x)))
            if(g->u.stack.y+y>=0)ex_tile(39+(g->u.stack.x+x)*10,37+(g->u.stack.y+y)*10,9,ex_colors[g->u.stack.piece]);
        text(158,48,"NEXT",1,DIM,INK);bits=extras_shape(g->u.stack.next,0);
        for(int y=0;y<4;++y)for(int x=0;x<4;++x)if(bits&(1U<<(y*4+x)))ex_tile(153+x*14,68+y*14,12,ex_colors[g->u.stack.next]);
        text(158,144,"LINES",1,DIM,INK);number(158,162,g->u.stack.lines,3,2,TEXT,INK);
    } else {
        paint_fill(25,38,190,173,SLATE);
        paint_fill(25,38,3,173,TEXT);paint_fill(212,38,3,173,TEXT);
        for(unsigned y=0;y<6;++y)for(unsigned x=0;x<3;++x)
            paint_fill(72+x*45,38+(y*32+g->u.race.road)%170,2,13,WIRE);
        for(unsigned i=0;i<8;++i)if(g->u.race.objects[i].active) {
            int x=g->u.race.objects[i].x,y=g->u.race.objects[i].y;
            if(y>=38 && y<192) {
                paint_fill((unsigned)x,(unsigned)y,16,22,g->u.race.objects[i].type?GREEN:AMBER);
                text((unsigned)x+5,(unsigned)y+7,g->u.race.objects[i].type?"F":"",1,INK,GREEN);
            }
        }
        paint_fill((unsigned)g->u.race.x,177,17,27,ACCENT);paint_fill((unsigned)g->u.race.x+3,181,11,6,TEXT);
        text(8,215,"FUEL",1,DIM,INK);paint_fill(40,214,100,6,WIRE);paint_fill(40,214,g->u.race.fuel/10,6,GREEN);
        text(160,215,"SPD",1,DIM,INK);number(186,215,g->u.race.speed,1,1,TEXT,INK);
    }
    if(g->mode!=EX_PLAY) {
        paint_fill(8,67,224,116,PANEL);
        const char *title=g->mode==EX_MENU?ex_names[ex_kind]:g->mode==EX_PAUSE?"PAUSED":g->mode==EX_WON?"COMPLETE":"GAME OVER";
        text(15,77,title,2,color,PANEL);
        static const char *const help1[]={"KNOB4 MOVE PADDLE","REPEAT THE LIT KEY SEQUENCE","LEFT PAIR  LEFT / UP","LEFT PAIR  MOVE LEFT / RIGHT","OUTER KEYS STEER"};
        static const char *const help2[]={"OUTER KEYS LAUNCH","FOUR OUTER WHITE KEYS","RIGHT PAIR DOWN / RIGHT","RIGHT PAIR ROTATE CW / CCW","INNER KEYS BOOST"};
        text(15,107,help1[ex_kind],1,TEXT,PANEL);text(15,123,help2[ex_kind],1,TEXT,PANEL);
        if(ex_kind==EX_STACK)text(15,139,"CENTRE WHITE KEY DROP",1,AMBER,PANEL);
        text(15,162,g->mode==EX_PAUSE?"PLAY RESUME / REC RESTART":"PLAY START",1,color,PANEL);
    }
    text(8,230,"PLAY PAUSE   HOLD HOME CHOOSER",1,DIM,INK);
    battery_draw(INK);
}
static void ex_switch(void)
{
    ex_band=ex_accum=ex_buttons=ex_keys=0;ex_time=fm1_millis();
    extras_audio_mode(0,0,0);
}
static void ex_control(unsigned kind)
{
    struct fm1_controls c;fm1_controls_read(&c);
    struct extras_game *g=&extras[kind];
    unsigned pressed=c.buttons&~ex_buttons,keys=ex_logical(kind,c.keys),down=ex_logical(kind,c.keys&~ex_keys);
    ex_buttons=c.buttons;ex_keys=c.keys;
    unsigned now=fm1_millis(),elapsed=now-ex_time;ex_time=now;
    if(pressed&BUTTON(HOME)) {g->mode=EX_MENU;ex_accum=0;}
    else if((pressed&BUTTON(REC)) && g->mode!=EX_MENU) {extras_start(kind);ex_accum=0;}
    else if(pressed&BUTTON(PLAY)) {
        if(g->mode==EX_PLAY)extras_pause(kind);
        else if(g->mode==EX_PAUSE)g->mode=EX_PLAY;
        else extras_start(kind);
        ex_accum=0;elapsed=0;
    }
    extras_input(kind,down,keys,c.encoders[5],now);
    if(g->mode==EX_PLAY) {
        /* Fixed 20ms simulation steps; cap recovery after a stalled control task. */
        ex_accum+=elapsed>100?100:elapsed;
        while(ex_accum>=20){extras_tick(kind,keys);ex_accum-=20;}
    } else ex_accum=0;
    unsigned value=kind==EX_COIL?g->u.coil.notes:kind==EX_AFTERBURN?g->u.race.speed:0;
    extras_audio_mode(kind+1,g->mode==EX_PLAY?1:g->mode>=EX_OVER?2:0,value);
    unsigned panel=BUTTON(HOME)|BUTTON(PLAY)|(g->mode==EX_MENU?0:BUTTON(REC));
    for(unsigned i=0;i<14;++i)fm1_led_set(i,!!(panel&(1U<<i)));
    for(unsigned i=0;i<27;++i) {
        unsigned lit=0;
        for(unsigned k=0;k<4;++k)if(i==ex_keys4[k]) {
            lit=kind==EX_ECHO ? (g->mode==EX_PLAY && (g->u.echo.show?!!(g->u.echo.lit&(1U<<k)):1)) : 1;
            if(kind==EX_COIL && g->mode==EX_PLAY) {
                unsigned head=g->u.coil.body[0],food=g->u.coil.food;
                lit=k==0?food%16<head%16:k==1?food/16<head/16:k==2?food/16>head/16:food%16>head%16;
            }
        }
        if(i==14 && (kind==EX_STACK || (kind==EX_RICOCHET&&g->u.ric.power)))lit=1;
        fm1_led_set(14+i,lit);
    }
    if(fm1_screen_pending()){fm1_control_request();return;}
    if(!ex_band){ex_picture=*g;ex_kind=kind;}
    unsigned started=fm1_millis();
    do {
        paint_rendering=1;paint_top=ex_band*PAINT_ROWS;paint_x=0;paint_end=240;
        ex_draw();paint_rendering=0;
        if(fm1_screen_submit(0,paint_top,240,PAINT_ROWS,paint_pixels,240*PAINT_ROWS))break;
        ex_band=(ex_band+1)%PAINT_BANDS;
    } while(ex_band && !fm1_screen_pending() && fm1_millis()-started<4);
    if(ex_band || fm1_screen_pending())fm1_control_request();
}
#ifdef FM1_OPEN_WEB
__attribute__((export_name("extras_state"))) struct extras_game *extras_state(unsigned kind) { return kind<EX_COUNT?&extras[kind]:0; }
__attribute__((export_name("extras_size"))) unsigned extras_size(void) { return sizeof(struct extras_game); }
__attribute__((export_name("extras_test_tick"))) void extras_test_tick(unsigned kind,unsigned held) { if(kind<EX_COUNT)extras_tick(kind,held); }
#endif
