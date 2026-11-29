/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "extras.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
void extras_sound(unsigned pitch,unsigned duration) { (void)pitch;(void)duration; }
static void ricochet(void)
{
    extras_start(EX_RICOCHET);struct extras_game *g=&extras[EX_RICOCHET];
    extras_input(EX_RICOCHET,0,0,1000,0);assert(g->u.ric.paddle==192);
    extras_input(EX_RICOCHET,0,0,-1000,0);assert(g->u.ric.paddle==8);
    extras_input(EX_RICOCHET,EX_A,0,0,0);assert(!g->u.ric.waiting);
    g->u.ric.balls[0]=(struct ex_ball){20*16,195*16,0,48,1};
    extras_tick(EX_RICOCHET,0);assert(g->u.ric.balls[0].dy<0);
    g->u.ric.balls[0]=(struct ex_ball){220*16,210*16,0,48,1};
    extras_tick(EX_RICOCHET,0);assert(g->u.ric.lives==2 && g->u.ric.waiting);
    g->u.ric.bricks[0]=2;g->u.ric.bricks[1]=1;
    g->u.ric.balls[0]=(struct ex_ball){20*16,44*16,0,32,1};
    extras_tick(EX_RICOCHET,0);assert(!g->u.ric.bricks[0]&&!g->u.ric.bricks[1]);assert(g->score>=20);
    g->u.ric.bricks[0]=3;g->u.ric.balls[0]=(struct ex_ball){20*16,44*16,0,32,1};
    extras_tick(EX_RICOCHET,0);assert(g->u.ric.balls[1].active && g->u.ric.balls[2].active);
    extras_input(EX_RICOCHET,EX_B,0,0,0);assert(g->u.ric.lives==3&&!g->u.ric.power);
    memset(g->u.ric.bricks,0,sizeof g->u.ric.bricks);extras_tick(EX_RICOCHET,0);assert(g->u.ric.wave==2);
    g->u.ric.lives=1;g->u.ric.waiting=0;memset(g->u.ric.balls,0,sizeof g->u.ric.balls);
    extras_tick(EX_RICOCHET,0);assert(g->mode==EX_OVER);
}
static void paddle(void)
{
    extras_start(EX_RICOCHET);struct extras_game *g=&extras[EX_RICOCHET];
    extras_input(EX_RICOCHET,0,0,1,100);assert(g->u.ric.paddle==104);
    extras_input(EX_RICOCHET,0,0,1,600);assert(g->u.ric.paddle==108);
    extras_input(EX_RICOCHET,0,0,1,660);assert(g->u.ric.paddle==122);
    extras_input(EX_RICOCHET,0,0,1,680);assert(g->u.ric.paddle==146);
    extras_input(EX_RICOCHET,0,0,-1,681);assert(g->u.ric.paddle==142);
    extras_input(EX_RICOCHET,0,0,-1,701);assert(g->u.ric.paddle==118);
    extras_input(EX_RICOCHET,0,0,-1,1000);assert(g->u.ric.paddle==114);
    struct extras_game stopped=*g;
    extras_input(EX_RICOCHET,0,0,0,1010);assert(!memcmp(g,&stopped,sizeof stopped));
    extras_input(EX_RICOCHET,0,0,127,1020);assert(g->u.ric.paddle==192);
    extras_input(EX_RICOCHET,0,0,-127,1021);assert(g->u.ric.paddle==8);
    extras_start(EX_RICOCHET);
    extras_input(EX_RICOCHET,0,0,2,100);assert(g->u.ric.paddle==128);
    extras_start(EX_RICOCHET);
    extras_input(EX_RICOCHET,0,0,1,UINT32_MAX-10);
    extras_input(EX_RICOCHET,0,0,1,9);assert(g->u.ric.paddle==128);
    extras_pause(EX_RICOCHET);g->mode=EX_PLAY;
    extras_input(EX_RICOCHET,0,0,1,10);assert(g->u.ric.paddle==132);
}
static void echo(void)
{
    extras_start(EX_ECHO);struct extras_game *g=&extras[EX_ECHO];
    for(unsigned round=1;round<=32;++round) {
        unsigned guard=0;while(g->u.echo.show && guard++<2000)extras_tick(EX_ECHO,0);
        assert(!g->u.echo.show);
        for(unsigned i=0;i<round;++i)extras_input(EX_ECHO,1U<<g->u.echo.pattern[i],0,0,0);
        assert(g->score==5*round*(round+1));
    }
    assert(g->mode==EX_WON);extras_start(EX_ECHO);g->u.echo.show=0;
    extras_input(EX_ECHO,1U<<((g->u.echo.pattern[0]+1)%4),0,0,0);assert(g->mode==EX_OVER);
}
static void coil(void)
{
    extras_start(EX_COIL);struct extras_game *g=&extras[EX_COIL];
    extras_input(EX_COIL,8,0,0,0);assert(g->u.coil.next==1); /* Reverse rejected. */
    extras_input(EX_COIL,1,0,0,0);extras_input(EX_COIL,8,0,0,0);assert(g->u.coil.next==0);
    g->u.coil.food=120;for(unsigned i=0;i<10;++i)extras_tick(EX_COIL,0);
    assert(g->u.coil.body[0]==120&&g->u.coil.length==4&&g->score==10&&g->u.coil.notes==1);
    for(unsigned i=0;i<100;++i)extras_tick(EX_COIL,0);assert(g->mode==EX_OVER);
    /* Moving into the departing tail is legal. */
    extras_start(EX_COIL);g->u.coil.length=4;g->u.coil.dir=0;g->u.coil.next=3;
    g->u.coil.body[0]=17;g->u.coil.body[1]=33;g->u.coil.body[2]=32;g->u.coil.body[3]=16;
    g->u.coil.food=200;for(unsigned i=0;i<10;++i)extras_tick(EX_COIL,0);assert(g->mode==EX_PLAY);
    /* Full board finishes without overrunning the body array. */
    extras_start(EX_COIL);g->u.coil.length=1;g->u.coil.body[0]=254;
    for(unsigned cell=0;cell<254;++cell)if(!extras_obstacle(cell))g->u.coil.body[g->u.coil.length++]=(uint16_t)cell;
    g->u.coil.food=255;for(unsigned i=0;i<10;++i)extras_tick(EX_COIL,0);
    assert(g->mode==EX_WON&&g->u.coil.length==252);
    extras_start(EX_COIL);g->u.coil.body[0]=50;g->u.coil.body[1]=49;g->u.coil.body[2]=48;
    for(unsigned i=0;i<10;++i)extras_tick(EX_COIL,0);assert(g->mode==EX_OVER);
}
static void stackfall(void)
{
    extras_start(EX_STACK);struct extras_game *g=&extras[EX_STACK];
    g->u.stack.piece=0;g->u.stack.rotation=0;g->u.stack.x=3;g->u.stack.y=0;
    memset(g->u.stack.cells+170,1,10);memset(g->u.stack.cells+173,0,4);
    extras_input(EX_STACK,EX_DROP,0,0,0);assert(g->u.stack.lines==1&&g->score>=100);
    assert(!g->u.stack.cells[173]);
    for(unsigned piece=0;piece<7;++piece)for(unsigned r=0;r<4;++r) {
        unsigned bits=extras_shape(piece,r),n=0;for(unsigned i=0;i<16;++i)n+=!!(bits&(1U<<i));assert(n==4);
    }
    memset(g->u.stack.cells,1,sizeof g->u.stack.cells);g->u.stack.y=-4;
    extras_input(EX_STACK,EX_DROP,0,0,0);assert(g->mode==EX_OVER);
}
static void afterburn(void)
{
    extras_start(EX_AFTERBURN);struct extras_game *g=&extras[EX_AFTERBURN];
    extras_tick(EX_AFTERBURN,EX_A|EX_LEFT);assert(g->u.race.x==106&&g->u.race.fuel==997&&g->u.race.speed==4);
    g->u.race.objects[0].active=1;g->u.race.objects[0].type=1;
    g->u.race.objects[0].x=106;g->u.race.objects[0].y=176;g->u.race.fuel=500;
    extras_tick(EX_AFTERBURN,0);assert(g->u.race.fuel==799&&!g->u.race.objects[0].active);
    g->u.race.objects[0].active=1;g->u.race.objects[0].type=0;g->u.race.objects[0].y=176;
    extras_tick(EX_AFTERBURN,0);assert(g->mode==EX_OVER);
    extras_start(EX_AFTERBURN);g->u.race.fuel=1;extras_tick(EX_AFTERBURN,0);assert(g->mode==EX_OVER);
}
int main(void)
{
    extras_init();ricochet();paddle();echo();coil();stackfall();afterburn();
    unsigned seed=1;
    for(unsigned kind=0;kind<EX_COUNT;++kind) {
        extras_start(kind);
        for(unsigned i=0;i<20000;++i) {
            seed=seed*1664525U+1013904223U;
            if(extras[kind].mode!=EX_PLAY)extras_start(kind);
            unsigned keys=(seed>>16)&31;
            extras_input(kind,keys,keys,(int)(seed%9)-4,0);extras_tick(kind,keys);
            assert(extras[kind].best>=extras[kind].score);
            assert(extras[kind].u.coil.length<=256 || kind!=EX_COIL);
        }
        extras_pause(kind);struct extras_game snapshot=extras[kind];
        extras_tick(kind,31);extras_input(kind,31,31,100,0);assert(!memcmp(&snapshot,&extras[kind],sizeof snapshot));
        unsigned best=extras[kind].best;extras_start(kind);assert(extras[kind].best==best);
    }
    puts("PASS five game rules, wins/losses, scoring, collisions, rotations, fuel, pause, best scores and 100000 stress steps");
}
