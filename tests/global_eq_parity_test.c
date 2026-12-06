/* SPDX-License-Identifier: GPL-3.0-only
 * Compare exact samples and recursive state against the build 9 implementation,
 * including silent streams, zero/one-sample blocks, gain changes and bypass. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "track_eq_dsp.h"
void eq_ref_init(eq_dsp_t *);
void eq_ref_tick(eq_dsp_t *, const int8_t *, uint8_t);
void eq_ref_process(eq_dsp_t *, unsigned, int32_t *, unsigned);
int main(void)
{
    eq_dsp_t a={0},b={0};
    uint32_t seed=0x12345678u;
    eq_dsp_init(&a);eq_ref_init(&b);
    for(unsigned block=0;block<8192;++block){
        int8_t g[3]={(int8_t)((int)(block/11%31)-15),
                     (int8_t)((int)(block/17%31)-15),
                     (int8_t)((int)(block/23%31)-15)};
        if(block%97<10)g[block%3]=0;
        uint8_t on=block%131>=20;
        unsigned n=block%101==0?0:block%103==0?1:32;
        eq_dsp_tick(&a,g,on);eq_ref_tick(&b,g,on);
        for(unsigned stream=0;stream<EQ_STREAMS;++stream){
            int32_t x[32]={0},y[32]={0};
            for(unsigned i=0;i<n;++i){
                seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
                if((block+stream*7)%79<53)x[i]=(int32_t)(seed%2000001u)-1000000;
            }
            memcpy(y,x,sizeof x);
            eq_dsp_process(&a,stream,x,n);eq_ref_process(&b,stream,y,n);
            assert(!memcmp(x,y,sizeof x));
            assert(!memcmp(&a,&b,sizeof a));
        }
    }
    puts("PASS EQ bit-exact build 9 parity: 8192 blocks x 7 streams, all filter histories");
    return 0;
}
