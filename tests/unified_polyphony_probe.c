/* SPDX-License-Identifier: GPL-3.0-only
 * Host relative cost only, never hardware real-time certification.
 * Exercise the actual mix_block and all shared FX, with governor cap
 * explicitly fixed so saturation and steals can be measured. */
#define FELUCCA_UNIFIED_DRUMS 1
#define main hostsim_main
#include "hostsim.c"
#undef main
static const uint8_t models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
static const uint8_t kinds[][4]={{DV_HATO,DV_TOM,DV_SNARE,DV_BELL},{DLAB_CRASH,DLAB_HEAVY_SNARE,DLAB_KICK,DLAB_TOM},{AC_SNARE,AC_RIDE_BELL,AC_CRASH,AC_KICK},{0,6,8,11}};
int main(int argc,char **argv){
    if(argc!=3)return 2;
    uint32_t scenario=atoi(argv[1]),wet_on=atoi(argv[2]);
    if(scenario>4||wet_on>1)return 2;
    host_tracks_init();ud_init(&ud_device);sys_load=LOAD_FULL;mc_host=1;gov_cap=UD_VOICES;
    for(uint32_t p=0;p<UD_PADS;++p)for(uint32_t j=0;j<2;++j){
        uint32_t m=scenario<4?scenario:(p+j)%4;
        ud_layer_t *l=&ud_device.kit.pad[p].layer[j];
        ud_layer_init(l,models[m],kinds[m][(p+j)%4]);
        l->pan=(int8_t)((p%5)*24-48);l->level=90;
        if(wet_on){l->fx[0]=30;l->fx[1]=45;l->fx[2]=55;l->fx[3]=35;}
    }
    uint64_t total=0,peak_ns=0,energy=0;uint32_t peak=0,peak_tails=0,peak_split=0,over=0,hits=0;
    int32_t out[2*CTL];uint32_t blocks=FS*3u/CTL;
    for(uint32_t b=0;b<blocks;++b){
        uint64_t begin=now_ns();
        /* Full overlap on the first block; then four doubled pads every
         * ~16 ms for two seconds, one second of tail recovery. */
        if(b==0){for(uint32_t p=0;p<UD_PADS;++p){ud_hit(&ud_device,36+p,112);hits++;}}
        else if(b<FS*2u/CTL&&b%22u==0){for(uint32_t h=0;h<4;++h){ud_hit(&ud_device,36+(b/22+h*3)%UD_PADS,100+h*7);hits++;}}
        uint32_t busy=ud_busy(&ud_device),tail=0;
        if(busy>peak)peak=busy;if(busy>UD_VOICES)over++;
        for(uint32_t k=0;k<UD_FADE_VOICES;++k)tail+=!!ud_device.tail[k].active;
        if(tail>peak_tails)peak_tails=tail;
        mix_block(out,CTL);
        ud_voice_mask_t mask=ud_mc_last;uint32_t split=0;while(mask){split+=mask&1u;mask>>=1;}if(split>peak_split)peak_split=split;
        uint64_t ns=now_ns()-begin;total+=ns;if(ns>peak_ns)peak_ns=ns;
        for(uint32_t k=0;k<2*CTL;++k)energy+=out[k]<0?-(int64_t)out[k]:out[k];
    }
    printf("PROBE voices=%u model=%u fx=%u hits=%u peak=%u fade=%u core1_peak=%u steals=%u hard_steals=%u over=%u machine_bytes=%u host_ns_per_sample=%.2f peak_host_us=%.2f energy=%llu\n",
       UD_VOICES,scenario,wet_on,hits,peak,peak_tails,peak_split,ud_device.stolen,ud_device.hard_steals,over,(unsigned)sizeof(ud_device),(double)total/(blocks*CTL),(double)peak_ns/1000.0,(unsigned long long)energy);
    return peak!=UD_VOICES||over||!peak_split||!energy;
}
