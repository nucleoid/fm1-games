/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "extras.h"
#include "extras_audio.h"
#include <string.h>
struct extras_game extras[EX_COUNT];
static unsigned ex_random(struct extras_game *g)
{
    g->seed=g->seed*1664525U+1013904223U; return g->seed>>8;
}
static int ex_clamp(int v,int lo,int hi) { return v<lo?lo:v>hi?hi:v; }
static void ex_score(struct extras_game *g,unsigned points)
{
    g->score+=points; if(g->score>g->best)g->best=g->score;
}
static void ex_end(struct extras_game *g)
{
    g->mode=EX_OVER; extras_sound(110,70);
}
unsigned extras_obstacle(unsigned cell) { return cell==51 || cell==60 || cell==195 || cell==204; }
static void ric_wave(struct extras_game *g)
{
    /* Orange explosive bricks clear adjacent bricks; cyan bricks award multiball. */
    for(unsigned i=0;i<40;++i)g->u.ric.bricks[i]=(i+g->u.ric.wave)%11==0?2:(i+g->u.ric.wave)%13==0?3:1;
    memset(g->u.ric.balls,0,sizeof g->u.ric.balls); g->u.ric.waiting=1;
}
static void coil_food(struct extras_game *g)
{
    unsigned first=ex_random(g)%256;
    for(unsigned n=0;n<256;++n) {
        unsigned cell=(first+n)%256,i=0;if(extras_obstacle(cell))continue;
        while(i<g->u.coil.length && g->u.coil.body[i]!=cell)++i;
        if(i==g->u.coil.length){g->u.coil.food=(uint16_t)cell;return;}
    }
    g->mode=EX_WON;
}
/* Seven tetrominoes, each encoded in a 4x4 bit mask. */
unsigned extras_shape(unsigned piece,unsigned rotation)
{
    static const uint16_t shapes[7]={0x00f0,0x0066,0x0072,0x0036,0x0063,0x0071,0x0074};
    unsigned bits=shapes[piece%7];
    if(piece==1)return bits;
    for(unsigned turn=0;turn<rotation%4;++turn) {
        unsigned next=0;
        for(unsigned y=0;y<4;++y)for(unsigned x=0;x<4;++x)
            if(bits&(1U<<(y*4+x)))next|=1U<<(x*4+3-y);
        bits=next;
    }
    return bits;
}
static int stack_fits(struct extras_game *g,int x,int y,unsigned rotation)
{
    unsigned bits=extras_shape(g->u.stack.piece,rotation);
    for(int row=0;row<4;++row)for(int col=0;col<4;++col)if(bits&(1U<<(row*4+col))) {
        int xx=x+col,yy=y+row;
        if(xx<0||xx>=10||yy>=18 || (yy>=0 && g->u.stack.cells[yy*10+xx]))return 0;
    }
    return 1;
}
static void stack_spawn(struct extras_game *g)
{
    g->u.stack.piece=g->u.stack.next; g->u.stack.next=ex_random(g)%7;
    g->u.stack.x=3;g->u.stack.y=0;g->u.stack.rotation=0;g->u.stack.fall=0;
    if(!stack_fits(g,3,0,0))ex_end(g);
}
static void stack_lock(struct extras_game *g)
{
    unsigned bits=extras_shape(g->u.stack.piece,g->u.stack.rotation),cleared=0;
    for(int y=0;y<4;++y)for(int x=0;x<4;++x)if(bits&(1U<<(y*4+x))) {
        int yy=g->u.stack.y+y;
        if(yy<0){ex_end(g);return;}
        g->u.stack.cells[yy*10+g->u.stack.x+x]=(uint8_t)(g->u.stack.piece+1);
    }
    for(int y=17;y>=0;--y) {
        unsigned full=1;for(unsigned x=0;x<10;++x)if(!g->u.stack.cells[y*10+x])full=0;
        if(full) {
            memmove(g->u.stack.cells+10,g->u.stack.cells,(unsigned)y*10);
            memset(g->u.stack.cells,0,10);++cleared;++y;
        }
    }
    if(cleared){g->u.stack.lines+=cleared;ex_score(g,100*cleared*cleared);extras_sound(660,35);}
    else extras_sound(180,8);
    stack_spawn(g);
}
void extras_start(unsigned kind)
{
    struct extras_game *g=&extras[kind];unsigned best=g->best,seed=g->seed;
    memset(g,0,sizeof *g);g->best=best;g->seed=seed?seed:731U+kind*997U;g->mode=EX_PLAY;
    if(kind==EX_RICOCHET){g->u.ric.paddle=100;g->u.ric.lives=3;g->u.ric.wave=1;ric_wave(g);}
    if(kind==EX_ECHO){g->u.echo.length=1;g->u.echo.show=1;g->u.echo.wait=30;g->u.echo.pattern[0]=(uint8_t)(ex_random(g)%4);}
    if(kind==EX_COIL){g->u.coil.length=3;g->u.coil.body[0]=136;g->u.coil.body[1]=135;g->u.coil.body[2]=134;g->u.coil.dir=g->u.coil.next=1;coil_food(g);}
    if(kind==EX_STACK){g->u.stack.next=ex_random(g)%7;stack_spawn(g);}
    if(kind==EX_AFTERBURN){g->u.race.x=110;g->u.race.fuel=1000;g->u.race.spawn=35;}
    extras_sound(440,15);
}
void extras_init(void)
{
    memset(extras,0,sizeof extras);
    for(unsigned i=0;i<EX_COUNT;++i){extras_start(i);extras[i].mode=EX_MENU;}
}
void extras_pause(unsigned kind)
{
    if(extras[kind].mode==EX_PLAY)extras[kind].mode=EX_PAUSE;
    if(kind==EX_RICOCHET)extras[kind].u.ric.knob_direction=0;
}
void extras_input(unsigned kind,unsigned pressed,unsigned held,int knob4,unsigned now)
{
    struct extras_game *g=&extras[kind];if(g->mode!=EX_PLAY)return;
    if(kind==EX_RICOCHET) {
        if(knob4) {
            int direction=knob4>0?1:-1;
            unsigned count=(unsigned)(knob4>0?knob4:-knob4),gain=4;
            if(direction==g->u.ric.knob_direction) {
                unsigned interval=(now-g->u.ric.knob_time)/count;
                gain=interval<=35?24:interval<=75?14:4;
            } else if(!g->u.ric.knob_direction && count>1)gain=count>=4?24:14;
            g->u.ric.paddle=ex_clamp(g->u.ric.paddle+knob4*(int)gain,8,192);
            g->u.ric.knob_time=now;g->u.ric.knob_direction=direction;
        }
        if((pressed&EX_A)&&g->u.ric.waiting) {
            g->u.ric.balls[0]=(struct ex_ball){(g->u.ric.paddle+20)*16,192*16,25,-45,1};
            g->u.ric.waiting=0;extras_sound(600,8);
        }
        if((pressed&EX_B)&&g->u.ric.power){--g->u.ric.power;g->u.ric.lives++;extras_sound(880,20);}
    } else if(kind==EX_ECHO && !g->u.echo.show) {
        for(unsigned key=0;key<4;++key)if(pressed&(1U<<key)) {
            g->u.echo.lit=1U<<key;g->u.echo.wait=12;extras_sound(330+key*110,25);
            if(key!=g->u.echo.pattern[g->u.echo.position]){ex_end(g);break;}
            if(++g->u.echo.position==g->u.echo.length) {
                ex_score(g,g->u.echo.length*10);
                if(g->u.echo.length==32){g->mode=EX_WON;break;}
                g->u.echo.pattern[g->u.echo.length++]=(uint8_t)(ex_random(g)%4);
                g->u.echo.show=1;g->u.echo.phase=0;g->u.echo.position=0;g->u.echo.wait=40;break;
            }
        }
    } else if(kind==EX_COIL) {
        for(unsigned i=0;i<4;++i)if(pressed&(1U<<i)) {
            /* At most one turn per movement; reject reversal into the neck. */
            if(((i+2)%4)!=g->u.coil.dir && g->u.coil.next==g->u.coil.dir){g->u.coil.next=i;break;}
        }
    } else if(kind==EX_STACK) {
        int move=!!(pressed&EX_RIGHT)-!!(pressed&EX_LEFT);
        if(move && stack_fits(g,g->u.stack.x+move,g->u.stack.y,g->u.stack.rotation))g->u.stack.x+=move;
        if(pressed&(EX_A|EX_B)) {
            unsigned r=(g->u.stack.rotation+((pressed&EX_A)?1:3))%4;
            static const int kicks[]={0,-1,1,-2,2};
            for(unsigned i=0;i<5;++i)if(stack_fits(g,g->u.stack.x+kicks[i],g->u.stack.y,r)) {
                g->u.stack.x+=kicks[i];g->u.stack.rotation=r;extras_sound(440,5);break;
            }
        }
        if(pressed&EX_DROP) {
            while(stack_fits(g,g->u.stack.x,g->u.stack.y+1,g->u.stack.rotation)){g->u.stack.y++;ex_score(g,2);}
            stack_lock(g);
        }
        if(!(held&(EX_LEFT|EX_RIGHT)))g->u.stack.repeat=0;
    }
}
static void ric_tick(struct extras_game *g)
{
    unsigned alive=0;
    for(unsigned b=0;b<3;++b) {
        struct ex_ball *ball=&g->u.ric.balls[b];if(!ball->active)continue;
        int oldy=ball->y;ball->x+=ball->dx;ball->y+=ball->dy;
        if(ball->x<10*16){ball->x=10*16;ball->dx=-ball->dx;}
        if(ball->x>230*16){ball->x=230*16;ball->dx=-ball->dx;}
        if(ball->y<35*16){ball->y=35*16;ball->dy=-ball->dy;}
        int x=ball->x/16,y=ball->y/16;
        if(ball->dy>0 && oldy<196*16 && y>=196 && x>=g->u.ric.paddle-2 && x<=g->u.ric.paddle+42) {
            ball->y=195*16;ball->dy=-45-(int)(g->u.ric.wave<8?g->u.ric.wave:8)*3;
            ball->dx=(x-g->u.ric.paddle-20)*3;if(ball->dx<8&&ball->dx>-8)ball->dx=12;
            extras_sound(320,5);
        }
        if(y>211){ball->active=0;continue;}
        if(x>=12 && x<228 && y>=45 && y<105) {
            unsigned col=(unsigned)(x-12)/27,row=(unsigned)(y-45)/12,at=row*8+col;
            if(g->u.ric.bricks[at]) {
                unsigned type=g->u.ric.bricks[at];g->u.ric.bricks[at]=0;ex_score(g,10);ball->dy=-ball->dy;
                if(type==2)for(unsigned i=0;i<40;++i) {
                    int dx=(int)(i%8)-(int)col,dy=(int)(i/8)-(int)row;
                    if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1&&g->u.ric.bricks[i]){g->u.ric.bricks[i]=0;ex_score(g,10);}
                }
                if(type==3) {
                    for(unsigned i=0;i<3;++i)if(!g->u.ric.balls[i].active){g->u.ric.balls[i]=*ball;g->u.ric.balls[i].dx=i==1?-35:35;}
                    g->u.ric.power=1;
                }
                extras_sound(type==1?550:880,10);
            }
        }
        ++alive;
    }
    if(!g->u.ric.waiting && !alive) {
        if(!--g->u.ric.lives){ex_end(g);return;}g->u.ric.waiting=1;extras_sound(150,30);
    }
    unsigned left=0;for(unsigned i=0;i<40;++i)left+=!!g->u.ric.bricks[i];
    if(!left){++g->u.ric.wave;ex_score(g,100);ric_wave(g);extras_sound(990,40);}
}
void extras_tick(unsigned kind,unsigned held)
{
    struct extras_game *g=&extras[kind];if(g->mode!=EX_PLAY)return;++g->ticks;
    if(kind==EX_RICOCHET)ric_tick(g);
    if(kind==EX_ECHO) {
        if(g->u.echo.wait){--g->u.echo.wait;return;}
        g->u.echo.lit=0;
        if(g->u.echo.show) {
            if(!g->u.echo.phase) {
                unsigned key=g->u.echo.pattern[g->u.echo.position];g->u.echo.lit=1U<<key;
                extras_sound(330+key*110,35);g->u.echo.wait=24;g->u.echo.phase=1;
            } else {
                g->u.echo.phase=0;g->u.echo.wait=12;
                if(++g->u.echo.position==g->u.echo.length){g->u.echo.show=0;g->u.echo.position=0;}
            }
        }
    }
    if(kind==EX_COIL) {
        unsigned period=10-(g->score/50<6?g->score/50:6);
        if(++g->u.coil.moved<period)return;g->u.coil.moved=0;
        unsigned dir=g->u.coil.next,head=g->u.coil.body[0];int x=(int)(head%16),y=(int)(head/16);
        x+=dir==1?1:dir==3?-1:0;y+=dir==2?1:dir==0?-1:0;
        if(x<0||x>=16||y<0||y>=16){ex_end(g);return;}
        unsigned cell=(unsigned)(y*16+x),eat=cell==g->u.coil.food;
        if(extras_obstacle(cell)){ex_end(g);return;}
        for(unsigned i=0;i<g->u.coil.length-(eat?0:1);++i)if(g->u.coil.body[i]==cell){ex_end(g);return;}
        if(eat){++g->u.coil.length;++g->u.coil.notes;ex_score(g,10);extras_sound(660,15);}
        memmove(g->u.coil.body+1,g->u.coil.body,(g->u.coil.length-1)*sizeof(uint16_t));
        g->u.coil.body[0]=(uint16_t)cell;g->u.coil.dir=dir;
        if(eat)coil_food(g);
    }
    if(kind==EX_STACK) {
        if(held&(EX_LEFT|EX_RIGHT)) {
            if(++g->u.stack.repeat>=10 && g->u.stack.repeat%3==1) {
                int dx=!!(held&EX_RIGHT)-!!(held&EX_LEFT);
                if(stack_fits(g,g->u.stack.x+dx,g->u.stack.y,g->u.stack.rotation))g->u.stack.x+=dx;
            }
        } else g->u.stack.repeat=0;
        unsigned period=32-(g->u.stack.lines<28?g->u.stack.lines:28);
        if(++g->u.stack.fall>=period) {
            g->u.stack.fall=0;
            if(stack_fits(g,g->u.stack.x,g->u.stack.y+1,g->u.stack.rotation))++g->u.stack.y;
            else stack_lock(g);
        }
    }
    if(kind==EX_AFTERBURN) {
        unsigned boost=!!(held&EX_A);g->u.race.speed=2+g->score/500+boost*2;if(g->u.race.speed>8)g->u.race.speed=8;
        g->u.race.x=ex_clamp(g->u.race.x+(!!(held&EX_RIGHT)-!!(held&EX_LEFT))*4,29,193);
        unsigned cost=boost?3:1;
        if(g->u.race.fuel<=cost){g->u.race.fuel=0;ex_end(g);return;}g->u.race.fuel-=cost;
        g->u.race.road=(g->u.race.road+g->u.race.speed)%32;
        ex_score(g,boost?2:1);
        if(!--g->u.race.spawn) {
            g->u.race.spawn=24;
            for(unsigned i=0;i<8;++i)if(!g->u.race.objects[i].active) {
                g->u.race.objects[i].active=1;g->u.race.objects[i].y=30;
                g->u.race.objects[i].x=38+(int)(ex_random(g)%4)*45;
                g->u.race.objects[i].type=ex_random(g)%5==0;break;
            }
        }
        for(unsigned i=0;i<8;++i)if(g->u.race.objects[i].active) {
            int x=g->u.race.objects[i].x,y=(g->u.race.objects[i].y+=(int)g->u.race.speed);
            int gap=x-g->u.race.x;if(gap<0)gap=-gap;
            if(y>156 && y<199 && gap<17) {
                if(!g->u.race.objects[i].type){ex_end(g);return;}
                g->u.race.fuel+=300;if(g->u.race.fuel>1000)g->u.race.fuel=1000;
                g->u.race.objects[i].active=0;extras_sound(880,20);
            } else if(y>=202) {
                if(!g->u.race.objects[i].type){ex_score(g,gap<30?50:10);if(gap<30)extras_sound(660,8);}
                g->u.race.objects[i].active=0;
            }
        }
    }
}
