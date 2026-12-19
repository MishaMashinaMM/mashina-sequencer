/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#define SMP_EXPANDED_HOST_TEST 1
#include "../firmware/src/drum_smp_bank.h"
#include "../firmware/src/drum_smp_play.h"
static uint8_t raw[SMP_BANK_BYTES];
int main(void){
    uint8_t *h=raw;const uint8_t *p[SMP_BANK_SECTORS];
    const uint32_t n=SMP_DATA_BYTES;
    _Static_assert(SMP_BANK_SECTORS==120u,"expanded host map");
    smp_put32(h+12,n);uint8_t *d=h+SMP_DESC+(SMP_SLOTS-1u)*SMP_DESC_BYTES;
    smp_put32(d+4,n);smp_put32(d+8,16000);memcpy(d+12,"LONG SLOT 32",12);
    memset(raw+SMP_HEADER,100,n);
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)p[i]=raw+i*SMP_SECTOR;
    smp_play_bank_t bank;smp_play_bind(&bank,h,p);
    assert(bank.slot[SMP_SLOTS-1u].len==n);
    smp_voice_t v;assert(sizeof(v)==16);assert(!smp_voice_start(&bank,&v,0,4096,16000));
    assert(smp_voice_start(&bank,&v,SMP_SLOTS-1u,4096,16000));
    for(unsigned i=0;i<n;i++){int32_t out;int active=smp_voice_render(&bank,&v,&out,1);assert(out==25600);assert(active==(i+1<n));}
    assert(smp_voice_start(&bank,&v,SMP_SLOTS-1u,8192,16000));
    for(unsigned i=0;i<n/2;i++){int32_t out;int active=smp_voice_render(&bank,&v,&out,1);assert(out==25600);assert(active==(i+1<n/2));}
    /* Exercise each supported rate at the actual 44.1 kHz render rate.
     * Use a full bank to check that low-rate playback survives the longest
     * possible duration, including the interpolated final frame. */
    const uint32_t rates[]={8000,11025,16000,22050,32000};
    for(unsigned r=0;r<5;r++){
        smp_put32(d+8,rates[r]);assert(smp_metadata_valid(h));
        smp_play_bind(&bank,h,p);assert(bank.slot[SMP_SLOTS-1u].rate==rates[r]);
        assert(smp_voice_start(&bank,&v,SMP_SLOTS-1u,4096,44100));
        const uint32_t expected=(uint32_t)((((uint64_t)n<<13)+v.step-1u)/v.step);
        uint32_t rendered=0;
        do {
            int32_t out;
            int active=smp_voice_render(&bank,&v,&out,1);
            assert(out>=0&&out<=25600);
            ++rendered;
            assert(rendered<=expected);
            if(!active)break;
        }while(1);
        assert(rendered==expected);
    }
    smp_put32(d+8,44100);assert(!smp_metadata_valid(h));
    puts("PASS: all five sample rates at 44.1 kHz, full-bank duration, unsupported rate rejected");
    printf("PASS: slot 32 full %u-byte sample, >65535 frames, exact normal/double speed duration\n",n);
}
