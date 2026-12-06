/* SPDX-License-Identifier: GPL-3.0-only */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

int main(void)
{
    static const uint8_t eng[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
    uint8_t snapshot[sizeof drum_voice_state[1]];
    uint8_t old[sizeof drum_voice_state[0]];
    uint8_t zero[sizeof drum_voice_state[0]]={0};
    ui_power_on();
    /* Distinct tracks must retain independent storage even when engines differ. */
    drum_state_prepare(1,ENGI_DRUMAC);
    memset(drum_voice_state[1],0x35,sizeof drum_voice_state[1]);
    memcpy(snapshot,drum_voice_state[1],sizeof snapshot);
    for(uint32_t i=0;i<4;++i) {
        drum_state_prepare(0,eng[i]);
        if(memcmp(drum_voice_state[0],zero,sizeof zero))return 1;
        memset(drum_voice_state[0],0x6a,sizeof drum_voice_state[0]);
        drum_state_prepare(0,eng[i]);
        for(uint32_t k=0;k<sizeof drum_voice_state[0];++k)
            if(((const uint8_t *)drum_voice_state[0])[k]!=0x6a)return 2;
        if(memcmp(snapshot,drum_voice_state[1],sizeof snapshot))return 3;
    }
    /* Clear synthetic fixture before exercising actual voice fade. */
    memset(drum_voice_state,0,sizeof drum_voice_state);
    memset(drum_voice_engine,0,sizeof drum_voice_engine);
    track_t *t=&trk[0];
    set_engine_of(t,ENGI_DRUM);
    t->engine=t->eng_req; t->xf_on=0;
    memset(t->v,0,sizeof t->v);
    trk_note_on(t,36,110);
    if(drum_voice_engine[0]!=ENGI_DRUM)return 4;
    memcpy(old,drum_voice_state[0],sizeof old);
    if(!memcmp(old,zero,sizeof old))return 5;
    t->eng_req=ENGI_DRUMAC;
    engine_block(t);
    if(t->engine!=ENGI_DRUM||!t->xf_on||memcmp(old,drum_voice_state[0],sizeof old))return 6;
    t->xf=0;
    engine_block(t);
    if(t->engine!=ENGI_DRUMAC||drum_voice_engine[0]!=ENGI_DRUMAC||memcmp(zero,drum_voice_state[0],sizeof zero))return 7;
    trk_note_on(t,37,110);
    if(!memcmp(zero,drum_voice_state[0],sizeof zero))return 8;
    printf("PASS: %u bytes per voice, %u total; same-engine retain, mixed-track isolation, fade-safe switch\n",
      (unsigned)sizeof(drum_voice_state_t),(unsigned)sizeof drum_voice_state);
    return 0;
}
