/* SPDX-License-Identifier: GPL-3.0-only
 * Mixed percussion polyphony and host cost diagnostic. Run every scenario
 * in a fresh process. mc_host executes core 1's tasks serially, NOT in parallel.
 * Never interpret these elapsed times as physical FM1 load.
 */
#define main hostsim_main
#include "hostsim.c"
#undef main

static const uint8_t models[4]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
static const uint8_t notes[4][12]={
    {36,38,39,42,46,45,37,47,41,40,43,44},
    {36,37,38,39,40,41,42,43,44,45,46,47},
    {36,38,37,39,40,41,42,43,44,45,46,47},
    {36,37,38,39,40,41,42,43,44,45,46,47}
};
static uint32_t count_active(const track_t *t)
{
    uint32_t n=0;
    for(uint32_t v=0;v<NVOICE;++v)n+=t->v[v].active!=0;
    return n;
}
int main(int argc,char **argv)
{
    if(argc!=3)return 2;
    uint32_t dual=(uint32_t)atoi(argv[1]), scenario=(uint32_t)atoi(argv[2]);
    if(dual>1||scenario>5)return 2;
    uint32_t model[NPART], peak=0, peak_active=0, hit_tracks=0, attempts=0, over=0;
    uint64_t time=0,peak_ns=0, energy=0;
    const uint32_t blocks=FS*3u/CTL;
    int32_t o[2*CTL];
    host_tracks_init();
    sys_load=LOAD_FULL;gov_cap=16;mc_host=(uint8_t)dual;
    for(uint32_t t=0;t<NPART;++t){
        model[t]=scenario<4?scenario:(t%4);
        host_preset(&trk[t],models[model[t]],0);
        trk[t].p[P_LEVEL]=60;
        trk[t].p[P_PAN]=(int16_t)((int)t*16-40);
        trk[t].p[P_MUTE]=0;
        for(uint32_t k=0;k<4;++k)trk[t].p[P_DIST+k]=scenario==5?(k?20:24):0;
        drum_midi_custom[t]=drumlab_midi_custom[t]=0;
    }
    const uint32_t cap=voice_cap();
    if(cap!=(dual?12u:8u))return 3;
    for(uint32_t b=0;b<blocks;++b){
        /* Six pairs fired together at start; repeated dense fingerdrumming
         * every ~20 ms, then silence for the last second. */
        uint64_t begin=now_ns();
        if(b<FS*2u/CTL && b%28u==0){
            for(uint32_t t=0;t<NPART;++t)for(uint32_t h=0;h<2;++h){
                uint32_t note=notes[model[t]][(b/28u+t*3u+h*5u)%12u];
                trk_note_on(&trk[t],note,100u+h*20u);
                trk_note_off(&trk[t],note);
                attempts++;
                if(count_active(&trk[t]))hit_tracks|=1u<<t;
                uint32_t busy=voices_busy();
                if(busy>peak)peak=busy;
                if(busy>cap)over++;
            }
        }
        mix_block(o,CTL);
        uint64_t elapsed=now_ns()-begin;
        time+=elapsed;if(elapsed>peak_ns)peak_ns=elapsed;
        uint32_t n=0;
        for(uint32_t t=0;t<NPART;++t)n+=count_active(&trk[t]);
        if(n>peak_active)peak_active=n;
        for(uint32_t k=0;k<2*CTL;++k)energy+=(uint64_t)(o[k]<0?-(int64_t)o[k]:o[k]);
    }
    printf("mode=%s scenario=%u attempts=%u budget=%u peak_busy=%u peak_including_fades=%u over_budget=%u tracks=%02x energy=%llu host_ns_per_sample=%.2f peak_host_us=%.2f mc_jobs=%u\n",
        dual?"simulated-two-core":"one-core",scenario,attempts,cap,peak,peak_active,over,hit_tracks,
        (unsigned long long)energy,(double)time/(blocks*CTL),(double)peak_ns/1000.0,mc_jobs);
    return !energy||!attempts||peak!=cap||peak_active<cap||over||hit_tracks!=((1u<<NPART)-1u)||(dual&&!mc_jobs);
}
