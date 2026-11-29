/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#pragma once
#include <stdint.h>
enum { EX_RICOCHET, EX_ECHO, EX_COIL, EX_STACK, EX_AFTERBURN, EX_COUNT };
enum { EX_MENU, EX_PLAY, EX_PAUSE, EX_OVER, EX_WON };
enum { EX_LEFT=1, EX_RIGHT=2, EX_A=4, EX_B=8, EX_DROP=16 };
struct ex_ball { int x,y,dx,dy,active; };
struct extras_game {
    unsigned mode,score,best,ticks,seed;
    union {
        struct { int paddle; unsigned lives,wave,waiting,power; uint8_t bricks[40]; struct ex_ball balls[3]; unsigned knob_time; int knob_direction; } ric;
        struct { unsigned length,position,show,phase,wait,lit; uint8_t pattern[32]; } echo;
        struct { uint16_t body[256],food; unsigned length,dir,next,moved,notes; } coil;
        struct { uint8_t cells[180]; int x,y; unsigned piece,rotation,next,lines,fall,repeat; } stack;
        struct { int x; unsigned fuel,speed,spawn,road; struct { int x,y; unsigned type,active; } objects[8]; } race;
    } u;
};
extern struct extras_game extras[EX_COUNT];
void extras_init(void);
void extras_start(unsigned kind);
void extras_input(unsigned kind,unsigned pressed,unsigned held,int knob4,unsigned now);
void extras_tick(unsigned kind,unsigned held);
unsigned extras_shape(unsigned piece,unsigned rotation);
unsigned extras_obstacle(unsigned cell);
void extras_pause(unsigned kind);
