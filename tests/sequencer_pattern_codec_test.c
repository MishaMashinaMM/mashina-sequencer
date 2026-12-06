/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../firmware/src/sequencer_pattern_codec.h"
static sq_pat_t p,q;
static uint8_t buf[SQ_CODE_MAX],again[SQ_CODE_MAX],bad[SQ_CODE_MAX];
static uint32_t rng=0x53123456u;
static uint32_t rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
static void init(uint32_t len){memset(&p,0,sizeof p);p.used=1;p.len=len;memcpy(p.name,"ABCDEFGHIJ",10);}
static uint32_t roundtrip(void){
    sq_code_plan_t plan;assert(sq_code_plan(&p,&plan));
    uint32_t n=sq_code_encode(&p,buf,sizeof buf);assert(n==plan.bytes);
    assert(!sq_code_encode(&p,again,n-1));assert(sq_code_decode(&q,buf,n));
    assert(!memcmp(&p,&q,sizeof p));assert(sq_code_encode(&q,again,sizeof again)==n);assert(!memcmp(buf,again,n));
    assert(!sq_code_decode(&q,buf,n-1));assert(!sq_code_decode(&q,buf,n+1));return n;
}
int main(void){
    init(32);assert(roundtrip()==18&&buf[5]==SQ_CODE_SPARSE);
    for(uint32_t j=0;j<20;j++)p.hit[j%16][(j*7)%32]=(sq_hit_t){(uint8_t)(1+j*5),(int8_t)(j-10),(int8_t)(j-10),2};
    assert(roundtrip()==98&&buf[5]==SQ_CODE_SPARSE);
    printf("20 customized hits, 10-character name: %u B; 505 records: %u B; remaining before outer records/songs: %u B\n",98u,505u*98u,81920u-505u*98u);
    init(16);for(uint32_t pad=0;pad<16;pad++)for(uint32_t st=0;st<16;st++)p.hit[pad][st].vel=128;
    assert(roundtrip()==50&&buf[5]==SQ_CODE_MAP16);
    init(32);for(uint32_t pad=0;pad<16;pad++)for(uint32_t st=0;st<32;st++)p.hit[pad][st].vel=128;
    assert(roundtrip()==82&&buf[5]==SQ_CODE_MAP32);
    p.hit[15][31]=(sq_hit_t){100,-50,24,2};assert(roundtrip()==86);
    p.len=1;assert(roundtrip()==86&&buf[5]==SQ_CODE_MAP32);
    init(32);for(uint32_t pad=0;pad<16;pad++)for(uint32_t st=0;st<32;st++)p.hit[pad][st]=(sq_hit_t){1,50,-24,1};
    assert(roundtrip()==2066&&buf[5]==SQ_CODE_SPARSE);
    memcpy(bad,buf,2066);memcpy(bad+22,bad+18,4);assert(!sq_code_decode(&q,bad,2066));
    memcpy(bad,buf,2066);bad[21]|=0xc0;assert(!sq_code_decode(&q,bad,2066));
    init(32);p.hit[0][0]=(sq_hit_t){128,0,0,0};p.hit[0][1]=(sq_hit_t){100,0,0,0};p.hit[15][31]=(sq_hit_t){127,-50,-24,2};
    assert(roundtrip()==30);p.len=1;assert(roundtrip()==30);
    /* Fuzz all densities and all lengths with meaningful per-hit overrides. */
    for(uint32_t n=0;n<2000;n++){
        init(1+rnd()%32);uint32_t density=rnd()%101,def=rnd()%101;
        for(uint32_t pad=0;pad<16;pad++)for(uint32_t st=0;st<32;st++)if(rnd()%100<density){
            sq_hit_t *h=&p.hit[pad][st];h->vel=128;
            if(rnd()%100>=def){h->vel=1+rnd()%128;h->timing=(int32_t)(rnd()%101)-50;h->pitch=(int32_t)(rnd()%49)-24;h->layer=rnd()%3;}
        }
        roundtrip();
    }
    puts("PASS: adaptive pattern codec, 32 steps, all parameter extremes, exact size, hidden hits, malformed records and 2000 randomized roundtrips");
    return 0;
}
