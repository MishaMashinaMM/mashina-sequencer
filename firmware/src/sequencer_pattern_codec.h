/* SPDX-License-Identifier: GPL-3.0-only
 * MASHINA SEQUENCER adaptive pattern record codec.
 * Portable LE format; no allocation, flash I/O or dependence on C struct layout.
 * Outer object ID, transaction sequence and CRC belong to the future store.
 */
#ifndef SQ_PATTERN_CODEC_H
#define SQ_PATTERN_CODEC_H
#define SQ_PADS 16u
#define SQ_STEPS 32u
#define SQ_NAME_MAX 16u
#define SQ_CODE_HEADER 8u
#define SQ_CODE_MAX (SQ_CODE_HEADER+SQ_NAME_MAX+SQ_PADS*SQ_STEPS*4u)
enum {SQ_CODE_SPARSE=0,SQ_CODE_MAP16=1,SQ_CODE_MAP32=2};
/* RAM only: pitch -24..24 fits a signed six-bit field, layer 0..2
 * fits two bits. Keep velocity and timing byte-addressable. The portable
 * flash codec below is unchanged; bitfield layout is never serialized. */
typedef struct {uint8_t vel;int8_t timing;int8_t pitch:6;uint8_t layer:2;} sq_hit_t;
_Static_assert(sizeof(sq_hit_t)==3u,"decoded hit must occupy three bytes");
typedef struct {char name[SQ_NAME_MAX+1];uint8_t used,len;sq_hit_t hit[SQ_PADS][SQ_STEPS];} sq_pat_t;
typedef struct {uint16_t bytes,count;uint8_t mode,name_len;} sq_code_plan_t;
static inline int sq_code_default(const sq_hit_t *h)
{return h->vel==128u&&!h->timing&&!h->pitch&&!h->layer;}
static inline int sq_code_hit_valid(const sq_hit_t *h)
{return h->vel<=128u&&h->timing>=-50&&h->timing<=50&&h->pitch>=-24&&h->pitch<=24&&h->layer<=2u;}
static inline int sq_code_plan(const sq_pat_t *p,sq_code_plan_t *plan)
{
    if(!p->used||!p->len||p->len>SQ_STEPS)return 0;
    uint32_t name=0;
    while(name<SQ_NAME_MAX&&p->name[name]){uint8_t c=p->name[name];if(c<32u||c>126u)return 0;name++;}
    if(!name||p->name[name])return 0;
    uint32_t count=0,custom=0,wide=p->len>16u;
    for(uint32_t pad=0;pad<SQ_PADS;pad++)for(uint32_t step=0;step<SQ_STEPS;step++){
        const sq_hit_t *h=&p->hit[pad][step];
        if(!h->vel)continue;
        if(!sq_code_hit_valid(h))return 0;
        count++;custom+=!sq_code_default(h);if(step>=16u)wide=1;
    }
    uint32_t map=wide?64u:32u;
    uint32_t sparse=count*4u,dense=map+custom*4u;
    plan->name_len=name;
    if(sparse<=dense){plan->mode=SQ_CODE_SPARSE;plan->count=count;plan->bytes=SQ_CODE_HEADER+name+sparse;}
    else{plan->mode=wide?SQ_CODE_MAP32:SQ_CODE_MAP16;plan->count=custom;plan->bytes=SQ_CODE_HEADER+name+dense;}
    return 1;
}
/* 9-bit position (pad * 32 + step), 8-bit velocity (including ON=128),
 * 7-bit timing (-50..50), 6-bit pitch (-24..24), 2-bit layer. Exactly 32 bits. */
