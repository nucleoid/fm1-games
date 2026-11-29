/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "fm1.h"
#define FM1_SCAN_BARRIER() ((void)0)
#include "../games/arcade/app/board/fm1_input.h"
#include <assert.h>
#include <stdio.h>
static void phase(unsigned encoder,unsigned value)
{
    for(unsigned wire=0;wire<2;++wire) {
        unsigned pin=fm1_encoder_pin[encoder][wire],mask=1U<<(pin&15);
        if(value&(2U>>wire))fm1_in.rows[pin>>4]|=mask;
        else fm1_in.rows[pin>>4]&=~mask;
    }
    fm1_scan_decode();
}
static void cycle(unsigned encoder,int direction,int stable)
{
    static const unsigned forward[]={1,3,2,0},reverse[]={2,3,1,0};
    for(unsigned i=0;i<4;++i) {
        unsigned p=direction>0?forward[i]:reverse[i];phase(encoder,p);
        if(stable)phase(encoder,p);
    }
}
int main(void)
{
    memset(&fm1_in,0,sizeof fm1_in);memset(fm1_in.phase,255,sizeof fm1_in.phase);
    fm1_scan_decode();
    for(unsigned e=0;e<FM1_NENC;++e) {
        cycle(e,1,0);assert(fm1_in.enc_steps[e]==1); /* No repeated sample at rest. */
        for(unsigned i=0;i<30;++i)cycle(e,1,0);assert(fm1_in.enc_steps[e]==31);
        cycle(e,-1,0);assert(fm1_in.enc_steps[e]==30);
        cycle(e,-1,1);assert(fm1_in.enc_steps[e]==29);
        for(unsigned i=0;i<8;++i){phase(e,1);phase(e,0);}assert(fm1_in.enc_steps[e]==29);
        phase(e,3);phase(e,0);assert(fm1_in.enc_steps[e]==29); /* Invalid diagonal. */
        cycle(e,1,0);assert(fm1_in.enc_steps[e]==30);
        fm1_in.enc_steps[e]=32767;cycle(e,1,0);assert(fm1_in.enc_steps[e]==32767);
        fm1_in.enc_steps[e]=-32768;cycle(e,-1,0);assert(fm1_in.enc_steps[e]==-32768);
    }
    puts("PASS all seven encoders: continuous fast cycles, slow cycles, reversals, bounce, invalid transitions and saturation");
}
