/* SPDX-License-Identifier: GPL-3.0-only
 * DRUM-SMP shared storage format and host transaction reference.
 * All offsets are physical flash offsets, except logical bank positions.
 * 32 variable-length signed 8-bit PCM samples; guarded single-bank storage.
 * SMP4: 32 descriptors and a four-page metadata header.
 */
#ifndef DRUM_SMP_BANK_H
#define DRUM_SMP_BANK_H
#include <stdint.h>
#ifndef SMP_FREESTANDING
#include <string.h>
#endif
#define SMP_SECTOR 4096u
#define SMP_PAGE 256u
#define SMP_HEADER 1024u
#define SMP_MAGIC "SMP4"
#define SMP_VERSION 4u
#define SMP_HEADER_CRC (SMP_HEADER-4u)
#define SMP_SLOTS 32u
/* One bank: all former A/B sectors, application tail first (factory collection is installed by the loader). SMP4 deliberately
 * rejects older headers; export the old sample collection before updating. */
#if defined(SMP_COMPACT_DRUMS) || (defined(SMP_EXPANDED_HOST_TEST) && !defined(SMP_FREESTANDING))
#define SMP_BANK_SECTORS 120u
#else
#define SMP_BANK_SECTORS 16u
#endif
#define SMP_BANK_BYTES (SMP_BANK_SECTORS*SMP_SECTOR)
#define SMP_DATA_BYTES (SMP_BANK_BYTES-SMP_HEADER)
static const uint32_t smp_sectors[1][SMP_BANK_SECTORS]={
    {
#if SMP_BANK_SECTORS == 120u
    0x71000u,0x72000u,0x73000u,0x74000u,0x75000u,0x76000u,0x77000u,0x78000u,0x79000u,0x7A000u,0x7B000u,0x7C000u,0x7D000u,0x7E000u,0x7F000u,0x80000u,0x81000u,0x82000u,0x83000u,0x84000u,0x85000u,0x86000u,0x87000u,0x88000u,0x89000u,0x8A000u,0x8B000u,0x8C000u,0x8D000u,0x8E000u,0x8F000u,0x90000u,0x91000u,0x92000u,
#endif
    0x97000u,0x98000u,0x99000u,0x9A000u,0x9B000u,0x9C000u,0x9D000u,0x9E000u,0xDC000u,0xDD000u,0xDE000u,0xDF000u,0xE5000u,0xE6000u,0xE7000u,0x9F000u
#if SMP_BANK_SECTORS == 120u
    ,0xB6000u,0xB7000u,0xB8000u,0xB9000u,0xBA000u,0xBB000u,0xBC000u,0xBD000u,0xBE000u,0xBF000u,0xC0000u,0xC1000u,0xC2000u,0xC3000u,0xC4000u,0xC5000u,0xC6000u,0xC7000u,0xC8000u,0xC9000u,0xCA000u,0xCB000u
    /* Reclaimed kit banks, retired projects, shortened application. */
    ,0xA6000u,0xA7000u,0xA8000u,0xA9000u,0xAA000u,0xAB000u,0xAC000u,0xAD000u,0xAE000u,0xAF000u,0xB0000u,0xB1000u,0xB2000u,0xB3000u,0xB4000u,0xB5000u
    ,0xD0000u,0xD1000u,0xD2000u,0xD3000u,0xD4000u,0xD5000u,0xD8000u,0xD9000u
    /* Reclaimed sequencer store; keep original physical sector order. */
    ,0x59000u,0x5A000u,0x5B000u,0x5C000u,0x5D000u,0x5E000u,0x5F000u,0x60000u,0x61000u,0x62000u,0x63000u,0x64000u,0x65000u,0x66000u,0x67000u,0x68000u,0x69000u,0x6A000u,0x6B000u,0x6C000u,0x6D000u,0x6E000u,0x6F000u,0x70000u
#endif
    }
};
static inline uint32_t smp_address(unsigned bank,uint32_t logical)
{
    return bank==0u&&logical<SMP_BANK_BYTES?
        smp_sectors[0][logical/SMP_SECTOR]+logical%SMP_SECTOR:UINT32_MAX;
}
typedef struct {
    int (*read)(void *,uint32_t,void *,uint32_t);
    int (*erase)(void *,uint32_t);
    int (*program)(void *,uint32_t,const void *,uint32_t);
    void *ctx;
} smp_io_t;
typedef int (*smp_source_t)(void *,uint32_t,uint8_t *,uint32_t);
enum {SMP_OK,SMP_INVALID,SMP_IO,SMP_EMPTY,SMP_OWNERSHIP};
static inline uint32_t smp_get32(const uint8_t *p)
{
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline void smp_put32(uint8_t *p,uint32_t v)
{
    for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(i*8u));
}
static inline uint32_t smp_crc_add(uint32_t c,const uint8_t *p,uint32_t n)
{
    while(n--){c^=*p++;for(unsigned k=0;k<8;k++)c=(c>>1)^((0u-(c&1u))&0xEDB88320u);}
    return c;
}
/* Header: magic, version, sequence, total bytes, payload CRC; 32 x
 * (offset, length, rate, name[16]); zero padding; CRC at byte 1020.
 * Offsets relative to packed payload, with no holes or unused audio bytes.
 * Empty slots retain an all-zero descriptor. */
