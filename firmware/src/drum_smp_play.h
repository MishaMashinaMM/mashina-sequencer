/* SPDX-License-Identifier: GPL-3.0-only
 * Read-only shared sample bank playback. No heap and no SPI in audio.
 * Sector pointers are published only while the audio owner is stopped.
 */
#ifndef DRUM_SMP_PLAY_H
#define DRUM_SMP_PLAY_H
#define SMP_FREESTANDING 1
#include "drum_smp_bank.h"
#undef SMP_FREESTANDING
typedef struct {uint32_t offset,len,rate;char name[17];} smp_slot_t;
typedef struct {const uint8_t *sector[SMP_BANK_SECTORS];smp_slot_t slot[SMP_SLOTS];} smp_play_bank_t;
typedef struct {uint32_t pos,step,begin,len;} smp_voice_t;
_Static_assert(SMP_DATA_BYTES<262144u,"Q18.14 sample position range");
static inline void smp_play_bind(smp_play_bank_t *b,const uint8_t *header,const uint8_t *const *sectors)
{
    memset(b,0,sizeof *b);
    if(!header||!sectors||!smp_metadata_valid(header))return;
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++){if(!sectors[i]){memset(b,0,sizeof *b);return;}b->sector[i]=sectors[i];}
    for(unsigned i=0;i<SMP_SLOTS;i++){
        const uint8_t *p=header+SMP_DESC+i*SMP_DESC_BYTES;
        b->slot[i].offset=smp_get32(p)+SMP_HEADER;b->slot[i].len=smp_get32(p+4);
        b->slot[i].rate=smp_get32(p+8);memcpy(b->slot[i].name,p+12,16);
    }
}
static inline int smp_voice_start(const smp_play_bank_t *b,smp_voice_t *v,unsigned slot,uint32_t ratio_q12,uint32_t fs)
{
    memset(v,0,sizeof *v);
    if(slot>=SMP_SLOTS||!b->slot[slot].len||!fs)return 0;
    const smp_slot_t *s=&b->slot[slot];v->begin=s->offset;v->len=s->len;
    uint64_t step=(uint64_t)s->rate*ratio_q12*4u/fs;
    v->step=step>(1u<<24)?(1u<<24):step?(uint32_t)step:1u;
    return 1;
}
static inline int32_t smp_pcm(const smp_play_bank_t *b,uint32_t off)
{
    return (int32_t)(int8_t)b->sector[off/SMP_SECTOR][off%SMP_SECTOR]*256;
}
static inline int smp_voice_render(const smp_play_bank_t *b,smp_voice_t *v,int32_t *out,unsigned n)
{
    uint32_t end=v->len<<14,pos=v->pos;
    unsigned i=0;
    /* Q18.14 position accommodates the full 224 KiB bank; saturation prevents overflow at
     * extreme pitch. Linear interpolation in Q15 (no wide divide). */
    for(;i<n&&pos<end;i++){
        uint32_t j=pos>>14,frac=(pos>>6)&255u;
        int32_t a=smp_pcm(b,v->begin+j);
        int32_t next=j+1u<v->len?smp_pcm(b,v->begin+j+1u):0;
        out[i]=a+(next-a)*(int32_t)frac/256;
        pos=v->step>=end-pos?end:pos+v->step;
    }
    for(;i<n;i++)out[i]=0;
    v->pos=pos;return pos<end;
}
#endif
