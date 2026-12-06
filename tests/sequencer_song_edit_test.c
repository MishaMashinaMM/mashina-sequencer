/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/sequencer_song_edit.h"
static uint8_t flash[SQST_SECTOR*SQST_SECTORS],scratch[SQ_CODE_MAX];
static uint16_t ix[SQST_INDEX_CAP];static sqst_t store;static sqse_t edit;
static int rd(void *ctx,uint32_t off,uint8_t *p,uint32_t n){(void)ctx;assert(off<=sizeof flash&&n<=sizeof flash-off);memcpy(p,flash+off,n);return 0;}
static int wr(void *ctx,uint32_t off,const uint8_t *p,uint32_t n){(void)ctx;assert(off<=sizeof flash&&n<=sizeof flash-off);for(uint32_t j=0;j<n;j++){assert((flash[off+j]&p[j])==p[j]);flash[off+j]&=p[j];}return 0;}
static int er(void *ctx,uint32_t off){(void)ctx;assert(off%SQST_SECTOR==0&&off<=sizeof flash-SQST_SECTOR);memset(flash+off,255,SQST_SECTOR);return 0;}
static sqst_io_t io={0,rd,wr,er};
static int src(void *ctx,uint32_t i,sqob_row_t *v){(void)ctx;*v=(sqob_row_t){(uint16_t)(1+i%2),0,(uint8_t)(1+i%127)};return 0;}
static sqob_row_t model[1000];static uint32_t count=600;
static void compare(void){assert(edit.meta.rows==count);for(uint32_t i=0;i<count;i++){sqob_row_t r;assert(!sqse_row(&edit,&store,i,&r));assert(r.pattern==model[i].pattern&&r.bpm==model[i].bpm&&r.repeat==model[i].repeat);}}
int main(void){
    memset(flash,255,sizeof flash);assert(!sqst_mount_index(&store,io,ix,SQST_INDEX_CAP));
    sq_pat_t p={.name="P",.len=16,.used=1};assert(!sqob_pattern_save(&store,1,&p,scratch,sizeof scratch));assert(!sqob_pattern_save(&store,2,&p,scratch,sizeof scratch));
    sqob_song_t song={.name="LONG",.rows=600,.bpm=120,.kit=1,.repeat=1,.level=100,.count=1};
    assert(!sqob_song_save(&store,1,&song,src,0,scratch,sizeof scratch));
    assert(!sqse_open(&edit,&store,1));for(uint32_t i=0;i<count;i++)src(0,i,&model[i]);compare();
    uint32_t rng=0x12345678u;
    for(uint32_t j=0;j<1000;j++){
        rng=rng*1664525u+1013904223u;uint32_t i=rng%count,op=(rng>>16)%4u;
        sqob_row_t v={2,300,127};int rc=0;
        if(op==0&&count<999u){rc=sqse_insert(&edit,i,&v);if(!rc){for(uint32_t k=count;k>i;k--)model[k]=model[k-1];model[i]=v;count++;}}
        else if(op==1&&count>1u){rc=sqse_delete(&edit,i);if(!rc){for(uint32_t k=i;k+1<count;k++)model[k]=model[k+1];count--;}}
        else if(op==2){rc=sqse_replace(&edit,i,&v);if(!rc)model[i]=v;}
        else {uint32_t to=(rng>>8)%count;rc=sqse_move(&edit,&store,i,to);if(!rc){v=model[i];while(i<to){model[i]=model[i+1];i++;}while(i>to){model[i]=model[i-1];i--;}model[to]=v;}}
        if(rc){assert(rc==SQST_FULL);compare();assert(!sqse_save(&edit,&store,scratch,sizeof scratch));assert(!sqob_sweep(&store));compare();}
        if(j%19u==0)compare();
    }
    compare();assert(!sqse_save(&edit,&store,scratch,sizeof scratch));assert(!sqob_sweep(&store));
    assert(!sqse_duplicate(&edit,505));assert(!sqse_save(&edit,&store,scratch,sizeof scratch));
    assert(!sqst_mount_index(&store,io,ix,SQST_INDEX_CAP));assert(!sqse_open(&edit,&store,505));compare();
    sqse_clear(&edit);assert(!edit.meta.rows&&edit.dirty);assert(!sqse_save(&edit,&store,scratch,sizeof scratch));
    assert(!sqse_open(&edit,&store,1));compare();
    puts("PASS: 600-row flash song editor, 1000 randomized edits, journal flush, duplicate, restart and clear");return 0;
}
