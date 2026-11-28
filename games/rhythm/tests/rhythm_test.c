/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
static unsigned first_lane(unsigned mask) { unsigned lane=0; while (!(mask & (1U<<lane))) ++lane; return lane; }
int main(void)
{
    struct rh_game g;
    rh_init(&g); rh_start(&g);
    assert(g.mode==RH_PLAY && g.total>100 && g.total<200);
    unsigned first=rh_chart(g.song,0,0), lane=first_lane(first);
    rh_update(&g,rh_due(g.song,0),first); assert(g.perfect==1 && g.score==1000 && g.combo==1);
    rh_update(&g,rh_due(g.song,0),first); assert(g.perfect==1 && g.stray==1 && g.score==900);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)+RH_PERFECT_WINDOW,1U<<lane); assert(g.perfect==1);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)+RH_PERFECT_WINDOW+1,1U<<lane); assert(g.great==1);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)+RH_GREAT_WINDOW+1,1U<<lane); assert(g.good==1);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)+RH_WINDOW,1U<<lane); assert(g.good==1 && !g.miss);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)+RH_WINDOW+1,1U<<lane); assert(g.miss==1 && !g.good);
    rh_start(&g); rh_update(&g,rh_due(g.song,0)-RH_WINDOW,1U<<lane); assert(g.good==1);
    rh_start(&g); rh_update(&g,0,15); assert(!g.stray && !g.score);
    rh_start(&g); g.offset_ms=100;
    rh_update(&g,rh_due(g.song,0)+4410,first); assert(g.perfect==1);
    g.mode=RH_PAUSE; unsigned position=g.position, score=g.score;
    rh_update(&g,rh_end(g.song),15); assert(g.position==position && g.score==score && g.mode==RH_PAUSE);
    for (unsigned song=0;song<RH_SONGS;++song) for (unsigned hard=0;hard<2;++hard) {
        rh_init(&g); rh_select(&g,song); g.hard=hard; rh_start(&g);
        for (unsigned step=0;step<RH_STEPS;++step) rh_update(&g,rh_due(g.song,step),rh_chart(g.song,step,hard));
        rh_update(&g,rh_end(g.song),0);
        assert(g.mode==RH_RESULTS && g.perfect==g.total && !g.miss && !g.stray);
        assert(g.max_combo==g.total && g.score==g.total*1000 && rh_accuracy(&g)==1000);
        unsigned best=g.best; rh_start(&g); assert(g.best==best && !g.score && !g.combo);
    }
    rh_start(&g); rh_update(&g,rh_end(g.song),0);
    assert(g.miss==g.total && g.mode==RH_RESULTS && rh_accuracy(&g)==0);
    for (unsigned step=0;step<RH_STEPS-1;++step) assert(rh_due(g.song,step+1)>rh_due(g.song,step));
    assert(rh_chart(g.song,RH_STEPS,0)==0);
    rh_init(&g); rh_start(&g); rh_update(&g,rh_due(0,0),rh_chart(0,0,0));
    rh_update(&g,rh_end(0),0); unsigned saved=g.best;
    rh_select(&g,1); assert(!g.best); rh_select(&g,0); assert(g.best==saved);
    g.hard=1; rh_select(&g,0); assert(!g.best);
    rh_select(&g,RH_SONGS); assert(g.song==0);
    puts("PASS: timing boundaries, no double hits, stray penalties, calibration, pause, perfect full charts/chords, misses, results/retry");
    return 0;
}
