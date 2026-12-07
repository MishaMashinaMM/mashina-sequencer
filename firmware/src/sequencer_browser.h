/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground, bounded alphabetical/ID catalog. Only one 16-entry window
 * is retained; the record index is the source of truth, not a slot limit.
 * Saved patterns only; a cached working copy overrides its saved metadata.
 */
#define SQB_PAGE 16u
#define SQB_FILTER_MAX 29u
typedef struct {uint16_t id;char name[17];} sqb_entry_t;
static sqb_entry_t sqb_list[SQB_PAGE];
static uint16_t sqb_total,sqb_first,sqb_pos;
static uint8_t sqb_count,sqb_filter,sqb_length,sqb_pads,sqb_confirm,sqb_refresh_pending,sq_edit_page;
static uint32_t sqb_groups;
static uint8_t sqb_fold(uint8_t c){return c>='a'&&c<='z'?c-32u:c;}
static uint32_t sqb_group(const char *name){
    uint8_t c=sqb_fold((uint8_t)name[0]);
    return c>='A'&&c<='Z'?2u+c-'A':c>='0'&&c<='9'?28u:29u;
}
static int sqb_cmp(const sqb_entry_t *a,const sqb_entry_t *b){
    if(sqb_filter)for(uint32_t k=0;k<17;k++){
        uint8_t x=sqb_fold((uint8_t)a->name[k]),y=sqb_fold((uint8_t)b->name[k]);
        if(x!=y)return x<y?-1:1;if(!x)break;
    }
    return a->id<b->id?-1:a->id>b->id?1:0;
}
static uint32_t sqb_pop(uint32_t bits){uint32_t n=0;while(bits){bits&=bits-1u;n++;}return n;}
/* Count pads directly in either adaptive encoding. Ignore hits outside
 * current length (retained by the codec when shortening a pattern). */
static int sqb_encoded_pads(const uint8_t *b,uint32_t bytes,uint32_t len){
    uint32_t name=b[4],mode=b[5],count=sqst_u16(b+6);
    uint32_t width=mode==SQ_CODE_MAP16?2u:mode==SQ_CODE_MAP32?4u:0u;
    if(mode>SQ_CODE_MAP32||count>512u||bytes!=SQ_CODE_HEADER+name+16u*width+4u*count)return -1;
    const uint8_t *data=b+SQ_CODE_HEADER+name;uint32_t bits=0;
    if(width){
        uint32_t mask=len==32?~0u:(1u<<len)-1u;
        for(uint32_t pad=0;pad<16;pad++){
            uint32_t v=0;for(uint32_t j=0;j<width;j++)v|=(uint32_t)data[pad*width+j]<<(8u*j);
            if(v&mask)bits|=1u<<pad;
        }
    }else for(uint32_t j=0;j<count;j++){
        uint32_t pos=sqst_u16(data+4u*j)&511u;
        if(pos%32u<len)bits|=1u<<(pos/32u);
    }
    return sqb_pop(bits);
}
static int sqb_read(const sqst_record_t *r,sqb_entry_t *e){
    uint32_t id=(uint16_t)r->key;if(!id||!r->len)return 0;
    e->id=id-1u;sq_pat_t *p=sq_pat_cached(e->id);
    uint32_t len;int pads=-1;
    if(p){
        len=p->len;str_cpy(e->name,p->name,17);
        if(sqb_length&&len!=sqb_length)return 0;
        if(sqb_pads){pads=0;for(uint32_t i=0;i<16;i++)for(uint32_t j=0;j<len;j++)if(p->hit[i][j].vel){pads++;break;}}
    }else{
        uint8_t h[SQ_CODE_HEADER];
        if(r->len<SQ_CODE_HEADER+1u||r->len>SQ_CODE_MAX||
           sqst_read(&sq_store,r->off+SQST_HEADER,h,sizeof h)||h[0]!='S'||h[1]!='Q'||h[2]!=1||
           !h[3]||h[3]>32u||!h[4]||h[4]>16u||r->len<SQ_CODE_HEADER+h[4])return 0;
        len=h[3];if(sqb_length&&len!=sqb_length)return 0;
        if(sqst_read(&sq_store,r->off+SQST_HEADER+SQ_CODE_HEADER,(uint8_t*)e->name,h[4]))return 0;
        e->name[h[4]]=0;
        if(sqb_pads){if(sqst_read(&sq_store,r->off+SQST_HEADER,sq_code_buf,r->len))return 0;
            pads=sqb_encoded_pads(sq_code_buf,r->len,len);}
    }
    return !sqb_pads||pads==(int)sqb_pads-1;
}
static void sqb_insert(const sqb_entry_t *e,int reverse){
    uint32_t i=0;while(i<sqb_count&&(reverse?sqb_cmp(&sqb_list[i],e)>0:sqb_cmp(&sqb_list[i],e)<0))i++;
    if(i>=SQB_PAGE)return;
    if(sqb_count<SQB_PAGE)sqb_count++;
    for(uint32_t j=sqb_count-1u;j>i;j--)sqb_list[j]=sqb_list[j-1u];
    sqb_list[i]=*e;
}
/* direction: +1 first/next, -1 previous/last. The bound is copied before
 * writing the window. Rank is counted in the same scan, not by rescanning
 * for every individual row. A last-page jump is a single catalog scan. */
