/* SPDX-License-Identifier: GPL-3.0-only
 * Indexed stable pattern IDs; a bounded decoded working set, not a storage
 * slot limit. This header is included after transport state declarations.
 * Only lookup/mark functions are used by audio. Decode/I/O is foreground.
 */
static uint32_t irq_save(void);
static void irq_restore(uint32_t);
static sq_pat_t *sq_cache_ptr(uint32_t k){return k<SQ_CACHE_MAIN?&sq_cache_main[k]:&sq_cache_pool[k-SQ_CACHE_MAIN];}
static uint32_t sq_cache_find(uint32_t id){
    for(uint32_t k=0;k<SQ_CACHE_N;k++)if((sq_cache_flags[k]&SQ_CACHE_VALID)&&sq_cache_id[k]==id)return k;
    return SQ_CACHE_N;
}
static sq_pat_t *sq_pat_cached(uint32_t id){uint32_t k=sq_cache_find(id);return k<SQ_CACHE_N?sq_cache_ptr(k):0;}
static void sq_cache_mark(uint32_t id){uint32_t k=sq_cache_find(id);if(k<SQ_CACHE_N)sq_cache_flags[k]=(sq_cache_flags[k]|SQ_CACHE_DIRTY)&(uint8_t)~SQ_CACHE_PLACEHOLDER;}
static int sq_cache_pinned(uint32_t k){
    uint32_t id=sq_cache_id[k];
    if(sq_cache_flags[k]&SQ_CACHE_DIRTY)return 1;
    if(id==sq_p&&!sq_cache_live_pin&&!sq_live_on)return 1;
    if(sq_running&&(id==sq_play_pattern||(sq_next_valid&&id==sq_next_pat)))return 1;
    if(sq_running&&sq_run_mode!=2&&(id==sq_pending_pattern||id==sq_initial_pat))return 1;
    if(sq_live_on||sq_cache_live_pin){
        const uint16_t *map=sq_live_preload?sq_live_preload:sq_live_pat;
        for(uint32_t j=0;j<16;j++)if(map[j]==id+1u)return 1;
    }
    return 0;
}
static sq_pat_t *sq_cache_get(uint32_t id,int create){
    if(id>=SQ_ID_LIMIT)return 0;
    uint32_t k=sq_cache_find(id);
    if(k<SQ_CACHE_N){sq_cache_age[k]=++sq_cache_clock;return sq_cache_ptr(k);}
    uint32_t irq=irq_save(),victim=SQ_CACHE_N,age=~0u;
    for(k=0;k<SQ_CACHE_N;k++){
        if(!sq_cache_flags[k]){victim=k;break;}
        if(!sq_cache_pinned(k)&&sq_cache_age[k]<=age){age=sq_cache_age[k];victim=k;}
    }
    if(victim<SQ_CACHE_N)sq_cache_flags[victim]=0;
    irq_restore(irq);
    if(victim==SQ_CACHE_N)return 0;
    sq_pat_t *p=sq_cache_ptr(victim);
    int rc=sq_store.ready?sqob_pattern_load(&sq_store,id+1u,p,sq_code_buf,sizeof sq_code_buf):SQST_MISSING;
    uint8_t flags=SQ_CACHE_VALID;
    if(rc==SQST_MISSING&&create){memset(p,0,sizeof *p);p->used=1;p->len=16;str_cpy(p->name,"PATTERN",17);flags|=SQ_CACHE_DIRTY;}
    else if(rc)return 0;
    irq=irq_save();sq_cache_id[victim]=id;sq_cache_age[victim]=++sq_cache_clock;sq_cache_flags[victim]=flags;irq_restore(irq);
    return p;
}
static int sq_pattern_exists(uint32_t id){
    if(id>=SQ_ID_LIMIT)return 0;
    if(sq_cache_find(id)<SQ_CACHE_N)return 1;
    return sq_store.ready&&sqob_pattern_exists(&sq_store,id+1u)==1;
}
static uint32_t sq_pattern_neighbor(uint32_t id,int direction){
    uint32_t best=SQ_NO_PAT;
    if(sq_store.ready){
        uint32_t pos=0,key=SQOB_PAT|(id==SQ_NO_PAT?0u:id+1u);sqst_record_t r;
        int rc=sqst_index_pos(&sq_store,key,&pos,&r);
        if(rc==SQST_OK&&direction>0)pos++;
        if(direction>0){
            for(;pos<sq_store.index_count;pos++){
                if(sqst_record(&sq_store,(uint32_t)sq_store.index[pos]*4u,&r))break;
                if((r.key&SQOB_KIND)!=SQOB_PAT)break;
                if(r.len){best=(uint16_t)r.key-1u;break;}
            }
        }else{
            if(id==SQ_NO_PAT)(void)sqst_index_pos(&sq_store,SQOB_SONG,&pos,&r);
            while(pos){pos--;if(sqst_record(&sq_store,(uint32_t)sq_store.index[pos]*4u,&r))break;
                if((r.key&SQOB_KIND)!=SQOB_PAT)break;
                if(r.len){best=(uint16_t)r.key-1u;break;}
            }
        }
    }
    for(uint32_t k=0;k<SQ_CACHE_N;k++)if((sq_cache_flags[k]&SQ_CACHE_VALID)&&!(sq_cache_flags[k]&SQ_CACHE_PLACEHOLDER)){
        uint32_t v=sq_cache_id[k];
        if(direction>0&&(id==SQ_NO_PAT||v>id)&&(best==SQ_NO_PAT||v<best))best=v;
        if(direction<0&&(id==SQ_NO_PAT||v<id)&&(best==SQ_NO_PAT||v>best))best=v;
    }
    return best;
}
static uint32_t sq_pattern_turn(uint32_t id,int32_t delta,int create){
    (void)create;
    while(delta){
        int dir=delta>0?1:-1;uint32_t next=sq_pattern_neighbor(id,dir);
        if(next==SQ_NO_PAT)break;
        id=next;delta-=dir;
    }return id;
}
static uint32_t sq_pattern_new_id(void){
    if(!sq_store.ready)return SQ_NO_PAT;
    for(uint32_t k=0;k<SQ_ID_LIMIT;k++){
        int exists=sqob_pattern_exists(&sq_store,k+1u);if(exists<0)return SQ_NO_PAT;
        uint32_t c=sq_cache_find(k);
        if(!exists&&(c==SQ_CACHE_N||!(sq_cache_flags[c]&SQ_CACHE_DIRTY)))return k;
    }
    return SQ_NO_PAT;
}
static int sq_pattern_name(uint32_t id,char *name){
    sq_pat_t *p=sq_pat_cached(id);if(p){str_cpy(name,p->name,17);return 1;}
    if(!sq_store.ready||id>=SQ_ID_LIMIT)return 0;
    sqst_record_t r;uint8_t h[SQ_CODE_HEADER];
    if(sqst_find(&sq_store,SQOB_PAT|(id+1u),&r)||r.len<SQ_CODE_HEADER+1u||
       sqst_read(&sq_store,r.off+SQST_HEADER,h,sizeof h)||h[0]!='S'||h[1]!='Q'||h[2]!=1||
       !h[4]||h[4]>16u||r.len<SQ_CODE_HEADER+h[4])return 0;
    if(sqst_read(&sq_store,r.off+SQST_HEADER+SQ_CODE_HEADER,(uint8_t *)name,h[4]))return 0;
    name[h[4]]=0;return 1;
}
static int sq_cache_load_live_map(const uint16_t *map){
    /* Foreground only. Pin the incoming set instead of the old bank.
     * Playback/queued IDs remain independently pinned across the change. */
    sq_live_preload=map;sq_cache_live_pin=1;
    int ok=1;
    for(uint32_t k=0;k<16;k++)if(map[k]&&!sq_cache_get(map[k]-1u,0)){ok=0;break;}
    sq_live_preload=0;sq_cache_live_pin=0;return ok;
}
static int sq_cache_prepare_live(void){return sq_cache_load_live_map(sq_live_pat);}
/* Catalog and working-copy access are foreground only. */
static uint32_t sq_song_neighbor(uint32_t id,int direction){
    if(!sq_store.ready)return SQ_NO_PAT;
    uint32_t pos=0; sqst_record_t r;
    uint32_t key=SQOB_SONG|(id==SQ_NO_PAT?0u:id+1u);
    int rc=sqst_index_pos(&sq_store,key,&pos,&r);
    if(direction>0){
        if(!rc)pos++;
        for(;pos<sq_store.index_count;pos++){
            if(sqst_record(&sq_store,(uint32_t)sq_store.index[pos]*4u,&r)||(r.key&SQOB_KIND)!=SQOB_SONG)break;
            if(r.len)return (uint16_t)r.key-1u;
        }
    }else{
        if(id==SQ_NO_PAT)(void)sqst_index_pos(&sq_store,SQOB_CHUNK,&pos,&r);
        while(pos){pos--;if(sqst_record(&sq_store,(uint32_t)sq_store.index[pos]*4u,&r)||(r.key&SQOB_KIND)!=SQOB_SONG)break;
            if(r.len)return (uint16_t)r.key-1u;}
    }
    return SQ_NO_PAT;
}
static uint32_t sq_song_new_id(void){
    if(!sq_store.ready)return SQ_NO_PAT;
    for(uint32_t k=0;k<SQ_ID_LIMIT;k++){
        int exists=sqob_exists(&sq_store,SQOB_SONG|(k+1u));if(exists<0)return SQ_NO_PAT;
        if(!exists&&(k!=sq_s||!sq_editor.dirty))return k;
    }
    return SQ_NO_PAT;
}
static uint32_t sq_song_turn(uint32_t id,int32_t delta){
    while(delta){
        int dir=delta>0?1:-1;uint32_t next=sq_song_neighbor(id,dir);
        if(next==SQ_NO_PAT)break;
        id=next;delta-=dir;
    }return id;
}
static int sq_editor_row(uint32_t row,sqob_row_t *v){return sqse_row(&sq_editor,&sq_store,row,v);}
static int sq_cache_prepare_start(uint32_t mode,uint32_t pat,uint32_t songid){
    uint32_t first=pat;
    if(mode){
        if(songid!=sq_s||!sq_editor.meta.rows||sq_editor_row(0,&sq_start_first))return 0;
        first=sq_editor.meta.countpat?sq_editor.meta.countpat-1u:sq_start_first.pattern-1u;
        /* A bounded random rejection search uses this deterministic fallback
         * when the arrangement is dominated by just one pattern. */
        sq_alt_row=SQ_ROW_NONE;sq_alt_pattern=0;
        if(sq_editor.meta.random)for(uint32_t j=1;j<sq_editor.meta.rows;j++){
            sqob_row_t r;if(sq_editor_row(j,&r))return 0;
            if(r.pattern!=sq_start_first.pattern){sq_alt_row=j;sq_alt_pattern=r.pattern;break;}
        }
    }
    return sq_cache_get(first,0)!=0;
}
static void sq_prefetch_poll(void){
    uint32_t irq=irq_save();
    uint32_t need=sq_running&&sq_next_valid,id=sq_next_pat,epoch=sq_next_epoch;
    uint32_t row=sq_next_row,readrow=sq_next_need_row,random=sq_next_random,seed=sq_next_seed,current=sq_play_pattern;
    irq_restore(irq);
    if(!need)return;
    if(!readrow){if(!sq_pat_cached(id))(void)sq_cache_get(id,0);return;}
    sqob_row_t r;
    if(sq_editor_row(row,&r))return;
    if(random){
        uint32_t found=0;
        for(uint32_t j=0;j<16u;j++){
            seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
            uint32_t pick=seed%sq_active_song.rows;sqob_row_t alt;
            if(!sq_editor_row(pick,&alt)&&alt.pattern!=current+1u){row=pick;r=alt;found=1;break;}
        }
        if(!found&&r.pattern==current+1u){
            uint32_t pick=sq_start_first.pattern!=current+1u?0u:sq_alt_row;
            if(pick!=SQ_ROW_NONE&&!sq_editor_row(pick,&r))row=pick;
        }
    }
    id=r.pattern-1u;
    if(!sq_cache_get(id,0))return;
    irq=irq_save();
    if(sq_running&&sq_next_valid&&sq_next_epoch==epoch&&sq_next_need_row){
        sq_next_pat=id;sq_next_play_row=row;sq_next_bpm=r.bpm?r.bpm:sq_active_song.bpm;
        sq_next_repeat=r.repeat;sq_next_need_row=0;sq_next_ready=1;
    }
    irq_restore(irq);
}
