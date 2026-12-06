/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "../firmware/src/sequencer_store.h"
static uint8_t flash[SQST_SECTOR*SQST_SECTORS],snapshot[sizeof flash];
static int32_t budget=-1;
static uint32_t writes,erases;
static int rd(void *ctx,uint32_t off,uint8_t *p,uint32_t n){
    (void)ctx;assert(off<=sizeof flash&&n<=sizeof flash-off);memcpy(p,flash+off,n);return 0;
}
static int tick(void){if(budget==0)return -1;if(budget>0)budget--;return 0;}
static int wr(void *ctx,uint32_t off,const uint8_t *p,uint32_t n){
    (void)ctx;assert(off<=sizeof flash&&n<=sizeof flash-off);writes++;
    for(uint32_t j=0;j<n;j++){if(tick())return -1;assert((flash[off+j]&p[j])==p[j]);flash[off+j]&=p[j];}
    return 0;
}
static int er(void *ctx,uint32_t off){
    (void)ctx;assert(off%SQST_SECTOR==0&&off<=sizeof flash-SQST_SECTOR);erases++;
    for(uint32_t j=0;j<SQST_SECTOR;j++){if(tick())return -1;flash[off+j]=255;}
    return 0;
}
static sqst_io_t io={0,rd,wr,er};
static sqst_t s;
static uint16_t test_index[SQST_INDEX_CAP];
static uint32_t indexed;
static void mount(void){budget=-1;assert(!(indexed?sqst_mount_index(&s,io,test_index,SQST_INDEX_CAP):sqst_mount(&s,io)));}
static void fresh(void){memset(flash,255,sizeof flash);mount();}
static void expect(uint32_t key,const uint8_t *value,uint32_t len){
    uint8_t buf[SQST_MAX];uint32_t n=0;
    assert(!sqst_get(&s,key,buf,sizeof buf,&n));assert(n==len&&!memcmp(buf,value,len));
}
static void missing(uint32_t key){uint8_t b;assert(sqst_get(&s,key,&b,1,0)==SQST_MISSING);}
static void basic(void){
    const uint8_t old[]={1,2,3},newer[]={4,5,6,7};
    fresh();missing(1);assert(sqst_put(&s,0,old,sizeof old)==SQST_INVALID);
    assert(!sqst_put(&s,1,old,sizeof old));expect(1,old,sizeof old);
    assert(sqst_get(&s,1,0,0,0)==SQST_SMALL);
    memcpy(snapshot,flash,sizeof flash);
    for(int cut=0;cut<=(int)SQST_HEADER+(int)sizeof newer+1;cut++){
        memcpy(flash,snapshot,sizeof flash);mount();budget=cut;
        int rc=sqst_put(&s,1,newer,sizeof newer);mount();
        if(!rc)expect(1,newer,sizeof newer);else expect(1,old,sizeof old);
        assert(!sqst_put(&s,2,old,sizeof old));expect(2,old,sizeof old);
    }
    assert(!sqst_delete(&s,1));mount();missing(1);
    assert(!sqst_put(&s,1,newer,sizeof newer));mount();expect(1,newer,sizeof newer);
}
static void gc_faults(void){
    /* Fill all nonreserve sectors. Each contains two records. First record
     * is a superseded key; second is unique and must survive collection.
     * An incoming record forces copying a live record then erasing victim.
     */
    uint8_t a[SQST_SECTOR/2u-SQST_HEADER-4u],b[sizeof a],c[sizeof a];
    memset(a,0x11,sizeof a);memset(b,0x22,sizeof b);memset(c,0x33,sizeof c);
    fresh();
    for(uint32_t k=0;k<SQST_SECTORS-SQST_RESERVE;k++){
        assert(!sqst_put(&s,1,a,sizeof a));
        assert(!sqst_put(&s,100+k,b,sizeof b));
    }
    memcpy(snapshot,flash,sizeof flash);
    int32_t copybytes=(int32_t)(SQST_HEADER+sizeof b+1u);
    int32_t limit=(int32_t)(copybytes+SQST_SECTOR+SQST_HEADER+sizeof c+1u);
    /* Every mutation cut for small geometry; sampled across the full
     * production sector plus all transaction boundaries. */
    for(int32_t cut=0;cut<=limit;cut++){
        if(SQST_SECTOR>256u&&cut>25&&cut<limit-25&&cut!=copybytes-1&&cut!=copybytes&&cut!=copybytes+1&&cut!=copybytes+(int32_t)SQST_SECTOR-1&&cut!=copybytes+(int32_t)SQST_SECTOR&&cut!=copybytes+(int32_t)SQST_SECTOR+1&&cut%257)continue;
        memcpy(flash,snapshot,sizeof flash);mount();budget=cut;
        int rc=sqst_put(&s,2,c,sizeof c);mount();
        expect(1,a,sizeof a);
        for(uint32_t k=0;k<SQST_SECTORS-SQST_RESERVE;k++)expect(100+k,b,sizeof b);
        if(!rc)expect(2,c,sizeof c);else missing(2);
        assert(!sqst_put(&s,2,c,sizeof c));mount();expect(2,c,sizeof c);
    }
}
#if SQST_SECTOR==4096u
static void capacity(void){
    uint8_t a[98],b[1000];memset(a,0xa5,sizeof a);memset(b,0x5a,sizeof b);
    fresh();
    for(uint32_t k=1;k<=505;k++)assert(!sqst_put(&s,k,a,sizeof a));
    for(uint32_t k=1;k<=12;k++)assert(!sqst_put(&s,0x10000u+k,b,sizeof b));
    mount();
    for(uint32_t k=1;k<=505;k++)expect(k,a,sizeof a);
    for(uint32_t k=1;k<=12;k++)expect(0x10000u+k,b,sizeof b);
    for(uint32_t k=1;k<=505;k+=3)assert(!sqst_delete(&s,k));
    mount();
    for(uint32_t k=1;k<=505;k++)if(k%3==1)missing(k);else expect(k,a,sizeof a);
    if(indexed){uint32_t cursor=0,n=0,last=0;sqst_record_t r;
        while(!sqst_index_next(&s,&cursor,0xffff0000u,0,&r)){assert(r.key>last&&r.key%3!=1);last=r.key;n++;}
        assert(n==336);}
    printf("505 pattern payloads + 12 KiB song payloads + 169 tombstones verified\n");
}
#endif
int main(void){for(indexed=0;indexed<=1;indexed++){basic();gc_faults();
#if SQST_SECTOR==4096u
    capacity();
#endif
    printf("sequencer NOR store (%s): %u-byte sectors, %u sectors; %u writes, %u erases; PASS\n",indexed?"indexed":"linear",
        (unsigned)SQST_SECTOR,(unsigned)SQST_SECTORS,writes,erases);}return 0;
}