static void sqb_scan(int reverse,const sqb_entry_t *boundary,int inclusive){
    sqb_entry_t bound;if(boundary)bound=*boundary;
    sqb_total=sqb_count=0;sqb_groups=3u;sqb_first=0;uint32_t before=0;
    if(sq_store.ready){
        for(uint32_t i=0;i<sq_store.index_count;i++){
            sqst_record_t r;sqb_entry_t e;
            if(sqst_record(&sq_store,(uint32_t)sq_store.index[i]*4u,&r))break;
            if((r.key&SQOB_KIND)!=SQOB_PAT)break;
            if(!sqb_read(&r,&e))continue;
            uint32_t group=sqb_group(e.name);sqb_groups|=1u<<group;
            if(sqb_filter>=2u&&sqb_filter!=group)continue;
            sqb_total++;
            int cmp=boundary?sqb_cmp(&e,&bound):0;
            if(boundary&&(cmp<0||(!reverse&&!inclusive&&cmp==0)))before++;
            if(boundary&&(reverse?cmp>=0:cmp<0||(!inclusive&&!cmp)))continue;
            sqb_insert(&e,reverse);
        }
    }
    if(reverse){
        for(uint32_t j=0;j<sqb_count/2u;j++){sqb_entry_t e=sqb_list[j];sqb_list[j]=sqb_list[sqb_count-1u-j];sqb_list[sqb_count-1u-j]=e;}
        sqb_first=(boundary?before:sqb_total)-sqb_count;
        if(!boundary&&sqb_count){uint32_t rem=sqb_total%SQB_PAGE;if(rem){
            uint32_t skip=sqb_count-rem;for(uint32_t j=0;j<rem;j++)sqb_list[j]=sqb_list[j+skip];sqb_count=rem;sqb_first+=skip;}}
    }else sqb_first=before;
    ud_ui_dirty=1;
}
static void sqb_reset(void){sqb_pos=0;sqb_scan(0,0,0);}
static void sqb_last(void){sqb_scan(1,0,0);sqb_pos=sqb_total?sqb_total-1u:0;}
static void sqb_move(int32_t delta){
    if(!sqb_total||!delta)return;
    uint32_t target=clamp((int32_t)sqb_pos+delta,0,sqb_total-1u);
    if(!target){sqb_reset();return;}
    if(target==sqb_total-1u){sqb_last();return;}
    while(target>=sqb_first+sqb_count&&sqb_count)sqb_scan(0,&sqb_list[sqb_count-1u],0);
    while(target<sqb_first&&sqb_count)sqb_scan(1,&sqb_list[0],0);
    sqb_pos=target;ud_ui_dirty=1;
}
static uint32_t sqb_selected(void){return sqb_count&&sqb_pos>=sqb_first&&sqb_pos<sqb_first+sqb_count?sqb_list[sqb_pos-sqb_first].id:SQ_NO_PAT;}
static void sqb_refresh(void){
    if(!sqb_refresh_pending)return;sqb_refresh_pending=0;
    uint32_t pos=sqb_pos;
    if(sqb_count)sqb_scan(0,&sqb_list[0],1);else sqb_reset();
    if(!sqb_count&&sqb_total)sqb_last();
    if(sqb_total)sqb_pos=clamp((int32_t)pos,sqb_first,sqb_first+sqb_count-1u);else sqb_pos=0;
}
static void sqb_change_filter(int32_t d){
    if(!d)return;int32_t v=sqb_filter;
    while(d){int32_t step=d>0?1:-1,n=v+step;
        while(n>=0&&n<=(int32_t)SQB_FILTER_MAX&&!(sqb_groups&(1u<<n)))n+=step;
        if(n<0||n>(int32_t)SQB_FILTER_MAX)break;v=n;d-=step;}
    if(v!=sqb_filter){sqb_filter=v;sqb_reset();}
}
static int sqb_input(uint32_t pressed){
#define SBB(b) (pressed&(1u<<panel.btn[b]))
    if(ud_smp_flash_busy){sq_msg("STORAGE BUSY");return 1;}
    sqb_refresh();
    if(sqb_confirm){
        if(SBB(B_OCTDN)){sqb_confirm=0;ud_ui_dirty=1;}
        else if(SBB(B_OCTUP)){
            uint32_t id=sqb_selected();sqb_confirm=0;
            if(sq_running)sq_msg("STOP TO DELETE");
            else if(id!=SQ_NO_PAT){if(sq_refs(id))sq_msg("PATTERN REFERENCED");else sq_store_request(4,id);}
            ud_ui_dirty=1;
        }return 1;
    }
    int32_t d=panel_enc(EN_SELECT);
    if(d<0){sq_edit_page=0;sq_notice[0]=0;ud_ui_dirty=ui.force=1;return 1;}
    d=panel_enc(EN_ALGO);if(d){sq_notice[0]=0;sqb_change_filter(d);}
    d=panel_enc(EN_PRESET);if(d){sq_notice[0]=0;sqb_move(d);}
    d=panel_enc(EN_K1);if(d){sq_notice[0]=0;sqb_move(d*16);}
    d=panel_enc(EN_K2);if(d){sq_notice[0]=0;if(d<0)sqb_reset();else sqb_last();}
    d=panel_enc(EN_K3);if(d){sq_notice[0]=0;sqb_length=clamp((int32_t)sqb_length+d,0,32);sqb_reset();}
    d=panel_enc(EN_K4);if(d){sq_notice[0]=0;sqb_pads=clamp((int32_t)sqb_pads+d,0,17);sqb_reset();}
    uint32_t id=sqb_selected();
    if(SBB(B_OCTDN)){
        if(sq_running)sq_msg("STOP TO DELETE");
        else if(id!=SQ_NO_PAT){sqb_confirm=1;ud_ui_dirty=1;}
    }else if(SBB(B_OCTUP)&&id!=SQ_NO_PAT){
        if(!sq_cache_get(id,0))sq_msg("SAVE PATTERNS FIRST");
        else{uint32_t f=irq_save();sq_p=id;sq_step=0;if(!sq_running)sq_mode=0;else if(!sq_run_mode)sq_pending_pattern=id;irq_restore(f);
            ud_ui_page=UDUI_SEQ;sq_edit_page=0;sq_notice[0]=0;ud_ui_dirty=ui.force=1;}
    }else if(SBB(B_PLAY)){
        if(sq_running){uint32_t f=irq_save();sq_stop();irq_restore(f);sq_msg("STOPPED");}
        else if(id!=SQ_NO_PAT){
            if(!sq_cache_prepare_start(0,id,sq_s))sq_msg("SAVE PATTERNS FIRST");
            else{uint32_t f=irq_save();sq_rec_armed=0;sq_start(0,id,sq_s);irq_restore(f);sq_prefetch_poll();sq_msg("AUDITION");}
        }
    }else if(SBB(B_SAVE)||SBB(B_REC))sq_msg("OCT+ TO EDIT PATTERN");
    return 1;
#undef SBB
}
