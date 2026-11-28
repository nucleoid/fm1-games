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
    rh_audio_reset(); rh_audio_command(0,1,0); assert(!render());
    rh_audio_command(1,2,0); assert(rh_audio_position(2)==0); assert(render());
    assert(rh_audio_position(2)==128);
    for(unsigned i=0;i<100;++i) render();
    assert(rh_audio_position(2)==101*128);
    unsigned held=rh_audio_position(2); rh_audio_command(0,2,0);
    for(unsigned i=0;i<30;++i) render();
    assert(rh_audio_position(2)==held && !render());
    rh_audio_command(1,2,0); render(); assert(rh_audio_position(2)==held+128);
    rh_audio_command(1,3,0); assert(rh_audio_position(3)==0); render(); assert(rh_audio_position(3)==128);
    unsigned hashes[RH_SONGS];
    for(unsigned song=0;song<RH_SONGS;++song) {
        unsigned epoch=10+song, audible=0, hash=2166136261U;
        rh_audio_command(1,epoch,song); assert(rh_audio_position(epoch)==0);
        while(rh_audio_position(epoch)<rh_end(song)) {
            audible+=!!render(); hash=(hash^(unsigned)pcm[0])*16777619U;
            if(rh_audio_position(epoch)%1024==0) rh_audio_feedback(RH_PERFECT);
        }
        assert(audible>10000 && rh_audio_position(epoch)==rh_end(song));
        hashes[song]=hash;
        for(unsigned previous=0;previous<song;++previous) assert(hashes[previous]!=hash);
        rh_audio_command(0,epoch,song); for(unsigned i=0;i<100;++i) render(); assert(!render());
    }
    puts("PASS: exact sample clock, pause/resume/restart, full-track non-clipping stereo audio, feedback, natural end/silence");
    return 0;
}
