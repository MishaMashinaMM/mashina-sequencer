/* SPDX-License-Identifier: GPL-3.0-only
 * Object layer for the sequencer NOR store. Stable IDs are 1..65535.
 * A song is published by a single manifest after all inactive-bank chunks
 * commit. No entire song or decoded catalog has to fit in RAM.
 * This API is foreground only. The transport will use separate caches.
 */
#ifndef SEQUENCER_OBJECTS_H
#define SEQUENCER_OBJECTS_H
#include "sequencer_store.h"
#include "sequencer_pattern_codec.h"
#define SQOB_PAT (1u<<24)
#define SQOB_SONG (2u<<24)
#define SQOB_CHUNK (3u<<24)
#define SQOB_LIVE (4u<<24)
#define SQOB_KIND (255u<<24)
#define SQOB_ROWS_PER_CHUNK 256u
#define SQOB_MAX_ROWS (128u*SQOB_ROWS_PER_CHUNK)
#define SQOB_MANIFEST 32u /* version 1 */
#define SQOB_PERF_BYTES 60u
#define SQOB_MANIFEST_MAX (SQOB_MANIFEST+SQOB_PERF_BYTES)
#define SQOB_PERF_EQ 32u
#define SQOB_PERF_FX 36u
#define SQOB_PERF_LIVE 59u
#define SQOB_LIVE_BYTES 72u
#define SQOB_LIVE_BANKS 16u
#define SQOB_LIVE_GLOBAL 17u
#define SQOB_REFERENCED (-6)
typedef struct {uint16_t pattern,bpm;uint8_t repeat;} sqob_row_t;
typedef struct {
    char name[17];
    uint16_t rows,bpm,countpat;
    uint8_t kit,repeat,level,count,random,bank;
    int8_t trn;
    uint8_t perf_present,perf[SQOB_PERF_BYTES];
} sqob_song_t;
typedef struct {
    uint16_t pattern[16],bpm;
    uint8_t channel[16],note[16],level;
    int8_t trn,filter;
} sqob_live_t;
typedef int (*sqob_row_source)(void *,uint32_t,sqob_row_t *);
static inline uint32_t sqob_key(uint32_t kind,uint16_t id){return kind|id;}
static inline uint32_t sqob_chunk_key(uint16_t id,uint32_t bank,uint32_t chunk){
    return SQOB_CHUNK|((uint32_t)id<<8)|(bank<<7)|chunk;
}
static inline uint32_t sqob_chunks(uint32_t rows){return (rows+SQOB_ROWS_PER_CHUNK-1u)/SQOB_ROWS_PER_CHUNK;}
static inline int sqob_exists(const sqst_t *s,uint32_t key){
    sqst_record_t r;int rc=sqst_find(s,key,&r);
    return rc==SQST_MISSING?0:rc?rc:r.len?1:0;
}
static inline int sqob_pattern_exists(const sqst_t *s,uint16_t id){
    if(!id)return 0;
    return sqob_exists(s,sqob_key(SQOB_PAT,id));
}
static inline int sqob_pattern_save(sqst_t *s,uint16_t id,const sq_pat_t *p,uint8_t *scratch,uint32_t cap){
    if(!id||!p||!scratch)return SQST_INVALID;
    uint32_t n=sq_code_encode(p,scratch,cap);
    return n?sqst_put(s,sqob_key(SQOB_PAT,id),scratch,n):SQST_INVALID;
}
static inline int sqob_pattern_load(const sqst_t *s,uint16_t id,sq_pat_t *p,uint8_t *scratch,uint32_t cap){
    if(!id||!p||!scratch)return SQST_INVALID;
    uint32_t n=0;int rc=sqst_get(s,sqob_key(SQOB_PAT,id),scratch,cap,&n);
    if(rc)return rc;
    return sq_code_decode(p,scratch,n)?SQST_OK:SQST_INVALID;
}
static inline int sqob_name_valid(const char *name){
    uint32_t n=0;while(n<16&&name[n]){
        if((uint8_t)name[n]<32u||(uint8_t)name[n]>126u)return 0;
        n++;
    }return n&&!name[n];
}
static inline int sqob_song_valid(const sqob_song_t *v){
    return sqob_name_valid(v->name)&&v->rows<=SQOB_MAX_ROWS&&v->bpm>=30&&v->bpm<=300&&
           v->kit>=1&&v->kit<=8&&v->repeat>=1&&v->repeat<=128&&v->level<=100&&
           v->count>=1&&v->count<=8&&v->random<=100&&v->trn>=-36&&v->trn<=36&&v->bank<=1&&v->perf_present<=1;
}
static inline uint32_t sqob_song_size(const sqob_song_t *v){return v->perf_present?SQOB_MANIFEST_MAX:SQOB_MANIFEST;}
static inline uint32_t sqob_song_encode(const sqob_song_t *v,uint8_t *b){
    uint32_t nbytes=sqob_song_size(v);
    memset(b,0,SQOB_MANIFEST);b[0]=v->perf_present?2:1;b[1]=v->bank;
    sqst_w16(b+2,v->rows);sqst_w16(b+4,v->bpm);sqst_w16(b+6,v->countpat);
    b[8]=v->kit;b[9]=v->repeat;b[10]=v->level;b[11]=v->count;b[12]=v->random;
    b[13]=(uint8_t)(v->trn+36);
    uint32_t n=0;while(n<16u&&v->name[n])n++;
    memcpy(b+16,v->name,n);
    if(v->perf_present)memcpy(b+SQOB_MANIFEST,v->perf,SQOB_PERF_BYTES);
    return nbytes;
}
static inline int sqob_song_decode(sqob_song_t *v,const uint8_t *b,uint32_t n){
    if(n<SQOB_MANIFEST||!((b[0]==1&&n==SQOB_MANIFEST)||(b[0]==2&&n==SQOB_MANIFEST_MAX))||b[13]>72u||b[14]||b[15])return SQST_INVALID;
    memset(v,0,sizeof *v);v->bank=b[1];v->rows=sqst_u16(b+2);v->bpm=sqst_u16(b+4);v->countpat=sqst_u16(b+6);
    v->kit=b[8];v->repeat=b[9];v->level=b[10];v->count=b[11];v->random=b[12];v->trn=(int8_t)((int32_t)b[13]-36);
    memcpy(v->name,b+16,16);
    if(b[0]==2){v->perf_present=1;memcpy(v->perf,b+SQOB_MANIFEST,SQOB_PERF_BYTES);}
    return sqob_song_valid(v)?SQST_OK:SQST_INVALID;
}
static inline int sqob_song_load(const sqst_t *s,uint16_t id,sqob_song_t *v){
    if(!id||!v)return SQST_INVALID;
    uint8_t b[SQOB_MANIFEST_MAX];uint32_t n=0;
    int rc=sqst_get(s,sqob_key(SQOB_SONG,id),b,sizeof b,&n);
    return rc?rc:sqob_song_decode(v,b,n);
}
static inline int sqob_row_valid(const sqob_row_t *v){
    return v->pattern&&v->repeat>=1&&v->repeat<=127&&(!v->bpm||(v->bpm>=30&&v->bpm<=300));
}
static inline void sqob_row_encode(const sqob_row_t *v,uint8_t *b){
    sqst_w32(b,(uint32_t)v->pattern|((uint32_t)v->repeat<<16)|((uint32_t)v->bpm<<23));
}
static inline int sqob_row_decode(sqob_row_t *v,const uint8_t *b){
    uint32_t x=sqst_u32(b);v->pattern=(uint16_t)x;v->repeat=(uint8_t)((x>>16)&127u);v->bpm=(uint16_t)(x>>23);
    return sqob_row_valid(v)?SQST_OK:SQST_INVALID;
}
static inline int sqob_chunk_find(const sqst_t *s,uint16_t id,const sqob_song_t *v,uint32_t chunk,sqst_record_t *r){
    if(!id||chunk>=sqob_chunks(v->rows))return SQST_INVALID;
    uint32_t n=v->rows-chunk*SQOB_ROWS_PER_CHUNK;if(n>SQOB_ROWS_PER_CHUNK)n=SQOB_ROWS_PER_CHUNK;
    int rc=sqst_find(s,sqob_chunk_key(id,v->bank,chunk),r);
    return rc?rc:r->len==n*4u?SQST_OK:SQST_INVALID;
}
static inline int sqob_song_row(const sqst_t *s,uint16_t id,const sqob_song_t *v,uint32_t row,sqob_row_t *out){
    if(!out||row>=v->rows)return SQST_INVALID;
    sqst_record_t r;uint8_t b[4];
    int rc=sqob_chunk_find(s,id,v,row/SQOB_ROWS_PER_CHUNK,&r);
    if(rc)return rc;
    rc=sqst_read(s,r.off+SQST_HEADER+4u*(row%SQOB_ROWS_PER_CHUNK),b,4);
    return rc?rc:sqob_row_decode(out,b);
}
/* Source must remain stable throughout this foreground call and may be
 * called twice. The caller owns a 1024-byte scratch buffer. Old song is
 * still the published value until the final manifest commit.
 */
