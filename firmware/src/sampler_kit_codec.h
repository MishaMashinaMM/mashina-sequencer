/* SPDX-License-Identifier: GPL-3.0-only
 * UDK8: 32 pads in two independently routed groups. The 1164-byte
 * USER record stays the same size; obsolete synthesis bytes are absent.
 * Group UDG1 payload is 16 x 35-byte pads plus 4 zero reserved bytes.
 * Both groups must validate before modifying a live kit. */
#ifndef SAMPLER_KIT_CODEC_H
#define SAMPLER_KIT_CODEC_H
#define UD_GROUP_PAD_WIRE 35u
#define UD_GROUP_PAYLOAD (UD_PADS*UD_GROUP_PAD_WIRE+4u)
#define UD_GROUP_WIRE (12u+UD_GROUP_PAYLOAD)
#define UD_KIT_PAYLOAD (UD_TRACKS*UD_GROUP_WIRE)
#define UD_KIT_WIRE (12u+UD_KIT_PAYLOAD)
_Static_assert(UD_PADS==16u&&UD_TRACKS==2u&&UD_LAYERS==2u,"sampler groups");
_Static_assert(UD_GROUP_WIRE==576u&&UD_KIT_WIRE==1164u,"compact kit geometry");
static uint32_t ud_crc(const uint8_t *p,uint32_t n){
    uint32_t crc=~0u;
    for(uint32_t i=0;i<n;++i){crc^=p[i];for(uint32_t j=0;j<8;++j)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}
    return ~crc;
}
static uint32_t ud_le32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void ud_put32(uint8_t *p,uint32_t n){for(uint32_t i=0;i<4;++i)p[i]=(uint8_t)(n>>(8*i));}
static int ud_layer_valid(const ud_layer_t *l){
    if(l->enabled>1||l->model!=UD_SMP_MODEL||l->kind>=32u||l->level>127||l->pan<-64||l->pan>64||l->pitch<-24||l->pitch>24||
       l->delay>100||l->curve>3||l->vmin<1||l->vmax>127||l->vmin>l->vmax||
       l->vsound||l->lfo_dest||l->lfo_shape||l->lfo_rate||l->lfo_depth||l->banks>7||
       l->human_mode>9||l->human_depth<1||l->human_depth>100||l->alt[0]>100||l->alt[1]>100)return 0;
    for(uint32_t i=0;i<4;++i)if(l->fx[i]>100)return 0;
    return 1;
}
static void ud_layer_pack_sampler(const ud_layer_t *l,uint8_t *w){
    w[0]=l->kind|(l->enabled<<5);w[1]=l->level;w[2]=(uint8_t)(l->pan+64);w[3]=(uint8_t)(l->pitch+24);
    w[4]=l->delay;w[5]=l->curve|(l->banks<<2);w[6]=l->vmin;w[7]=l->vmax;
    memcpy(w+8,l->fx,4);w[12]=l->human_mode;w[13]=l->human_depth;w[14]=l->alt[0];w[15]=l->alt[1];
}
static int ud_layer_unpack_sampler(ud_layer_t *l,const uint8_t *w){
    memset(l,0,sizeof *l);
    if((w[0]&0xc0u)||(w[5]&0xe0u)||w[2]>128||w[3]>48)return 0;
    l->kind=w[0]&31u;l->enabled=(w[0]>>5)&1u;l->model=UD_SMP_MODEL;l->level=w[1];
    l->pan=(int8_t)((int32_t)w[2]-64);l->pitch=(int8_t)((int32_t)w[3]-24);l->delay=w[4];
    l->curve=w[5]&3u;l->banks=(w[5]>>2)&7u;l->vmin=w[6];l->vmax=w[7];
    memcpy(l->fx,w+8,4);l->human_mode=w[12];l->human_depth=w[13];l->alt[0]=w[14];l->alt[1]=w[15];
    return ud_layer_valid(l);
}
static void ud_group_pack(const ud_kit_t *kit,uint8_t *out){
    memset(out,0,UD_GROUP_WIRE);memcpy(out,"UDG1",4);ud_put32(out+4,UD_GROUP_PAYLOAD);
    for(uint32_t i=0;i<UD_PADS;++i){
        const ud_pad_t *p=&kit->pad[i];uint8_t *w=out+12+i*UD_GROUP_PAD_WIRE;
        w[0]=p->note|(p->enabled<<7);w[1]=p->channel|(p->choke<<5);w[2]=p->retrigger;
        ud_layer_pack_sampler(&p->layer[0],w+3);ud_layer_pack_sampler(&p->layer[1],w+19);
    }
    ud_put32(out+8,ud_crc(out+12,UD_GROUP_PAYLOAD));
}
static int ud_group_unpack_pad(ud_pad_t *p,const uint8_t *w){
    memset(p,0,sizeof *p);
    p->note=w[0]&127u;p->enabled=w[0]>>7;p->channel=w[1]&31u;p->choke=w[1]>>5;p->retrigger=w[2];
    if(p->channel>16u||p->retrigger>1u)return 0;
    return ud_layer_unpack_sampler(&p->layer[0],w+3)&&ud_layer_unpack_sampler(&p->layer[1],w+19);
}
static int ud_group_validate(const uint8_t *in,uint32_t n){
    if(n!=UD_GROUP_WIRE||memcmp(in,"UDG1",4)||ud_le32(in+4)!=UD_GROUP_PAYLOAD||ud_le32(in+8)!=ud_crc(in+12,UD_GROUP_PAYLOAD))return 0;
    for(uint32_t i=12+UD_PADS*UD_GROUP_PAD_WIRE;i<UD_GROUP_WIRE;++i)if(in[i])return 0;
    for(uint32_t i=0;i<UD_PADS;++i){ud_pad_t p;if(!ud_group_unpack_pad(&p,in+12+i*UD_GROUP_PAD_WIRE))return 0;}
    return 1;
}
static int ud_group_decode(ud_kit_t *out,const uint8_t *in,uint32_t n){
    if(!ud_group_validate(in,n))return 1;
    for(uint32_t i=0;i<UD_PADS;++i)ud_group_unpack_pad(&out->pad[i],in+12+i*UD_GROUP_PAD_WIRE);
    return 0;
}
static void ud_kit_pack(const ud_kit_t *kit,uint8_t *out){
    memcpy(out,"UDK8",4);ud_put32(out+4,UD_KIT_PAYLOAD);
    for(uint32_t t=0;t<UD_TRACKS;++t)ud_group_pack(&kit[t],out+12+t*UD_GROUP_WIRE);
}
static void ud_kit_finish(uint8_t *out){ud_put32(out+8,ud_crc(out+12,UD_KIT_PAYLOAD));}
static int ud_kit_decode(ud_kit_t *out,const uint8_t *in,uint32_t n){
    if(n!=UD_KIT_WIRE||memcmp(in,"UDK8",4)||ud_le32(in+4)!=UD_KIT_PAYLOAD||ud_le32(in+8)!=ud_crc(in+12,UD_KIT_PAYLOAD))return 1;
    for(uint32_t t=0;t<UD_TRACKS;++t)if(!ud_group_validate(in+12+t*UD_GROUP_WIRE,UD_GROUP_WIRE))return 2;
    for(uint32_t t=0;t<UD_TRACKS;++t)ud_group_decode(&out[t],in+12+t*UD_GROUP_WIRE,UD_GROUP_WIRE);
    return 0;
}
#endif
