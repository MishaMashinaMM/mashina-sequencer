/* SPDX-License-Identifier: GPL-3.0-only
 * Sequencer NOR record store. All addresses are relative to the reserved
 * region. Foreground only; no flash HAL access or allocation in audio IRQ.
 * A zero-length record is a tombstone. Record keys are nonzero and stable.
 */
#ifndef SEQUENCER_STORE_H
#define SEQUENCER_STORE_H
#include <stdint.h>
#include <stddef.h>
#ifndef SQST_FREESTANDING
#include <string.h>
#endif

#ifndef SQST_SECTOR
#define SQST_SECTOR 4096u
#endif
#ifndef SQST_SECTORS
#define SQST_SECTORS 24u
#endif
#ifndef SQST_RESERVE
#define SQST_RESERVE 4u
#endif
#define SQST_HEADER 16u
#define SQST_MAX (SQST_SECTOR-SQST_HEADER-4u)
#define SQST_MAGIC 0x3153u
#define SQST_COMMIT 0x00u
/* Offset units of four bytes, sorted by the record key in NOR.
 * Every unique key (including tombstones) fits at worst-case geometry. */
#define SQST_INDEX_CAP ((SQST_SECTOR/20u)*SQST_SECTORS)
_Static_assert(SQST_SECTOR*SQST_SECTORS/4u<=65536u,"offset index fits uint16_t");
enum { SQST_OK=0, SQST_IO=-1, SQST_FULL=-2, SQST_MISSING=-3,
       SQST_INVALID=-4, SQST_SMALL=-5 };
typedef struct {
    void *ctx;
    int (*read)(void *,uint32_t,uint8_t *,uint32_t);
    int (*write)(void *,uint32_t,const uint8_t *,uint32_t);
    int (*erase)(void *,uint32_t);
} sqst_io_t;
typedef struct {
    uint16_t end; /* validated prefix */
    uint8_t open; /* remaining suffix verified erased */
} sqst_sector_t;
typedef struct {
    sqst_io_t io;
    sqst_sector_t sector[SQST_SECTORS];
    uint32_t generation;
    uint16_t *index;
    uint16_t index_count,index_cap;
    uint8_t ready;
} sqst_t;
typedef struct {uint32_t key,gen,off;uint16_t len;} sqst_record_t;

