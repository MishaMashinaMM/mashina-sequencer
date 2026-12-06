/* SPDX-License-Identifier: GPL-3.0-only
 * MASHINA DRUMS factory library draft 1. Human-editable recipes, not
 * recorded audio. Each layer starts with the engine's real native defaults.
 * 255 means retain that field's default (or an inactive sound selector).
 * Pad order is MIDI 36..51. All enabled sounds have independent parameters.
 */
#if UD_CLASSIC
typedef struct {
    uint8_t sound,level;int8_t pan,pitch;uint8_t delay,fx[4],edit[10];
} udf_layer_t;
static const char udf_names[16][17]={
    "X ORIGINAL",
    "LAB ORIGINAL",
    "LAB ORGANIC",
    "IND ORIGINAL",
    "808 ORIGINAL",
    "909 ORIGINAL",
    "X DELUXE",
    "LAB DELUXE",
    "LAB ORGANIC 2",
    "IND DELUXE",
    "808 DELUXE",
    "909 DELUXE",
    "ORGANIC",
    "MACHINE",
    "ANALOG",
    "METALLIC",
};
#include "unified_factory_packed.h"

static int udf_expand(uint32_t i,udf_layer_t dst[16][2]){
    _Static_assert(sizeof(udf_layer_t)*32u==608u,"factory recipe layout");
    const uint8_t *s=udf_packed+udf_offsets[i],*end=udf_packed+udf_offsets[i+1];
    uint8_t *start=(uint8_t *)dst,*d=start,*lim=start+608;
    while(s<end){
        uint32_t tok=*s++,n=tok>>4,b;
        if(n==15){do{if(s>=end)return 0;b=*s++;n+=b;}while(b==255);}
        if(n>(uint32_t)(end-s)||n>(uint32_t)(lim-d))return 0;
        while(n--)*d++=*s++;
        if(s==end)return d==lim;
        if(end-s<2)return 0;
        uint32_t off=s[0]|((uint32_t)s[1]<<8);s+=2;
        if(!off||off>(uint32_t)(d-start))return 0;
        n=tok&15;
        if(n==15){do{if(s>=end)return 0;b=*s++;n+=b;}while(b==255);}
        n+=4;
        if(n>(uint32_t)(lim-d))return 0;
        while(n--){*d=*(d-off);d++;}
    }
    return 0;
}
_Static_assert(sizeof udf_names/sizeof udf_names[0]==UDL_LIBRARY,"factory kit count");
static void udf_layer(ud_layer_t *l,const udf_layer_t *r)
{
    static const uint8_t models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMLAB,ENGI_DRUMIND,UD_CLASSIC_808,UD_CLASSIC_909};
    if(r->sound==255){ud_layer_init(l,ENGI_DRUMLAB,DLAB_KICK);l->enabled=0;return;}
    uint32_t m=r->sound>>4;
    /* Retired AC recipes use equivalent LAB instruments with native defaults. */
    static const uint8_t ac_to_lab[]={DLAB_KICK,DLAB_SNARE,DLAB_CRASH,DLAB_HAT_C,DLAB_HAT_O,DLAB_TOM,DLAB_TOM,DLAB_TOM,DLAB_TOM,DLAB_CLAP,DLAB_METAL,DLAB_CRASH};
    ud_layer_init(l,models[m],m==2u?ac_to_lab[(r->sound&15)%12u]:r->sound&15);
    l->level=r->level;l->pan=r->pan;l->pitch=r->pitch;l->delay=r->delay;memcpy(l->fx,r->fx,4);
    if(m==0){
        l->patch.x.morph=r->edit[0];l->patch.x.tune=r->edit[1];l->patch.x.tone=r->edit[2];
        l->patch.x.decay=r->edit[3];l->patch.x.noise=r->edit[4];l->patch.x.fm=r->edit[5];l->patch.x.fold=r->edit[6];
        if(r->edit[7]!=255)l->patch.x.layer=r->edit[7];
        if(r->edit[8]!=255)l->patch.x.colour=r->edit[8];
        if(r->edit[9]!=255)l->patch.x.hands=r->edit[9];
    }else if(m==1)memcpy((uint8_t *)&l->patch.lab+1,r->edit,10);
    else if(m==2){} /* native LAB patch */
    else if(m<4)memcpy(l->patch.noise.patch,r->edit,8);
    else memcpy(l->patch.classic,r->edit,8);
}
static void udf_record(uint32_t slot,uint8_t *out)
{
    uint32_t i=slot-UDL_USER;
    udf_layer_t recipe[16][2];if(i>=UDL_LIBRARY||!udf_expand(i,recipe)){memset(out,0,UDL_REC);return;}
    memset(&ud_store_stage,0,sizeof ud_store_stage);
    for(uint32_t p=0;p<UD_PADS;++p){
        ud_pad_t *d=&ud_store_stage.pad[p];d->note=36+p;d->enabled=1;
        for(uint32_t j=0;j<2;++j)udf_layer(&d->layer[j],&recipe[p][j]);
        /* Conventional choke relationship on the three hat positions.
         * Industrial and tuned/ambient/experimental kits keep independence. */
        if(i!=3&&i!=9&&i!=21&&i!=28&&i!=29&&i!=30&&(p==6||p==8||p==10))d->choke=1;
        if(i==24){d->layer[0].vmax=79;d->layer[1].vmin=80;d->layer[0].vsound=25;d->layer[1].vsound=35;}
        if(i==25){d->layer[0].alt[1]=0;d->layer[1].alt[0]=0;}
        if(i==26){ud_layer_t *l=&d->layer[0];l->lfo_dest=p%4==0?UDLFO_LEVEL:p%4==1?UDLFO_PAN:p%4==2?UDLFO_TONE:UDLFO_PITCH;l->lfo_shape=p%3;l->lfo_rate=9+(p%5)*7;l->lfo_depth=18+(p%4)*9;}
        if(i==27){d->layer[0].human_mode=1;d->layer[0].human_depth=12+(p%4)*5;d->layer[0].vsound=24;}
        if(i==30){d->layer[0].lfo_dest=UDLFO_TONE;d->layer[0].lfo_shape=4;d->layer[0].lfo_rate=40+p%8;d->layer[0].lfo_depth=38;}
    }
    memset(out,0,UDL_REC);out[0]=1;memcpy(out+4,udf_names[i],UDL_NAME);
    ud_kit_pack(&ud_store_stage,out+20);ud_kit_finish(out+20);
}
#endif
