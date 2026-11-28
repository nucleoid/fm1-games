/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "rhythm_audio.h"
#include "rhythm.h"
#include <assert.h>
#include <stdio.h>
static int32_t pcm[FM1_BLOCK_WORDS];
static unsigned render(void)
{
    unsigned nonzero=0; rh_audio_render(pcm);
    for (unsigned i=0;i<FM1_BLOCK_WORDS;i+=2) {
        assert(pcm[i]==pcm[i+1] && pcm[i]>-3000000 && pcm[i]<3000000);
        nonzero|=(unsigned)pcm[i];
    }
    return nonzero;
}
int main(void)
{
    rh_audio_reset(); rh_audio_command(0,1); assert(!render());
    rh_audio_command(1,2); assert(rh_audio_position(2)==0); assert(render());
    assert(rh_audio_position(2)==128);
    for(unsigned i=0;i<100;++i) render();
    assert(rh_audio_position(2)==101*128);
    unsigned held=rh_audio_position(2); rh_audio_command(0,2);
    for(unsigned i=0;i<30;++i) render();
    assert(rh_audio_position(2)==held && !render());
    rh_audio_command(1,2); render(); assert(rh_audio_position(2)==held+128);
    rh_audio_command(1,3); assert(rh_audio_position(3)==0); render(); assert(rh_audio_position(3)==128);
    unsigned audible=0;
    while(rh_audio_position(3)<RH_END) {
        audible+=!!render();
        if(rh_audio_position(3)%1024==0) rh_audio_feedback(RH_PERFECT);
    }
    assert(audible>10000 && rh_audio_position(3)==RH_END);
    rh_audio_command(0,3); for(unsigned i=0;i<100;++i) render(); assert(!render());
    puts("PASS: exact sample clock, pause/resume/restart, full-track non-clipping stereo audio, feedback, natural end/silence");
    return 0;
}
