/* SPDX-License-Identifier: GPL-3.0-only
 * Deterministic rendered-audio comparison with the previous drum baseline.
 * Same host build and tables; no timing-dependent measurements.
 */
#define main hostsim_main
#include "hostsim.c"
#undef main

static uint32_t digest = 2166136261u;
static uint64_t energy;
static void render_blocks(uint32_t blocks)
{
    for (uint32_t j=0; j<blocks; ++j) {
        int32_t out[2*CTL];
        mix_block(out,CTL);
        for (uint32_t k=0;k<2*CTL;++k) {
            uint32_t x=(uint32_t)out[k];
            for (uint32_t b=0;b<4;++b) {digest=(digest^(x&255u))*16777619u; x>>=8;}
            energy+=(uint64_t)(out[k]<0?-(int64_t)out[k]:out[k]);
        }
    }
}
int main(int argc,char **argv)
{
    int short_hit=argc>1 && !strcmp(argv[1],"short");
    static const uint8_t eng[6]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND,ENGI_DRUMLAB,ENGI_DRUMAC};
    host_tracks_init();
    for (uint32_t t=0;t<NPART;++t) {
        host_preset(&trk[t],eng[t],0);
        trk[t].p[P_LEVEL]=85;
        trk[t].p[P_PAN]=(int16_t)((int)t*16-40);
        trk[t].p[P_MUTE]=0;
        for (uint32_t k=0;k<4;++k)trk[t].p[P_DIST+k]=0;
    }
    for (uint32_t t=0;t<4;++t) {
        digest=2166136261u;energy=0;
        for(uint32_t n=36;n<48;++n) {
            trk_note_on(&trk[t],n,100);
            if(short_hit)trk_note_off(&trk[t],n);
            render_blocks(1);
            if(!short_hit)trk_note_off(&trk[t],n);
            render_blocks(47);
        }
        render_blocks(400);
        if(!energy)return 1;
        printf("Engine %u PCM hash %08x energy %llu\n",eng[t],digest,(unsigned long long)energy);
    }
    digest=2166136261u;energy=0;
    for(uint32_t j=0;j<64;++j) {
        for(uint32_t t=0;t<NPART;++t) {
            uint32_t n=36+(j+3*t)%12;
            trk_note_on(&trk[t],n,70+(j%55));
            if(short_hit)trk_note_off(&trk[t],n);
        }
        render_blocks(1);
        if(!short_hit)for(uint32_t t=0;t<NPART;++t)
            trk_note_off(&trk[t],36+(j+3*t)%12);
        render_blocks(6);
    }
    render_blocks(400);
    if(!energy)return 1;
    printf("Six-track mixed PCM hash %08x energy %llu\n",digest,(unsigned long long)energy);
    return 0;
}