static inline void sq_code_put_hit(uint8_t *out,uint32_t pos,const sq_hit_t *h)
{
    uint32_t v=pos|((uint32_t)h->vel<<9)|((uint32_t)(h->timing+50)<<17)|
        ((uint32_t)(h->pitch+24)<<24)|((uint32_t)h->layer<<30);
    for(uint32_t j=0;j<4;j++)out[j]=(uint8_t)(v>>(j*8u));
}
static inline uint32_t sq_code_encode(const sq_pat_t *p,uint8_t *out,uint32_t cap)
{
    sq_code_plan_t plan;
    if(!sq_code_plan(p,&plan)||cap<plan.bytes)return 0;
    out[0]='S';out[1]='Q';out[2]=1;out[3]=p->len;out[4]=plan.name_len;out[5]=plan.mode;
    out[6]=(uint8_t)plan.count;out[7]=(uint8_t)(plan.count>>8);
    memcpy(out+SQ_CODE_HEADER,p->name,plan.name_len);
    uint8_t *map=out+SQ_CODE_HEADER+plan.name_len;
    uint32_t width=plan.mode==SQ_CODE_MAP16?2u:plan.mode==SQ_CODE_MAP32?4u:0u;
    if(width)memset(map,0,SQ_PADS*width);
    uint8_t *next=map+SQ_PADS*width;
    for(uint32_t pad=0;pad<SQ_PADS;pad++)for(uint32_t step=0;step<SQ_STEPS;step++){
        const sq_hit_t *h=&p->hit[pad][step];if(!h->vel)continue;
        if(width){map[pad*width+step/8u]|=(uint8_t)(1u<<(step%8u));if(sq_code_default(h))continue;}
        sq_code_put_hit(next,pad*SQ_STEPS+step,h);next+=4;
    }
    return plan.bytes;
}
/* Decode to an inactive scratch object. Output is cleared on any failure.
 * Reject malformed lengths, out-of-range fields, repeated/unsorted positions,
 * redundant overrides, and overrides for inactive map cells. */
static inline int sq_code_decode(sq_pat_t *p,const uint8_t *in,uint32_t bytes)
{
    memset(p,0,sizeof *p);
    if(bytes<SQ_CODE_HEADER||in[0]!='S'||in[1]!='Q'||in[2]!=1||
       !in[3]||in[3]>SQ_STEPS||!in[4]||in[4]>SQ_NAME_MAX||in[5]>SQ_CODE_MAP32)return 0;
    uint32_t count=(uint32_t)in[6]|((uint32_t)in[7]<<8);
    uint32_t width=in[5]==SQ_CODE_MAP16?2u:in[5]==SQ_CODE_MAP32?4u:0u;
    if(count>SQ_PADS*SQ_STEPS||(width==2u&&in[3]>16u)||
       bytes!=SQ_CODE_HEADER+in[4]+SQ_PADS*width+count*4u)return 0;
    for(uint32_t j=0;j<in[4];j++)if(in[SQ_CODE_HEADER+j]<32u||in[SQ_CODE_HEADER+j]>126u)return 0;
    memcpy(p->name,in+SQ_CODE_HEADER,in[4]);p->len=in[3];
    const uint8_t *map=in+SQ_CODE_HEADER+in[4],*next=map+SQ_PADS*width;
    if(width)for(uint32_t pad=0;pad<SQ_PADS;pad++)for(uint32_t step=0;step<width*8u;step++)
        if(map[pad*width+step/8u]&(1u<<(step%8u)))p->hit[pad][step].vel=128;
    uint32_t prev=0;
    for(uint32_t j=0;j<count;j++,next+=4){
        uint32_t v=(uint32_t)next[0]|((uint32_t)next[1]<<8)|((uint32_t)next[2]<<16)|((uint32_t)next[3]<<24);
        uint32_t pos=v&511u,vel=(v>>9)&255u,timing=(v>>17)&127u,pitch=(v>>24)&63u,layer=v>>30;
        if((j&&pos<=prev)||!vel||vel>128u||timing>100u||pitch>48u||layer>2u)goto bad;
        sq_hit_t *h=&p->hit[pos/SQ_STEPS][pos%SQ_STEPS];
        sq_hit_t value={(uint8_t)vel,(int8_t)((int32_t)timing-50),(int8_t)((int32_t)pitch-24),(uint8_t)layer};
        if(width&&(!h->vel||sq_code_default(&value)))goto bad;
        *h=value;prev=pos;
    }
    p->used=1;return 1;
bad:
    memset(p,0,sizeof *p);return 0;
}
#endif