static inline int sqob_song_save(sqst_t *s,uint16_t id,const sqob_song_t *song,sqob_row_source source,
                                void *ctx,uint8_t *scratch,uint32_t cap){
    if(!id||!song||!sqob_song_valid(song)||(song->rows&&(!source||!scratch||cap<SQOB_ROWS_PER_CHUNK*4u)))return SQST_INVALID;
    sqob_song_t v=*song,old;int rc=sqob_song_load(s,id,&old);
    if(rc&&rc!=SQST_MISSING)return rc;
    v.bank=rc==SQST_MISSING?0:old.bank^1u;
    if(v.countpat){rc=sqob_pattern_exists(s,v.countpat);if(rc!=1)return rc<0?rc:SQST_INVALID;}
    for(uint32_t i=0;i<v.rows;i++){
        sqob_row_t row;
        if(source(ctx,i,&row)||!sqob_row_valid(&row))return SQST_INVALID;
        rc=sqob_pattern_exists(s,row.pattern);if(rc!=1)return rc<0?rc:SQST_INVALID;
    }
    for(uint32_t i=0;i<v.rows;){
        uint32_t chunk=i/SQOB_ROWS_PER_CHUNK,n=v.rows-i;if(n>SQOB_ROWS_PER_CHUNK)n=SQOB_ROWS_PER_CHUNK;
        for(uint32_t j=0;j<n;j++){
            sqob_row_t row;if(source(ctx,i+j,&row)||!sqob_row_valid(&row))return SQST_INVALID;
            sqob_row_encode(&row,scratch+j*4u);
        }
        rc=sqst_put(s,sqob_chunk_key(id,v.bank,chunk),scratch,n*4u);if(rc)return rc;
        i+=n;
    }
    uint8_t b[SQOB_MANIFEST_MAX];uint32_t bytes=sqob_song_encode(&v,b);
    return sqst_put(s,sqob_key(SQOB_SONG,id),b,bytes);
}
static inline int sqob_song_delete(sqst_t *s,uint16_t id){
    return id?sqst_delete(s,sqob_key(SQOB_SONG,id)):SQST_INVALID;
}
static inline int sqob_live_valid(const sqob_live_t *v){
    if(v->bpm<30||v->bpm>300||v->level>100||v->trn< -36||v->trn>36||v->filter< -64||v->filter>63)return 0;
    for(uint32_t k=0;k<16;k++){
        if(v->channel[k]<1||v->channel[k]>16||v->note[k]>127)return 0;
        for(uint32_t j=0;j<k;j++)if(v->channel[k]==v->channel[j]&&v->note[k]==v->note[j])return 0;
    }return 1;
}
static inline int sqob_live_save(sqst_t *s,uint16_t id,const sqob_live_t *v){
    if(!id||!v||!sqob_live_valid(v))return SQST_INVALID;
    uint8_t b[SQOB_LIVE_BYTES]={0};b[0]=1;sqst_w16(b+2,v->bpm);b[4]=v->level;
    b[5]=(uint8_t)(v->trn+36);b[6]=(uint8_t)(v->filter+64);
    for(uint32_t k=0;k<16;k++){
        if(v->pattern[k]){int rc=sqob_pattern_exists(s,v->pattern[k]);if(rc!=1)return rc<0?rc:SQST_INVALID;}
        sqst_w16(b+8+k*4u,v->pattern[k]);b[10+k*4u]=v->channel[k];b[11+k*4u]=v->note[k];
    }return sqst_put(s,sqob_key(SQOB_LIVE,id),b,sizeof b);
}
static inline int sqob_live_load(const sqst_t *s,uint16_t id,sqob_live_t *v){
    if(!id||!v)return SQST_INVALID;
    uint8_t b[SQOB_LIVE_BYTES];uint32_t n=0;
    int rc=sqst_get(s,sqob_key(SQOB_LIVE,id),b,sizeof b,&n);
    if(rc)return rc;
    if(n!=sizeof b||b[0]!=1||b[1]||b[5]>72||b[6]>127||b[7])return SQST_INVALID;
    memset(v,0,sizeof *v);v->bpm=sqst_u16(b+2);v->level=b[4];v->trn=(int8_t)((int32_t)b[5]-36);v->filter=(int8_t)((int32_t)b[6]-64);
    for(uint32_t k=0;k<16;k++){v->pattern[k]=sqst_u16(b+8+k*4u);v->channel[k]=b[10+k*4u];v->note[k]=b[11+k*4u];}
    return sqob_live_valid(v)?SQST_OK:SQST_INVALID;
}
static inline void sqob_live_defaults(sqob_live_t *v){
    memset(v,0,sizeof *v);v->bpm=120;v->level=100;
    for(uint32_t k=0;k<16;k++){v->channel[k]=16;v->note[k]=36u+k;}
}
static inline int sqob_live_bank_load(const sqst_t *s,uint32_t bank,sqob_live_t *v){
    if(bank>=SQOB_LIVE_BANKS)return SQST_INVALID;
    int rc=sqob_live_load(s,bank+1u,v);
    if(rc==SQST_MISSING){sqob_live_defaults(v);return SQST_OK;}return rc;
}
static inline int sqob_live_global_save(sqst_t *s,const sqob_live_t *v){
    sqob_live_t g;sqob_live_defaults(&g);
    g.bpm=v->bpm;g.level=v->level;g.trn=v->trn;g.filter=v->filter;
    return sqob_live_save(s,SQOB_LIVE_GLOBAL,&g);
}
static inline int sqob_live_global_load(const sqst_t *s,sqob_live_t *v){
    int rc=sqob_live_load(s,SQOB_LIVE_GLOBAL,v);
    if(rc==SQST_MISSING)return sqob_live_bank_load(s,0,v);
    return rc;
}
static inline int sqob_live_delete(sqst_t *s,uint16_t id){
    return id?sqst_delete(s,sqob_key(SQOB_LIVE,id)):SQST_INVALID;
}
/* Check every published song and LIVE map before deleting a pattern.
 * Never treat a read or validation failure as absence of references.
 */
