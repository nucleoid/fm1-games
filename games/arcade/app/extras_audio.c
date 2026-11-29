/* SPDX-License-Identifier: GPL-3.0-only WITH GPL-3.0-linking-exception */
#include "extras_audio.h"
/* One atomic command per voice. The audio ISR owns oscillators and sample clocks. */
static volatile uint32_t cue,setting;
static uint32_t seen,phase,bass_phase,loop_phase,clock;
static unsigned remaining,total,increment;
static const uint16_t loop_hz[8] FM1_AUDIO_DATA={220,247,262,294,330,349,392,440};
void extras_sound(unsigned pitch,unsigned duration)
{
    cue = ((cue+0x100000U)&0xfff00000U) | ((duration&255U)<<12) | (pitch&4095U);
}
void extras_audio_mode(unsigned game,unsigned playing,unsigned value)
{
    setting = game | (playing<<4) | ((value&255U)<<8);
}
void extras_audio_reset(void)
{
    cue=setting=seen=phase=bass_phase=loop_phase=clock=remaining=total=increment=0;
}
FM1_AUDIO_CODE void extras_audio_render(int32_t *output)
{
    uint32_t command=cue,mode=setting;
    if (command!=seen) {
        seen=command; remaining=total=((command>>12)&255U)*220U;
        increment=(command&4095U)*97392U; phase=0;
    }
    unsigned playing=(mode>>4)&3U,game=mode&15U,value=mode>>8;
    for (unsigned i=0;i<FM1_BLOCK_FRAMES;++i) {
        int sample=0;
        if (playing && remaining) {
            phase+=increment;
            int tri=(int)(phase>>21); if(tri>=1024)tri=2047-tri;
            unsigned age=total-remaining,env=remaining<256?remaining:256;
            if(age<128)env=age*2;
            sample=(tri-512)*(int)env*4; --remaining;
        }
        if (playing==1 && game==3 && value) {
            /* Coil's growing loop uses an exact 11025-sample eighth-note grid. */
            unsigned step=clock/11025U;
            unsigned hz=loop_hz[step%(value<8?value:8)];
            loop_phase+=hz*97392U;
            unsigned env=11025U-clock%11025U;
            sample+=((loop_phase&0x80000000U)?1:-1)*(int)env*10;
            clock=(clock+1)%(11025U*8U);
        }
        if(playing==1 && game==5) {
            bass_phase+=(70U+value*8U)*97392U;
            sample+=((int)(bass_phase>>22)-512)*100;
        }
        output[2*i]=output[2*i+1]=sample;
    }
}
