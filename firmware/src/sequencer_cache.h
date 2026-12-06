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
static void sq_cache_mark(uint32_t id){uint32_t k=sq_cache_find(id);if(k<SQ_CACHE_N)sq_cache_flags[k]|=SQ_CACHE_DIRTY;}
static int sq_cache_pinned(uint32_t k){
    uint32_t id=sq_cache_id[k];
    if(sq_cache_flags[k]&SQ_CACHE_DIRTY)return 1;
    if(id==sq_p&&!sq_cache_live_pin&&!sq_live_on)return 1;
    if(sq_running&&(id==sq_play_pattern||id==sq_pending_pattern||id==sq_initial_pat||(sq_next_valid&&id==sq_next_pat)))return 1;
    if(sq_live_on||sq_cache_live_pin)for(uint32_t j=0;j<16;j++)if(sq_live_pat[j]==id+1u)return 1;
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
    for(uint32_t k=0;k<SQ_CACHE_N;k++)if(sq_cache_flags[k]&SQ_CACHE_VALID){
        uint32_t v=sq_cache_id[k];
        if(direction>0&&(id==SQ_NO_PAT||v>id)&&(best==SQ_NO_PAT||v<best))best=v;
        if(direction<0&&(id==SQ_NO_PAT||v<id)&&(best==SQ_NO_PAT||v>best))best=v;
    }
    return best;
}
static uint32_t sq_pattern_turn(uint32_t id,int32_t delta,int create){
    while(delta){
        int dir=delta>0?1:-1;uint32_t next=sq_pattern_neighbor(id,dir);
        if(next==SQ_NO_PAT){if(create&&dir>0&&id+1u<SQ_ID_LIMIT)return id+1u;break;}
        id=next;delta-=dir;
    }return id;
}
static uint32_t sq_pattern_new_id(void){
    uint32_t last=sq_pattern_neighbor(SQ_NO_PAT,-1);
    if(last==SQ_NO_PAT)return 0;
    if(last+1u<SQ_ID_LIMIT)return last+1u;
    for(uint32_t k=0;k<SQ_ID_LIMIT;k++)if(!sq_pattern_exists(k))return k;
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
static int sq_cache_prepare_live(void){
    sq_cache_live_pin=1;
    for(uint32_t k=0;k<16;k++)if(sq_live_pat[k]&&!sq_cache_get(sq_live_pat[k]-1u,0)){sq_cache_live_pin=0;return 0;}
    return 1;
}
static int sq_cache_prepare_start(uint32_t mode,uint32_t pat,uint32_t songid){
    uint32_t first=pat;
    if(mode){const sq_song_t *s=&sq_song[songid];if(!s->n)return 0;first=s->countpat?s->countpat-1u:s->row[0].pat;}
    return sq_cache_get(first,0)!=0;
}
static void sq_prefetch_poll(void){
    uint32_t irq=irq_save(),need=sq_running&&sq_next_valid,id=sq_next_pat;irq_restore(irq);
    if(need&&!sq_pat_cached(id))(void)sq_cache_get(id,0);
}