static inline uint32_t sqst_u16(const uint8_t *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8;}
static inline uint32_t sqst_u32(const uint8_t *p){return sqst_u16(p)|(sqst_u16(p+2)<<16);}
static inline void sqst_w16(uint8_t *p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static inline void sqst_w32(uint8_t *p,uint32_t v){sqst_w16(p,v);sqst_w16(p+2,v>>16);}
static inline uint32_t sqst_span(uint32_t n){return (SQST_HEADER+n+1u+3u)&~3u;}
static inline uint32_t sqst_crc(uint32_t c,const uint8_t *p,uint32_t n){
    while(n--){c^=*p++;for(unsigned b=0;b<8;b++)c=(c>>1)^(0xedb88320u & (0u-(c&1u)));}
    return c;
}
static inline int sqst_read(const sqst_t *s,uint32_t off,uint8_t *p,uint32_t n){
    if(off>SQST_SECTOR*SQST_SECTORS||n>SQST_SECTOR*SQST_SECTORS-off)return SQST_INVALID;
    return s->io.read(s->io.ctx,off,p,n)?SQST_IO:SQST_OK;
}
static inline int sqst_write(sqst_t *s,uint32_t off,const uint8_t *p,uint32_t n){
    if(off>SQST_SECTOR*SQST_SECTORS||n>SQST_SECTOR*SQST_SECTORS-off)return SQST_INVALID;
    if(s->io.write(s->io.ctx,off,p,n)){s->ready=0;return SQST_IO;}
    return SQST_OK;
}
static inline int sqst_erased(const sqst_t *s,uint32_t off,uint32_t n){
    uint8_t buf[64];while(n){uint32_t z=n>sizeof buf?sizeof buf:n;
        if(sqst_read(s,off,buf,z))return SQST_IO;
        for(uint32_t j=0;j<z;j++)if(buf[j]!=255u)return 0;
        off+=z;n-=z;
    }return 1;
}
static inline int sqst_crc_flash(const sqst_t *s,uint32_t off,uint32_t n,uint32_t *crc){
    uint8_t buf[64];while(n){uint32_t z=n>sizeof buf?sizeof buf:n;
        if(sqst_read(s,off,buf,z))return SQST_IO;
        *crc=sqst_crc(*crc,buf,z);off+=z;n-=z;
    }return SQST_OK;
}
/* Iterate validated records, including older versions and tombstones. */
static inline int sqst_record(const sqst_t *s,uint32_t off,sqst_record_t *r){
    uint8_t h[SQST_HEADER];
    if(sqst_read(s,off,h,sizeof h))return SQST_IO;
    r->off=off;r->len=(uint16_t)sqst_u16(h+2);r->key=sqst_u32(h+4);r->gen=sqst_u32(h+8);
    if(sqst_u16(h)!=SQST_MAGIC||r->len>SQST_MAX||!r->key||!r->gen)return SQST_IO;
    return SQST_OK;
}
/* Lower-bound search; reads only record headers, never payloads.
 * The caller may supply a full-size index, or use the linear fallback.
 */
static inline int sqst_index_pos(const sqst_t *s,uint32_t key,uint32_t *pos,sqst_record_t *out){
    uint32_t lo=0,hi=s->index_count;
    while(lo<hi){
        uint32_t mid=lo+(hi-lo)/2u;sqst_record_t r;
        if(sqst_record(s,(uint32_t)s->index[mid]*4u,&r))return SQST_IO;
        if(r.key<key)lo=mid+1u;else hi=mid;
    }
    *pos=lo;
    if(lo==s->index_count)return SQST_MISSING;
    sqst_record_t r;if(sqst_record(s,(uint32_t)s->index[lo]*4u,&r))return SQST_IO;
    if(r.key!=key)return SQST_MISSING;
    if(out)*out=r;
    return SQST_OK;
}
static inline int sqst_index_publish(sqst_t *s,const sqst_record_t *r,int relocated){
    if(!s->index)return SQST_OK;
    uint32_t pos;sqst_record_t old;
    int rc=sqst_index_pos(s,r->key,&pos,&old);
    if(!rc){
        /* GC must repoint to the verified copy BEFORE erasing the source,
         * regardless of address order. Mount ties are deterministic. */
        if(r->gen>old.gen||(r->gen==old.gen&&(relocated||r->off>old.off)))
            s->index[pos]=(uint16_t)(r->off/4u);
        return SQST_OK;
    }
    if(rc!=SQST_MISSING)return rc;
    if(s->index_count>=s->index_cap)return SQST_FULL;
    for(uint32_t j=s->index_count;j>pos;j--)s->index[j]=s->index[j-1u];
    s->index[pos]=(uint16_t)(r->off/4u);s->index_count++;
    return SQST_OK;
}
/* Iterate newest nondeleted objects of a key namespace in stable-ID order.
 * cursor is an index position, initialized to zero by caller. */
static inline int sqst_index_next(const sqst_t *s,uint32_t *cursor,uint32_t mask,uint32_t kind,sqst_record_t *out){
    if(!s->ready||!s->index||!cursor||!out)return SQST_INVALID;
    while(*cursor<s->index_count){
        sqst_record_t r;
        if(sqst_record(s,(uint32_t)s->index[(*cursor)++]*4u,&r))return SQST_IO;
        if(r.len&&(r.key&mask)==kind){*out=r;return SQST_OK;}
    }return SQST_MISSING;
}
static inline int sqst_mount_index(sqst_t *s,sqst_io_t io,uint16_t *index,uint32_t cap){
    memset(s,0,sizeof *s);s->io=io;
    if(!io.read||!io.write||!io.erase||(index&&cap<SQST_INDEX_CAP))return SQST_INVALID;
    s->index=index;s->index_cap=index?(uint16_t)SQST_INDEX_CAP:0;
    for(uint32_t k=0;k<SQST_SECTORS;k++){
        uint32_t base=k*SQST_SECTOR,pos=0;uint8_t h[SQST_HEADER],mark;
        while(SQST_SECTOR-pos>=sqst_span(0)){
            if(sqst_read(s,base+pos,h,sizeof h))return SQST_IO;
            uint32_t len=sqst_u16(h+2),key=sqst_u32(h+4),gen=sqst_u32(h+8);
            if(sqst_u16(h)!=SQST_MAGIC||!key||!gen||len>SQST_MAX||sqst_span(len)>SQST_SECTOR-pos)break;
            if(sqst_read(s,base+pos+SQST_HEADER+len,&mark,1))return SQST_IO;
            if(mark!=SQST_COMMIT)break;
            uint32_t c=sqst_crc(~0u,h,12);
            if(sqst_crc_flash(s,base+pos+SQST_HEADER,len,&c))return SQST_IO;
            if((~c)!=sqst_u32(h+12))break;
            sqst_record_t r={key,gen,base+pos,(uint16_t)len};
            int rc=sqst_index_publish(s,&r,0);if(rc)return rc;
            if(gen>s->generation)s->generation=gen;
            pos+=sqst_span(len);
        }
        s->sector[k].end=(uint16_t)pos;
        int blank=sqst_erased(s,base+pos,SQST_SECTOR-pos);
        if(blank<0)return blank;
        s->sector[k].open=(uint8_t)blank;
    }
    s->ready=1;return SQST_OK;
}
static inline int sqst_mount(sqst_t *s,sqst_io_t io){return sqst_mount_index(s,io,0,0);}
static inline int sqst_find(const sqst_t *s,uint32_t key,sqst_record_t *out){
    if(!s->ready||!key)return SQST_INVALID;
    if(s->index){uint32_t pos;return sqst_index_pos(s,key,&pos,out);}
    sqst_record_t best={0,0,0,0};
    for(uint32_t k=0;k<SQST_SECTORS;k++){
        uint32_t base=k*SQST_SECTOR;
        for(uint32_t p=0;p<s->sector[k].end;){
            sqst_record_t r;if(sqst_record(s,base+p,&r))return SQST_IO;
            if(r.key==key&&(r.gen>best.gen||(r.gen==best.gen&&r.off>best.off)))best=r;
            p+=sqst_span(r.len);
        }
    }
    if(!best.gen)return SQST_MISSING;
    *out=best;return SQST_OK;
}
static inline int sqst_get(const sqst_t *s,uint32_t key,uint8_t *dst,uint32_t cap,uint32_t *len){
    sqst_record_t r;int rc=sqst_find(s,key,&r);if(rc)return rc;
    if(!r.len)return SQST_MISSING;
    if(len)*len=r.len;
    if(cap<r.len||!dst)return SQST_SMALL;
    return sqst_read(s,r.off+SQST_HEADER,dst,r.len);
}
/* The commit byte is programmed only after header and payload readback.
 * Header/payload are written from RAM. Copying for GC streams through a
 * 64-byte RAM buffer, retaining the original generation and CRC. */
static inline int sqst_append(sqst_t *s,uint32_t k,uint32_t key,uint32_t gen,
                              const uint8_t *data,uint32_t len,const sqst_record_t *copy){
    uint32_t off=k*SQST_SECTOR+s->sector[k].end,span=sqst_span(len);
    uint8_t h[SQST_HEADER],check[SQST_HEADER],buf[64],mark=SQST_COMMIT;
    if(!s->sector[k].open||span>(uint32_t)SQST_SECTOR-s->sector[k].end)return SQST_FULL;
    if(copy){
        if(sqst_read(s,copy->off,h,sizeof h))return SQST_IO;
    }else{
        sqst_w16(h,SQST_MAGIC);sqst_w16(h+2,len);sqst_w32(h+4,key);sqst_w32(h+8,gen);
        sqst_w32(h+12,~sqst_crc(sqst_crc(~0u,h,12),data,len));
    }
    /* Any failure after starting a mutation requires a remount. */
    if(sqst_write(s,off,h,sizeof h))goto fail;
    for(uint32_t p=0;p<len;){
        uint32_t n=len-p;if(n>sizeof buf)n=sizeof buf;
        if(copy){if(sqst_read(s,copy->off+SQST_HEADER+p,buf,n))goto fail;}
        else memcpy(buf,data+p,n);
        if(sqst_write(s,off+SQST_HEADER+p,buf,n))goto fail;
        p+=n;
    }
    if(sqst_read(s,off,check,sizeof check)||memcmp(check,h,sizeof h))goto fail;
    uint32_t crc=sqst_crc(~0u,h,12);
    if(sqst_crc_flash(s,off+SQST_HEADER,len,&crc)||(~crc)!=sqst_u32(h+12))goto fail;
    if(sqst_write(s,off+SQST_HEADER+len,&mark,1))goto fail;
    if(sqst_read(s,off+SQST_HEADER+len,&mark,1)||mark!=SQST_COMMIT)goto fail;
    s->sector[k].end=(uint16_t)(s->sector[k].end+span);
    sqst_record_t r={key,gen,off,(uint16_t)len};
    if(sqst_index_publish(s,&r,copy!=0))goto fail;
    return SQST_OK;
fail:
    s->ready=0;return SQST_IO;
}
static inline int sqst_is_latest(const sqst_t *s,const sqst_record_t *r){
    sqst_record_t best;int rc=sqst_find(s,r->key,&best);
    return rc?rc:(best.off==r->off);
}
static inline int sqst_erase(sqst_t *s,uint32_t k){
    uint32_t off=k*SQST_SECTOR;
    if(s->io.erase(s->io.ctx,off)||sqst_erased(s,off,SQST_SECTOR)!=1){s->ready=0;return SQST_IO;}
    s->sector[k].end=0;s->sector[k].open=1;return SQST_OK;
}
/* Reclaim a sector with enough obsolete bytes to fit the pending record.
 * A victim is erased only after ALL its latest records (even tombstones)
 * have been copied and verified. Duplicate generations are identical;
 * address order is only a deterministic tie-break after a reset.
 */
static inline int sqst_reclaim(sqst_t *s,uint32_t need,uint32_t *target){
    uint32_t dest=SQST_SECTORS,victim=SQST_SECTORS,best_live=SQST_SECTOR+1u;
    for(uint32_t k=0;k<SQST_SECTORS;k++)
        if(!s->sector[k].end&&s->sector[k].open){dest=k;break;}
    for(uint32_t k=0;k<SQST_SECTORS;k++){
        if(!s->sector[k].end&&s->sector[k].open)continue;
        uint32_t live=0,base=k*SQST_SECTOR;
        for(uint32_t p=0;p<s->sector[k].end;){
            sqst_record_t r;if(sqst_record(s,base+p,&r))return SQST_IO;
            int latest=sqst_is_latest(s,&r);if(latest<0)return latest;
            if(latest)live+=sqst_span(r.len);
            p+=sqst_span(r.len);
        }
        if(live+need<=SQST_SECTOR&&live<best_live&&(!live||dest<SQST_SECTORS)){
            victim=k;best_live=live;
        }
    }
    if(victim==SQST_SECTORS)return SQST_FULL;
    if(!best_live){
        int rc=sqst_erase(s,victim);if(rc)return rc;*target=victim;return SQST_OK;
    }
    uint32_t base=victim*SQST_SECTOR;
    for(uint32_t p=0;p<s->sector[victim].end;){
        sqst_record_t r;if(sqst_record(s,base+p,&r))return SQST_IO;
        int latest=sqst_is_latest(s,&r);if(latest<0)return latest;
        if(latest){int rc=sqst_append(s,dest,r.key,r.gen,0,r.len,&r);if(rc)return rc;}
        p+=sqst_span(r.len);
    }
    int rc=sqst_erase(s,victim);if(rc)return rc;*target=dest;return SQST_OK;
}
static inline int sqst_put(sqst_t *s,uint32_t key,const uint8_t *data,uint32_t len){
    if(!s->ready||!key||len>SQST_MAX||(len&&!data)||s->generation==UINT32_MAX)return SQST_INVALID;
    uint32_t need=sqst_span(len),target=SQST_SECTORS,blank=SQST_SECTORS,nblank=0;
    for(uint32_t k=0;k<SQST_SECTORS;k++){
        if(!s->sector[k].open)continue;
        if(!s->sector[k].end){blank=k;nblank++;continue;}
        if(need<=(uint32_t)SQST_SECTOR-s->sector[k].end){target=k;break;}
    }
    if(target==SQST_SECTORS){
        if(nblank>SQST_RESERVE||(!len&&nblank>1u))target=blank;
        else {int rc=sqst_reclaim(s,need,&target);if(rc)return rc;}
    }
    int rc=sqst_append(s,target,key,s->generation+1u,data,len,0);
    if(!rc)s->generation++;
    return rc;
}
static inline int sqst_delete(sqst_t *s,uint32_t key){return sqst_put(s,key,0,0);}
#endif
