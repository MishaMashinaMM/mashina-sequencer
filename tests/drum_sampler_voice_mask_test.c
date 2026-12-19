/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#define UD_FADE_VOICES 4u
#include "../firmware/src/sampler_voice_mask.h"
int main(void){
    ud_voice_mask_t all=0,odd=0,even=0;
    for(unsigned i=0;i<UD_VOICES+UD_FADE_VOICES;i++){
        ud_voice_mask_t b=ud_voice_bit(i);assert(b);assert(!(all&b));all|=b;
        if(i&1u)odd|=b;else even|=b;
    }
    assert(all==UD_ALL_MASK);assert(!(odd&even));assert((odd|even)==all);
    assert((all&~odd)==even);assert((all&~even)==odd);
    for(unsigned i=0;i<UD_VOICES+UD_FADE_VOICES;i++){
        ud_voice_mask_t b=ud_lowest_bit(all);assert(b==ud_voice_bit(i));all^=b;
    }
    assert(!all);
    printf("PASS: %u sounding + %u fade slots encoded in %u-bit mask; partition, complement and bucket extraction\n",UD_VOICES,UD_FADE_VOICES,UD_MASK_BITS);
}