#define SMP_DESC 20u
#define SMP_DESC_BYTES 28u
static inline int smp_metadata_valid(const uint8_t *h)
{
    uint32_t used=smp_get32(h+12),next=0;
    if(used>SMP_DATA_BYTES)return 0;
    for(unsigned i=0;i<SMP_SLOTS;i++){
        const uint8_t *d=h+SMP_DESC+i*SMP_DESC_BYTES;
        uint32_t off=smp_get32(d),len=smp_get32(d+4),rate=smp_get32(d+8);
        if(!len){for(unsigned j=0;j<SMP_DESC_BYTES;j++)if(d[j])return 0;continue;}
        if(off!=next||len>used-next||(rate!=8000u&&rate!=11025u&&rate!=16000u&&rate!=22050u&&rate!=32000u))return 0;
        int named=0,ended=0;
        for(unsigned j=12;j<28;j++){
            unsigned c=d[j];if(!c){ended=1;continue;}
            if(ended||c<32u||c>126u)return 0;
            if(c!=' ')named=1;
        }
        if(!named)return 0;
        next+=len;
    }
    for(unsigned j=SMP_DESC+SMP_SLOTS*SMP_DESC_BYTES;j<SMP_HEADER_CRC;j++)if(h[j])return 0;
    return next==used;
}
/* Never read across a physical sector boundary; the bank is segmented. */
static inline int smp_read(const smp_io_t *io,unsigned bank,uint32_t pos,void *dest,uint32_t n)
{
    uint8_t *p=dest;
    if(bank!=0u||pos>SMP_BANK_BYTES||n>SMP_BANK_BYTES-pos)return SMP_INVALID;
    while(n){
        uint32_t count=SMP_SECTOR-pos%SMP_SECTOR;if(count>n)count=n;
        if(io->read(io->ctx,smp_address(bank,pos),p,count))return SMP_IO;
        pos+=count;p+=count;n-=count;
    }
    return SMP_OK;
}
static inline int smp_valid(const smp_io_t *io,unsigned bank,uint8_t *h)
{
    uint8_t page[SMP_PAGE];
    if(smp_read(io,bank,0,h,SMP_HEADER)||memcmp(h,SMP_MAGIC,4)||smp_get32(h+4)!=SMP_VERSION||
       smp_get32(h+SMP_HEADER_CRC)!=~smp_crc_add(~0u,h,SMP_HEADER_CRC)||!smp_metadata_valid(h))return 0;
    uint32_t used=smp_get32(h+12),crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(smp_read(io,bank,SMP_HEADER+off,page,n))return 0;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    return ~crc==smp_get32(h+16);
}
/* Read-only selection; no automatic formatting or erasing on boot. */
static inline int smp_current(const smp_io_t *io,uint8_t *h)
{
    return smp_valid(io,0,h)?0:-1;
}
/* Prototype streaming commit. Metadata must be checked before erase.
 * Caller must hold the device's storage lock and silence audio for I/O.
 * For the first initialization ONLY, require separate approval to reclaim
 * obsolete sectors. A failed first initialization can be explicitly retried.
 * A destructive write can invalidate the old collection; never play until validated.
 * Source must be external to the bank being erased and replayable.
 * expected_crc is independently supplied by the sender.
 * Full-size buffering in RAM is deliberately not required. */
static inline int smp_commit(const smp_io_t *io,const uint8_t *metadata,
                             smp_source_t source,void *source_ctx,
                             uint32_t expected_crc,int approve_first)
{
    uint8_t h[SMP_HEADER],previous[SMP_HEADER],page[SMP_PAGE];
    memcpy(h,metadata,SMP_HEADER);
    if(!smp_metadata_valid(h))return SMP_INVALID;
    int cur=smp_current(io,previous);
    if(cur<0&&!approve_first)return SMP_OWNERSHIP;
    unsigned to=0u;
    uint32_t used=smp_get32(h+12),crc=~0u;
    if(used&&!source)return SMP_INVALID;
    /* Preflight complete incoming payload before destructive operations.
     * This also verifies the source is replayable and checks its checksum. */
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(source(source_ctx,off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    if(~crc!=expected_crc)return SMP_INVALID;
    memcpy(h,SMP_MAGIC,4);smp_put32(h+4,SMP_VERSION);
    smp_put32(h+8,cur<0?1u:smp_get32(previous+8)+1u);
    smp_put32(h+16,expected_crc);smp_put32(h+SMP_HEADER_CRC,~smp_crc_add(~0u,h,SMP_HEADER_CRC));
    for(unsigned s=0;s<SMP_BANK_SECTORS;s++)if(io->erase(io->ctx,smp_sectors[to][s]))return SMP_IO;
    crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(source(source_ctx,off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);
        if(io->program(io->ctx,smp_address(to,SMP_HEADER+off),page,n))return SMP_IO;
        off+=n;
    }
    if(~crc!=expected_crc)return SMP_INVALID;
    /* Verify all audio bytes before making the new generation visible. */
    crc=~0u;
    for(uint32_t off=0;off<used;){
        uint32_t n=used-off;if(n>SMP_PAGE)n=SMP_PAGE;
        if(smp_read(io,to,SMP_HEADER+off,page,n))return SMP_IO;
        crc=smp_crc_add(crc,page,n);off+=n;
    }
    if(~crc!=expected_crc)return SMP_IO;
    /* Write descriptor continuation first; magic/commit page last. */
    for(uint32_t at=SMP_PAGE;at<SMP_HEADER;at+=SMP_PAGE)
        if(io->program(io->ctx,smp_address(to,at),h+at,SMP_PAGE))return SMP_IO;
    if(io->program(io->ctx,smp_address(to,0),h,SMP_PAGE))return SMP_IO;
    if(!smp_valid(io,to,previous)||memcmp(previous,h,SMP_HEADER))return SMP_IO;
    return SMP_OK;
}
#endif
