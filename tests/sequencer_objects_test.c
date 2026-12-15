/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/sequencer_objects.h"
static uint8_t flash[SQST_SECTOR*SQST_SECTORS],snap[sizeof flash],scratch[SQ_CODE_MAX];
static sqst_t st;
static uint16_t test_index[SQST_INDEX_CAP];
static int32_t cut=-1;
static int rd(void *c,uint32_t off,uint8_t *p,uint32_t n){(void)c;assert(off<=sizeof flash&&n<=sizeof flash-off);memcpy(p,flash+off,n);return 0;}
static int wr(void *c,uint32_t off,const uint8_t *p,uint32_t n){(void)c;assert(off<=sizeof flash&&n<=sizeof flash-off);
    for(uint32_t j=0;j<n;j++){if(cut==0)return -1;if(cut>0)cut--;assert((flash[off+j]&p[j])==p[j]);flash[off+j]&=p[j];}return 0;}
static int er(void *c,uint32_t off){(void)c;assert(off%SQST_SECTOR==0&&off<=sizeof flash-SQST_SECTOR);
    for(uint32_t j=0;j<SQST_SECTOR;j++){if(cut==0)return -1;if(cut>0)cut--;flash[off+j]=255;}return 0;}
static sqst_io_t io={0,rd,wr,er};
static void mount(void){cut=-1;assert(!sqst_mount_index(&st,io,test_index,SQST_INDEX_CAP));}
static int rows(void *ctx,uint32_t i,sqob_row_t *v){
    uint16_t id=*(const uint16_t*)ctx;
    *v=(sqob_row_t){id,(uint16_t)(i%2?300:0),(uint8_t)(1+i%127u)};return 0;
}
static void verify_song(uint16_t id,uint16_t pid,uint32_t count){
    sqob_song_t v;assert(!sqob_song_load(&st,id,&v));assert(v.rows==count);assert(v.perf_present==(count==700));if(v.perf_present)assert(v.perf[0]==7&&v.perf[SQOB_PERF_EQ]==1);
    for(uint32_t i=0;i<count;i++){sqob_row_t r,e;assert(!sqob_song_row(&st,id,&v,i,&r));rows(&pid,i,&e);
        assert(r.pattern==e.pattern&&r.bpm==e.bpm&&r.repeat==e.repeat);}
}
int main(void){
    memset(flash,255,sizeof flash);mount();
    sq_pat_t p={.name="TEST",.used=1,.len=32},out;
    p.hit[15][31]=(sq_hit_t){127,-50,24,2};
    assert(!sqob_pattern_save(&st,505,&p,scratch,sizeof scratch));
    assert(!sqob_pattern_save(&st,65535,&p,scratch,sizeof scratch));
    mount();assert(!sqob_pattern_load(&st,65535,&out,scratch,sizeof scratch));
    assert(out.len==32&&out.hit[15][31].vel==127&&out.hit[15][31].timing==-50);
    sqob_song_t v={.name="CHAIN",.rows=300,.bpm=120,.kit=8,.repeat=128,.level=100,.count=1};
    uint16_t a=505,b=65535;
    assert(!sqob_song_save(&st,1,&v,rows,&a,scratch,sizeof scratch));
    verify_song(1,a,300);
    memcpy(snap,flash,sizeof flash);
    v.rows=700;v.perf_present=1;v.perf[0]=7;v.perf[SQOB_PERF_EQ]=1;
    /* Interrupted writes in each of three chunks and final manifest.
     * Every published song must resolve entirely to old OR new version.
     */
    for(int32_t n=0;n<=3000;n+=11){
        memcpy(flash,snap,sizeof flash);mount();cut=n;
        int rc=sqob_song_save(&st,1,&v,rows,&b,scratch,sizeof scratch);mount();
        if(rc)verify_song(1,a,300);else verify_song(1,b,700);
        assert(!sqob_sweep(&st));mount();
        if(rc)verify_song(1,a,300);else verify_song(1,b,700);
    }
    assert(!sqob_song_save(&st,1,&v,rows,&b,scratch,sizeof scratch));mount();verify_song(1,b,700);
    assert(sqob_pattern_delete(&st,b)==SQOB_REFERENCED);
    sqob_live_t live={.bpm=137,.level=90,.trn=-36,.filter=63};
    for(uint32_t k=0;k<16;k++){live.channel[k]=16;live.note[k]=36+k;}
    live.pattern[15]=a;assert(!sqob_live_save(&st,1,&live));mount();
    sqob_live_t loaded;assert(!sqob_live_load(&st,1,&loaded));assert(loaded.pattern[15]==a&&loaded.trn==-36&&loaded.filter==63);
    assert(sqob_pattern_delete(&st,a)==SQOB_REFERENCED);
    for(uint32_t j=2;j<=SQOB_LIVE_BANKS;j++){live.pattern[15]=a;assert(!sqob_live_save(&st,j,&live));}
    assert(!sqob_live_global_save(&st,&live));mount();
    assert(!sqob_live_global_load(&st,&loaded));assert(loaded.bpm==137&&loaded.level==90&&loaded.filter==63&&!loaded.pattern[15]);
    for(uint32_t j=0;j<SQOB_LIVE_BANKS;j++){assert(!sqob_live_bank_load(&st,j,&loaded));assert(loaded.pattern[15]==a);}
    assert(!sqob_live_delete(&st,1));assert(sqob_pattern_delete(&st,a)==SQOB_REFERENCED);
    for(uint32_t j=2;j<=SQOB_LIVE_BANKS;j++)assert(!sqob_live_delete(&st,j));
    assert(!sqob_pattern_delete(&st,a));
    assert(!sqob_song_delete(&st,1));assert(!sqob_sweep(&st));assert(!sqob_pattern_delete(&st,b));mount();
    assert(sqob_pattern_exists(&st,a)==0&&sqob_pattern_exists(&st,b)==0);
    puts("sequencer objects: pattern IDs, multi-chunk songs, interrupted manifest publication, LIVE references: PASS");
    return 0;
}
