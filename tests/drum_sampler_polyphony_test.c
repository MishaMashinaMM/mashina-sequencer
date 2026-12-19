/* SPDX-License-Identifier: GPL-3.0-only
 * Host DSP verification, not a real-time FM1 benchmark.
 * Use the actual sampler renderer, cost accounting, MIDI routing and
 * native split, with synthetic PCM occupying all 32 sample slots. */
#include <assert.h>
#include <stdint.h>
#define FELUCCA_UNIFIED_DRUMS 1
#define FELUCCA_NO_SEQUENCER 1
#define UD_CLASSIC 1
#define MASHINA_HOST_TEST 1
static void ud_cm_receive(uint32_t ch,uint32_t cc,uint32_t v){(void)ch;(void)cc;(void)v;}
#define main hostsim_main
#include "hostsim.c"
#undef main

static uint8_t pcm[SMP_BANK_BYTES],header[SMP_HEADER];
static const uint8_t *sectors[SMP_BANK_SECTORS];
static ud_machine_t single,split;
static int32_t full[5][CTL],core0[5][CTL],core1[5][CTL];
static void bank(void){
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)sectors[i]=pcm+i*SMP_SECTOR;
    memcpy(header,SMP_MAGIC,4);smp_put32(header+4,SMP_VERSION);
    const unsigned len=8192u;
    smp_put32(header+12,len*SMP_SLOTS);
    for(unsigned i=0;i<SMP_SLOTS;i++){
        uint8_t *p=header+SMP_DESC+i*SMP_DESC_BYTES;
        smp_put32(p,i*len);smp_put32(p+4,len);smp_put32(p+8,22050);
        snprintf((char *)p+12,16,"SAMPLE %u",i+1);
        for(unsigned k=0;k<len;k++)pcm[SMP_HEADER+i*len+k]=(uint8_t)((k*7u+i*3u)%111u-55u);
    }
    assert(smp_metadata_valid(header));smp_play_bind(&ud_smp_bank,header,sectors);
    assert(ud_smp_bank.slot[31].len==len);
}
static void setup(unsigned effect){
    ud_init(&ud_device);ud_enable_tracks(&ud_device);ud_smp_flash_busy=ud_live_muted=0;
    for(unsigned g=0;g<UD_TRACKS;g++)for(unsigned p=0;p<UD_PADS;p++){
        ud_pad_t *pad=&ud_device.kit[g].pad[p];
        for(unsigned l=0;l<UD_LAYERS;l++){
            ud_layer_t *a=&pad->layer[l];
            a->enabled=1;a->kind=(g*UD_PADS+p+l)%SMP_SLOTS;
            a->level=35u;a->pan=(int8_t)((int)(p%5)*24-48);
            if(effect)a->fx[3]=30;
            if(effect==2)a->fx[0]=20,a->fx[1]=35,a->fx[2]=40;
        }
    }
}
static void fill(unsigned cap){
    ud_weighted_budget(&ud_device,cap,UD_VOICES,0);
    for(unsigned g=0;g<UD_TRACKS;g++)for(unsigned p=0;p<UD_PADS;p++)
        ud_hit_from(&ud_device,36+p,100,g+1u,g);
}
static ud_voice_t *slot(ud_machine_t *d,unsigned k){
    return k<UD_VOICES?&d->voice[k]:&d->tail[k-UD_VOICES];
}
static void parity(void){
    single=ud_device;split=ud_device;
    /* Include all four fade tails in the high end of the actual mask. */
    for(unsigned i=0;i<UD_FADE_VOICES;i++){
        single.tail[i]=single.voice[i];
        single.tail[i].active=1;single.tail[i].fade=UD_FADE_BLOCKS;
        split.tail[i]=single.tail[i];
    }
    single.voice[UD_VOICES-1u].wait=2;single.voice[UD_VOICES-1u].started=0;
    split.voice[UD_VOICES-1u]=single.voice[UD_VOICES-1u];
    uint32_t cost0=0;ud_voice_mask_t m=ud_split_mask_ex(&split,0,&cost0);
    assert(m&&m!=UD_ALL_MASK&&cost0);
    assert(!(m&ud_voice_bit(UD_VOICES-1u))); /* delayed hit stays on core 0 */
#if UD_VOICES+UD_FADE_VOICES>32u
    assert((m>>32)!=0); /* actual renderer assigns high-index work to core 1 */
#endif
    unsigned count=ud_render_fx(&single,full[0],full[1],full[2],full[3],full[4]);
    unsigned a=ud_render_range(&split,core0[0],core0[1],core0[2],core0[3],core0[4],UD_ALL_MASK&~m);
    unsigned b=ud_render_range(&split,core1[0],core1[1],core1[2],core1[3],core1[4],m);
    assert(a&&b&&count==a+b);
    for(unsigned bus=0;bus<5;bus++)for(unsigned k=0;k<CTL;k++)
        assert(full[bus][k]==core0[bus][k]+core1[bus][k]);
    assert(single.lfo_clock==split.lfo_clock);
    for(unsigned k=0;k<UD_VOICES+UD_FADE_VOICES;k++)
        assert(!memcmp(slot(&single,k),slot(&split,k),sizeof(ud_voice_t)));
    /* If the second core fails, only its assigned voices may be dropped. */
    ud_drop_mask(&split,m);
    for(unsigned k=0;k<UD_VOICES+UD_FADE_VOICES;k++){
        if(m&ud_voice_bit(k))assert(!slot(&split,k)->active);
        else assert(slot(&split,k)->active==slot(&single,k)->active);
    }
}
static void loud_sum(void){
    const int32_t values[]={INT32_MIN,-3000000,-2097153,-2097152,-2097151,-32768,-1,0,1,32767,2097151,2097152,3000000,INT32_MAX};
    const int32_t gains[]={0,1,2048,4095,4096};
    for(unsigned i=0;i<sizeof values/sizeof values[0];i++)for(unsigned j=0;j<sizeof gains/sizeof gains[0];j++)
        assert(master_scale_q12(values[i],gains[j])==(int32_t)(((int64_t)(values[i]>>2)*gains[j])>>10));
    setup(0);
    for(unsigned g=0;g<UD_TRACKS;g++){
        ud_device.tracks[g].level=127;
        for(unsigned p=0;p<UD_PADS;p++)for(unsigned l=0;l<UD_LAYERS;l++){
            ud_layer_t *a=&ud_device.kit[g].pad[p].layer[l];a->level=127;a->pan=0;
        }
    }
    for(unsigned i=0;i<SMP_SLOTS;i++)memset(pcm+SMP_HEADER+i*8192u,128,CTL*2u);
    ud_weighted_budget(&ud_device,UD_VOICES,UD_VOICES,0);
    for(unsigned g=0;g<UD_TRACKS;g++)for(unsigned p=0;p<UD_PADS;p++)
        ud_hit_from(&ud_device,36+p,127,g+1u,g);
    assert(ud_busy(&ud_device)==UD_VOICES);
    ud_render_fx(&ud_device,full[0],full[1],full[2],full[3],full[4]);
    int32_t sum=full[0][0];assert(sum<0);
    assert(master_scale_q12(sum,4096)==(sum&~3));
#if UD_VOICES==60u
    assert(sum<-2097152);
#endif
    printf("PASS: coherent full-level mix %d; exact master gain, no signed wrap before limiter\n",sum);
}
int main(void){
    bank();setup(0);
    assert(ud_hit_from(&ud_device,36,100,1,0)==2);
    assert(ud_hit_from(&ud_device,36,100,2,1)==2);
    assert(ud_busy(&ud_device)==4);
    ud_release_source(&ud_device,1,16);
    assert(ud_busy(&ud_device)==2);
    ud_panic(&ud_device);ud_device.tracks[1].rx=1;
    assert(ud_hit_from(&ud_device,36,100,1,0)==4);
    puts("PASS: independent MIDI channels, shared channel four-layer trigger, source-scoped release");
    unsigned peaks[3]={0};
    for(unsigned effect=0;effect<3;effect++){
        setup(effect);fill(UD_VOICES);
        unsigned expected=UD_VOICES*UD_COST_REF/(UD_COST_REF+effect);
        peaks[effect]=ud_busy(&ud_device);assert(peaks[effect]==expected);
        assert(ud_work(&ud_device)<=UD_VOICES*UD_COST_REF);
        if(effect==0)parity();
        if(effect==2){
            /* Parity over nonzero FX sends on every admitted voice. */
            single=ud_device;split=ud_device;
            ud_voice_mask_t mask=ud_split_mask(&split,0);
            assert(mask&&mask!=UD_ALL_MASK);
            ud_render_fx(&single,full[0],full[1],full[2],full[3],full[4]);
            ud_render_range(&split,core0[0],core0[1],core0[2],core0[3],core0[4],UD_ALL_MASK&~mask);
            ud_render_range(&split,core1[0],core1[1],core1[2],core1[3],core1[4],mask);
            for(unsigned bus=0;bus<5;bus++)for(unsigned k=0;k<CTL;k++)
                assert(full[bus][k]==core0[bus][k]+core1[bus][k]);
        }
        uint64_t energy=0,begin=now_ns();
        for(unsigned n=0;n<256;n++){
            ud_voice_mask_t mask=ud_split_mask(&ud_device,0);
            ud_render_range(&ud_device,core0[0],core0[1],core0[2],core0[3],core0[4],UD_ALL_MASK&~mask);
            ud_render_range(&ud_device,core1[0],core1[1],core1[2],core1[3],core1[4],mask);
            for(unsigned k=0;k<CTL;k++){
                int64_t x=(int64_t)core0[0][k]+core1[0][k];energy+=x<0?-x:x;
            }
        }
        double ns=(double)(now_ns()-begin)/(256u*CTL);assert(energy);
        printf("VOICE_PROBE ceiling=%u scenario=%u peak=%u cost=%u host_ns_per_sample=%.1f state_bytes=%u\n",
            UD_VOICES,effect,peaks[effect],UD_VOICES*UD_COST_REF/(UD_COST_REF+effect)*(UD_COST_REF+effect),ns,(unsigned)sizeof(ud_device));
    }
    setup(0);fill(16u);assert(ud_busy(&ud_device)==16u);
    ud_weighted_budget(&ud_device,8u,8u,1);assert(ud_busy(&ud_device)<=8u);
    loud_sum();
    printf("PASS: %u voice hardware ceiling; dry=%u distortion=%u all_sends=%u; split parity including all fade slots and failover; adaptive budget reductions\n",
        UD_VOICES,peaks[0],peaks[1],peaks[2]);
}
