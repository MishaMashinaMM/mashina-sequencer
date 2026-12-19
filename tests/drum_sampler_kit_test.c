/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define UD_PADS 16u
#define UD_LAYERS 2u
#define UD_TRACKS 2u
#define UD_SMP_MODEL 23u
typedef union { uint8_t dummy[21]; } ud_patch_t;
#include "../firmware/src/sampler_kit_types.h"
#include "../firmware/src/sampler_kit_codec.h"
int main(void){
    ud_kit_t original[UD_TRACKS]={0}, decoded[UD_TRACKS]={0}, previous[UD_TRACKS];
    uint8_t wire[UD_KIT_WIRE];
    for(unsigned g=0;g<UD_TRACKS;g++)for(unsigned p=0;p<UD_PADS;p++){
        ud_pad_t *pad=&original[g].pad[p];
        unsigned index=g*UD_PADS+p;
        pad->note=(uint8_t)(36+index);pad->enabled=(index%3)!=1;pad->channel=g+1;pad->choke=index%8;pad->retrigger=index%2;
        for(unsigned a=0;a<UD_LAYERS;a++){
            ud_layer_t *l=&pad->layer[a];l->model=UD_SMP_MODEL;l->enabled=(a==0||index%2);l->kind=a?31-index:index;
            l->level=index%2?127:0;l->pan=a?64:-64;l->pitch=a?-24:24;l->delay=index%2?100:0;
            l->curve=index%4;l->vmin=a?127:1;l->vmax=127;l->banks=index%8;
            for(unsigned f=0;f<4;f++)l->fx[f]=(f+index)%2?100:0;
            l->human_mode=index%10;l->human_depth=a?100:1;l->alt[0]=index;l->alt[1]=100-index;
        }
    }
    ud_kit_pack(original,wire);ud_kit_finish(wire);
    assert(!ud_kit_decode(decoded,wire,sizeof wire));assert(!memcmp(decoded,original,sizeof decoded));
    memcpy(previous,decoded,sizeof previous);
    /* Valid outer and inner CRCs must not permit an invalid group to mutate either group. */
    uint8_t *g2=wire+12+UD_GROUP_WIRE;g2[12+1]=31;ud_put32(g2+8,ud_crc(g2+12,UD_GROUP_PAYLOAD));ud_kit_finish(wire);
    assert(ud_kit_decode(decoded,wire,sizeof wire));assert(!memcmp(decoded,previous,sizeof decoded));
    /* Independent group data, CRC checks and bounded lengths. */
    ud_kit_pack(original,wire);ud_kit_finish(wire);wire[12+14]^=1;
    assert(ud_kit_decode(decoded,wire,sizeof wire));assert(!memcmp(decoded,previous,sizeof decoded));
    assert(ud_kit_decode(decoded,wire,sizeof wire-1u));
    puts("PASS: 32 pads, all 64 layer mappings, parameter extremes, independent groups and atomic kit validation");
}
