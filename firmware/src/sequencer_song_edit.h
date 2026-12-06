/* SPDX-License-Identifier: GPL-3.0-only
 * A variable-length song working copy backed by an immutable flash manifest.
 * The RAM edit journal bounds UNSAVED operations, not song length. SAVE
 * streams the edited arrangement into the inactive chunk bank, then publishes
 * its manifest. A full journal requests SAVE instead of dropping changes.
 * Foreground only; no reads or serialization from the audio callback.
 */
#ifndef SEQUENCER_SONG_EDIT_H
#define SEQUENCER_SONG_EDIT_H
#include "sequencer_objects.h"
#ifndef SQSE_EDITS
#define SQSE_EDITS 128u
#endif
enum {SQSE_INSERT=1,SQSE_DELETE,SQSE_REPLACE};
typedef struct {uint16_t row;uint8_t op;sqob_row_t value;} sqse_edit_t;
typedef struct {
    sqob_song_t meta,base;
    uint16_t id,base_id,count;
    uint8_t dirty;
    sqse_edit_t edits[SQSE_EDITS];
} sqse_t;
static inline void sqse_new(sqse_t *e,uint16_t id){
    memset(e,0,sizeof *e);e->id=id;
    memcpy(e->meta.name,"SONG",5);e->meta.bpm=120;e->meta.kit=1;
    e->meta.repeat=1;e->meta.level=100;e->meta.count=1;
}
static inline int sqse_open(sqse_t *e,const sqst_t *s,uint16_t id){
    if(!id)return SQST_INVALID;
    sqob_song_t v;int rc=sqob_song_load(s,id,&v);
    if(rc&&rc!=SQST_MISSING)return rc;
    sqse_new(e,id);
    if(!rc){e->meta=e->base=v;e->base_id=id;}
    return SQST_OK;
}
static inline int sqse_row(const sqse_t *e,const sqst_t *s,uint32_t i,sqob_row_t *out){
    if(!out||i>=e->meta.rows)return SQST_INVALID;
    for(uint32_t k=e->count;k;k--){
        const sqse_edit_t *a=&e->edits[k-1u];
        if(a->op==SQSE_INSERT){if(i==a->row){*out=a->value;return SQST_OK;}if(i>a->row)i--;}
        else if(a->op==SQSE_DELETE){if(i>=a->row)i++;}
        else if(a->op==SQSE_REPLACE&&i==a->row){*out=a->value;return SQST_OK;}
    }
    if(!e->base_id||i>=e->base.rows)return SQST_INVALID;
    return sqob_song_row(s,e->base_id,&e->base,i,out);
}
static inline int sqse_push(sqse_t *e,uint32_t i,uint32_t op,const sqob_row_t *v){
    if(e->count>=SQSE_EDITS)return SQST_FULL;
    sqse_edit_t *a=&e->edits[e->count++];a->row=(uint16_t)i;a->op=(uint8_t)op;
    if(v)a->value=*v;else memset(&a->value,0,sizeof a->value);
    e->dirty=1;return SQST_OK;
}
static inline int sqse_insert(sqse_t *e,uint32_t i,const sqob_row_t *v){
    if(i>e->meta.rows||e->meta.rows>=SQOB_MAX_ROWS||!v||!sqob_row_valid(v))return SQST_INVALID;
    int rc=sqse_push(e,i,SQSE_INSERT,v);if(!rc)e->meta.rows++;return rc;
}
static inline int sqse_delete(sqse_t *e,uint32_t i){
    if(i>=e->meta.rows)return SQST_INVALID;
    int rc=sqse_push(e,i,SQSE_DELETE,0);if(!rc)e->meta.rows--;return rc;
}
static inline int sqse_replace(sqse_t *e,uint32_t i,const sqob_row_t *v){
    if(i>=e->meta.rows||!v||!sqob_row_valid(v))return SQST_INVALID;
    /* A knob may update one row many times: coalesce adjacent edits. */
    if(e->count){
        sqse_edit_t *a=&e->edits[e->count-1u];
        if(a->row==i&&(a->op==SQSE_REPLACE||a->op==SQSE_INSERT)){a->value=*v;e->dirty=1;return SQST_OK;}
    }
    return sqse_push(e,i,SQSE_REPLACE,v);
}
static inline int sqse_move(sqse_t *e,const sqst_t *s,uint32_t from,uint32_t to){
    if(from>=e->meta.rows||to>=e->meta.rows)return SQST_INVALID;
    if(from==to)return SQST_OK;
    if(e->count+2u>SQSE_EDITS)return SQST_FULL;
    sqob_row_t v;int rc=sqse_row(e,s,from,&v);if(rc)return rc;
    rc=sqse_delete(e,from);return rc?rc:sqse_insert(e,to,&v);
}
static inline void sqse_clear(sqse_t *e){
    e->base_id=0;e->base.rows=0;e->meta.rows=0;e->count=0;e->dirty=1;
}
static inline int sqse_duplicate(sqse_t *e,uint16_t id){
    if(!id||id==e->id)return SQST_INVALID;
    e->id=id;e->dirty=1;return SQST_OK;
}
typedef struct {const sqse_t *e;const sqst_t *s;} sqse_source_t;
static inline int sqse_source(void *ctx,uint32_t i,sqob_row_t *out){
    sqse_source_t *x=ctx;return sqse_row(x->e,x->s,i,out);
}
static inline int sqse_save(sqse_t *e,sqst_t *s,uint8_t *scratch,uint32_t cap){
    sqse_source_t src={e,s};int rc=sqob_song_save(s,e->id,&e->meta,sqse_source,&src,scratch,cap);
    if(rc)return rc;
    /* Reload committed manifest; the old chunks may now be swept. */
    sqob_song_t v;rc=sqob_song_load(s,e->id,&v);
    if(rc)return rc;
    e->meta=e->base=v;e->base_id=e->id;e->count=0;e->dirty=0;
    return SQST_OK;
}
#endif
