/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../firmware/src/drum_smp_bank.h"
static uint8_t nor[0x100000],baseline[0x100000],a[SMP_DATA_BYTES],b[SMP_DATA_BYTES];
static int fail=-1,ops;
static uint32_t partial;
static int owned(uint32_t off,uint32_t n){
    for(unsigned bank=0;bank<1;bank++)for(unsigned s=0;s<SMP_BANK_SECTORS;s++){
        uint32_t lo=smp_sectors[bank][s];
        if(off>=lo&&off<lo+SMP_SECTOR&&n<=lo+SMP_SECTOR-off)return 1;
    }return 0;
}
static int read_flash(void *ctx,uint32_t off,void *p,uint32_t n){
    (void)ctx;assert(owned(off,n));memcpy(p,nor+off,n);return 0;
}
static int erase_flash(void *ctx,uint32_t off){
    (void)ctx;assert(owned(off,SMP_SECTOR)&&off%SMP_SECTOR==0);
    if(ops++==fail){memset(nor+off,255,partial);return 1;}
    memset(nor+off,255,SMP_SECTOR);return 0;
}
static int program_flash(void *ctx,uint32_t off,const void *src,uint32_t n){
    (void)ctx;assert(owned(off,n)&&off%SMP_PAGE+n<=SMP_PAGE);
    int cut=ops++==fail;const uint8_t *p=src;
    uint32_t count=cut&&partial<n?partial:n;
    for(uint32_t i=0;i<count;i++){assert((nor[off+i]&p[i])==p[i]);nor[off+i]&=p[i];}
    return cut;
}
static int source(void *ctx,uint32_t off,uint8_t *p,uint32_t n){
    assert(off<=SMP_DATA_BYTES&&n<=SMP_DATA_BYTES-off);
    memcpy(p,(uint8_t *)ctx+off,n);return 0;
}
static void header(uint8_t *h){
    memset(h,0,SMP_HEADER);smp_put32(h+12,SMP_DATA_BYTES);
    const uint32_t rates[]={8000,11025,16000,22050,32000};
    uint32_t off=0;
    for(unsigned i=0;i<SMP_SLOTS;i++){
        uint8_t *d=h+SMP_DESC+i*SMP_DESC_BYTES;
        uint32_t len=i==SMP_SLOTS-1?SMP_DATA_BYTES-off:123u+i*7u;
        smp_put32(d,off);smp_put32(d+4,len);smp_put32(d+8,rates[i%5]);
        snprintf((char *)d+12,16,"SAMPLE %u",i+1);off+=len;
    }
    assert(smp_metadata_valid(h));
}
int main(void){
    const smp_io_t io={read_flash,erase_flash,program_flash,NULL};
    uint8_t h[SMP_HEADER],v[SMP_HEADER],page[SMP_PAGE];
    /* Check every byte of the proposed storage layout. */
    unsigned total=0;
    for(unsigned bank=0;bank<1;bank++)for(unsigned s=0;s<SMP_BANK_SECTORS;s++){
        uint32_t p=smp_sectors[bank][s];assert(p%4096==0);
        assert((p>=0x97000&&p<0xA0000)||(p>=0xDC000&&p<0xE0000)||(p>=0xE5000&&p<0xE8000)||(SMP_BANK_SECTORS==120u&&p>=0xA6000&&p<0xCC000)||(SMP_BANK_SECTORS==120u&&((p>=0x59000&&p<0x93000)||(p>=0xD0000&&p<0xD6000)||(p>=0xD8000&&p<0xDA000))));
        for(unsigned i=0;i<bank*SMP_BANK_SECTORS+s;i++)assert(p!=smp_sectors[i/SMP_BANK_SECTORS][i%SMP_BANK_SECTORS]);
        assert(smp_address(bank,s*4096)==p);total+=4096;
    }assert(total==SMP_BANK_BYTES);
    for(uint32_t i=0;i<SMP_DATA_BYTES;i++){a[i]=(uint8_t)(i*29);b[i]=(uint8_t)(i*71+11);}
    uint32_t ca=~smp_crc_add(~0u,a,sizeof a),cb=~smp_crc_add(~0u,b,sizeof b);
    memset(nor,0x55,sizeof nor);header(h);
    assert(smp_current(&io,v)<0);
    assert(smp_commit(&io,h,source,a,ca,0)==SMP_OWNERSHIP&&ops==0);
    assert(smp_commit(&io,h,source,a,ca^1u,1)==SMP_INVALID&&ops==0);
    assert(smp_commit(&io,h,source,a,ca,1)==SMP_OK);
    assert(smp_current(&io,v)==0&&smp_get32(v+16)==ca);
    memcpy(baseline,nor,sizeof nor);
    ops=0;assert(smp_commit(&io,h,source,b,cb,0)==SMP_OK);
    int nops=ops;assert(smp_current(&io,v)==0&&smp_get32(v+16)==cb);
    for(uint32_t off=0;off<SMP_DATA_BYTES;off+=SMP_PAGE){
        assert(!smp_read(&io,0,SMP_HEADER+off,page,SMP_PAGE));
        assert(!memcmp(page,b+off,SMP_PAGE));
    }
    const uint32_t cuts[]={0,1,127};
    for(int cut=0;cut<nops;cut++)for(unsigned j=0;j<3;j++){
        memcpy(nor,baseline,sizeof nor);ops=0;fail=cut;partial=cuts[j];
        assert(smp_commit(&io,h,source,b,cb,0)!=SMP_OK);
        int chosen=smp_current(&io,v);
        assert(chosen==-1||chosen==0);if(chosen==0)assert(smp_get32(v+16)==ca||smp_get32(v+16)==cb);
        for(uint32_t i=0;i<sizeof nor;i+=SMP_SECTOR)if(!owned(i,SMP_SECTOR))assert(!memcmp(nor+i,baseline+i,SMP_SECTOR));
        fail=-1;ops=0;assert(smp_commit(&io,h,source,b,cb,1)==SMP_OK);
        assert(smp_current(&io,v)>=0&&smp_get32(v+16)==cb);
    }
    /* Corruption invalidates the collection rather than playing damaged audio. */
    memcpy(nor,baseline,sizeof nor);fail=-1;ops=0;
    assert(smp_commit(&io,h,source,b,cb,0)==SMP_OK);
    nor[smp_address(0,8192)+31]^=1;assert(smp_current(&io,v)==-1);
    printf("PASS: %u bytes physical map, %u byte payload, 16 variable slots, torn updates and retries\n",total,SMP_DATA_BYTES);
}