enum {SQ_REF_LIVE=1,SQ_REF_SONG,SQ_REF_COUNT};
static inline int sqob_pattern_delete_reason(sqst_t *s,uint16_t id,uint8_t *reason){
    if(!id||!s->ready)return SQST_INVALID;
    for(uint32_t k=0;k<SQST_SECTORS;k++){
        uint32_t base=k*SQST_SECTOR;
        for(uint32_t p=0;p<s->sector[k].end;){
            sqst_record_t r;if(sqst_record(s,base+p,&r))return SQST_IO;
            p+=sqst_span(r.len);
            uint32_t kind=r.key&SQOB_KIND;
            if(!r.len||(kind!=SQOB_SONG&&kind!=SQOB_LIVE))continue;
            int latest=sqst_is_latest(s,&r);if(latest<0)return latest;if(!latest)continue;
            uint16_t obj=(uint16_t)r.key;
            if(kind==SQOB_LIVE){
                sqob_live_t v;int rc=sqob_live_load(s,obj,&v);if(rc)return rc;
                for(uint32_t j=0;j<16;j++)if(v.pattern[j]==id){if(reason)*reason=SQ_REF_LIVE;return SQOB_REFERENCED;}
            }else{
                sqob_song_t v;int rc=sqob_song_load(s,obj,&v);if(rc)return rc;
                if(v.countpat==id){if(reason)*reason=SQ_REF_COUNT;return SQOB_REFERENCED;}
                for(uint32_t ch=0;ch<sqob_chunks(v.rows);ch++){
                    sqst_record_t cr;rc=sqob_chunk_find(s,obj,&v,ch,&cr);if(rc)return rc;
                    for(uint32_t j=0;j<cr.len;j+=4u){
                        uint8_t b[4];sqob_row_t row;
                        if(sqst_read(s,cr.off+SQST_HEADER+j,b,4u))return SQST_IO;
                        if(sqob_row_decode(&row,b))return SQST_INVALID;
                        if(row.pattern==id){if(reason)*reason=SQ_REF_SONG;return SQOB_REFERENCED;}
                    }
                }
            }
        }
    }return sqst_delete(s,sqob_key(SQOB_PAT,id));
}
static inline int sqob_pattern_delete(sqst_t *s,uint16_t id){return sqob_pattern_delete_reason(s,id,0);}
/* Remove chunks not referenced by the currently published manifest.
 * Foreground maintenance only, never during song_save or playback.
 * Restart the scan after each mutation because GC can move records.
 * Failure leaves valid manifests intact; retry after remount.
 */
static inline int sqob_sweep(sqst_t *s){
    if(!s->ready)return SQST_INVALID;
    for(;;){
        uint32_t orphan=0;
        for(uint32_t k=0;k<SQST_SECTORS&&!orphan;k++){
            uint32_t base=k*SQST_SECTOR;
            for(uint32_t p=0;p<s->sector[k].end;){
                sqst_record_t r;if(sqst_record(s,base+p,&r))return SQST_IO;
                p+=sqst_span(r.len);
                if(!r.len||(r.key&SQOB_KIND)!=SQOB_CHUNK)continue;
                int latest=sqst_is_latest(s,&r);if(latest<0)return latest;if(!latest)continue;
                uint16_t id=(uint16_t)(r.key>>8);uint32_t bank=(r.key>>7)&1u,ch=r.key&127u;
                sqob_song_t v;int rc=sqob_song_load(s,id,&v);
                if(rc&&rc!=SQST_MISSING)return rc;
                if(rc==SQST_MISSING||bank!=v.bank||ch>=sqob_chunks(v.rows)){orphan=r.key;break;}
            }
        }
        if(!orphan)return SQST_OK;
        int rc=sqst_delete(s,orphan);if(rc)return rc;
    }
}
#endif
