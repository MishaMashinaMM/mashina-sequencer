/* SPDX-License-Identifier: GPL-3.0-only
 * Foreground persistent panel operations. The emulator and explicitly
 * gated device-test build use the same serialization and NOR API.
 */
#define SQ_FLASH_BASE 0x59000u
#define SQ_FLASH_END  0x71000u
_Static_assert(SQ_FLASH_END-SQ_FLASH_BASE==SQST_SECTOR*SQST_SECTORS,"sequencer partition");
static uint8_t sq_store_req;
static uint16_t sq_store_slot;
static int sq_store_result;
static int sq_store_read(void *ctx,uint32_t off,uint8_t *dst,uint32_t n){
    (void)ctx;
    if(off>SQ_FLASH_END-SQ_FLASH_BASE||n>SQ_FLASH_END-SQ_FLASH_BASE-off)return -1;
#if defined(__EMSCRIPTEN__)
    return st_read(SQ_FLASH_BASE+off,dst,n);
#else
    /* Plain XIP window is already initialized by persist_boot. Do not
     * park the audio core or switch SPI ownership for directory reads. */
    memcpy(dst,fm1_xip_ptr(SQ_FLASH_BASE+off),n);
    fm1_wdt_feed();return 0;
#endif
}
static int sq_store_write(void *ctx,uint32_t off,const uint8_t *src,uint32_t n){
    (void)ctx;
    if(!n||off>=SQ_FLASH_END-SQ_FLASH_BASE||n>SQ_FLASH_END-SQ_FLASH_BASE-off)return -1;
    if(udl_io!=5||sq_running||sq_live_on||ud_smp_flash_busy)return -1;
    int rc=st_prog(SQ_FLASH_BASE+off,src,n);fm1_wdt_feed();return rc;
}
static int sq_store_erase(void *ctx,uint32_t off){
    (void)ctx;
    if(off>=SQ_FLASH_END-SQ_FLASH_BASE||off%SQST_SECTOR||udl_io!=5||sq_running||sq_live_on||ud_smp_flash_busy)return -1;
    int rc=st_erase(SQ_FLASH_BASE+off);fm1_wdt_feed();return rc;
}
static int sq_store_mount(void){
    if(!flash_ok||!ud_layout_ready)return SQST_IO;
    sqst_io_t io={0,sq_store_read,sq_store_write,sq_store_erase};
    return sqst_mount_index(&sq_store,io,sq_store_index,SQST_INDEX_CAP);
}
static void sq_store_live_from_ram(sqob_live_t *v){
    memset(v,0,sizeof *v);
    v->bpm=sq_live_bpm;v->level=sq_live_level;v->trn=sq_live_trn;v->filter=song.g[G_DJF];
    for(uint32_t j=0;j<16;j++){v->pattern[j]=sq_live_pat[j];v->channel[j]=sq_live_ch[j];v->note[j]=sq_live_note[j];}
}
static void sq_store_live_settings(const sqob_live_t *v){
    sq_live_bpm=v->bpm;sq_live_level=v->level;sq_live_trn=v->trn;song.g[G_DJF]=v->filter;
}
static void sq_store_live_map(const sqob_live_t *v){
    for(uint32_t j=0;j<16;j++){sq_live_pat[j]=v->pattern[j];sq_live_ch[j]=v->channel[j];sq_live_note[j]=v->note[j];}
}
static int sq_store_live_switch(uint32_t bank){
    if(bank>=SQOB_LIVE_BANKS)return SQST_INVALID;
    if(bank==sq_live_bank)return SQST_OK;
    if(sq_live_dirty)return SQST_FULL;
    if(!sq_store.ready||ud_smp_flash_busy)return SQST_IO;
    sqob_live_t v;int rc=sqob_live_bank_load(&sq_store,bank,&v);if(rc)return rc;
    uint32_t f=irq_save();sq_live_loading=1;irq_restore(f);
    if(sq_live_on&&!sq_cache_load_live_map(v.pattern)){
        /* Incoming set did not fit (e.g. unrelated dirty patterns). Restore
         * the old launch set; never stop or change the running/queued IDs. */
        (void)sq_cache_load_live_map(sq_live_pat);
        f=irq_save();sq_live_loading=0;irq_restore(f);return SQST_SMALL;
    }
    f=irq_save();sq_store_live_map(&v);sq_live_bank=bank;sq_live_loading=0;irq_restore(f);
    return SQST_OK;
}
static int sq_store_restore(void){
    int rc=sq_store_mount();if(rc)return rc;
    uint32_t first=sq_pattern_neighbor(SQ_NO_PAT,1);
    if(first!=SQ_NO_PAT){sq_p=first;if(!sq_cache_get(first,0))return SQST_IO;}
    uint32_t id=sq_song_neighbor(SQ_NO_PAT,1);sq_s=id==SQ_NO_PAT?0:id;
    rc=sqse_open(&sq_editor,&sq_store,sq_s+1u);if(rc)return rc;
    sqob_live_t v;rc=sqob_live_bank_load(&sq_store,0,&v);
    if(rc)return rc;sq_store_live_map(&v);
    rc=sqob_live_global_load(&sq_store,&v);
    if(!rc)sq_store_live_settings(&v);
    uint8_t raw[9];uint32_t size=0;int sr=sqst_get(&sq_store,SQ_SYNC_KEY,raw,sizeof raw,&size);
    if(!sr&&size==sizeof raw&&raw[0]==1){sq_midi_cfg_t c;memcpy(&c,raw+1,sizeof c);if(sq_midi_valid(&c))sq_midi=c;}
    sq_sync_config_source=sq_midi.source;
    return rc;
}
static int sq_store_busy(void){return sq_store_req!=0;}
static void sq_store_request(uint32_t op,uint32_t slot){
    if(sq_running||sq_live_on){sq_msg("STOP TRANSPORT TO SAVE");return;}
    if(sq_store_req||ud_store_req||ud_smp_flash_busy||udw_auto_busy()){sq_msg("STORAGE BUSY");return;}
    if(!sq_store.ready&&sq_store_mount()){sq_msg("STORAGE UNAVAILABLE");return;}
#if !defined(__EMSCRIPTEN__) && !FELUCCA_SQ_WRITE
    sq_msg("DEVICE STORAGE READ ONLY");
    return;
#endif
    uint32_t f=ud_store_audio_guard();sq_store_req=op;sq_store_slot=slot;ud_save_quiet=1;panic_all_req=1;irq_restore(f);
    sq_msg("SAVING...");
}
static void sq_store_remove_pattern(uint32_t id){
    uint32_t k=sq_cache_find(id);if(k<SQ_CACHE_N)sq_cache_flags[k]=0;
    if(sq_p==id){uint32_t next=sq_pattern_neighbor(SQ_NO_PAT,1);sq_p=next==SQ_NO_PAT?0:next;
        if(!sq_cache_get(sq_p,1))sq_msg("SAVE A PATTERN FIRST");else if(next==SQ_NO_PAT)sq_cache_flags[sq_cache_find(sq_p)]=SQ_CACHE_VALID|SQ_CACHE_PLACEHOLDER;sq_step=0;}
    sqb_refresh_pending=1;
}
static void sq_store_remove_song(uint32_t slot){
    if(slot!=sq_s)return;sq_perf_owner=SQ_NO_PAT;uint32_t id=sq_song_neighbor(SQ_NO_PAT,1);sq_s=id==SQ_NO_PAT?0:id;
    if(sqse_open(&sq_editor,&sq_store,sq_s+1u))sq_newsong(sq_s);sq_row=0;
}
/* Called only from the existing quiet foreground store service, after
 * panic has drained notes, voices and the MIDI queue. */
/* Save dialog commits only after confirmation. A cancelled dialog never
 * allocates a cache entry or changes the selected ID. On failure the
 * original editing state remains available for retry. */
static int sq_store_pattern_named(uint32_t id){
    uint32_t src=sq_p;int fresh=sq_save_mode!=SQ_SAVE_OVERWRITE;
    sq_pat_t *p=sq_pat_cached(src);if(!p)return SQST_INVALID;
    if(fresh&&sq_pattern_new_id()!=id)return SQST_INVALID;
    if(fresh&&id!=src){
        sq_pat_t *dst=sq_cache_get(id,1);if(!dst)return SQST_SMALL;
        if(sq_save_mode==SQ_SAVE_COPY)*dst=*p;
        p=dst;
    }
    char old[17];memcpy(old,p->name,17);
    /* NEW at the pristine initial placeholder is safe to reset in place. */
    if(sq_save_mode==SQ_SAVE_NEW){memset(p,0,sizeof *p);p->used=1;p->len=16;}
    str_cpy(p->name,sq_name,17);
    int rc=sqob_pattern_save(&sq_store,id+1u,p,sq_code_buf,sizeof sq_code_buf);
    uint32_t k=sq_cache_find(id);
    if(rc){if(id!=src)sq_cache_flags[k]=0;else memcpy(p->name,old,17);return rc;}
    sq_cache_flags[k]=SQ_CACHE_VALID;
    if(fresh&&id!=src){
        /* SAVE AS NEW forks the edited contents, then reloads the original
         * committed pattern on demand. Preserve unsaved source drafts. */
        uint32_t oldk=sq_cache_find(src);
        if(oldk<SQ_CACHE_N&&((sq_save_mode==SQ_SAVE_COPY&&sqob_pattern_exists(&sq_store,src+1u)==1)||!(sq_cache_flags[oldk]&SQ_CACHE_DIRTY)))
            sq_cache_flags[oldk]=0;
        sq_p=id;sq_step=0;
    }
    sqb_refresh_pending=1;return SQST_OK;
}
static int sq_store_song_save(void){
    sq_perf_capture(&sq_editor.meta);sq_editor.dirty=1;
    if(!sq_perf_valid(&sq_editor.meta))return SQST_INVALID;
    int rc=sqse_save(&sq_editor,&sq_store,sq_code_buf,sizeof sq_code_buf);
    if(!rc)sq_perf_owner=sq_editor.id-1u;
    return rc;
}
static int sq_store_song_named(uint32_t id){
    if(sq_save_mode!=SQ_SAVE_OVERWRITE&&sq_song_new_id()!=id)return SQST_INVALID;
    if(sq_save_mode==SQ_SAVE_NEW){
        /* Explicit DISCARD may leave the source dirty until the new manifest commits. */
        sqob_song_t v={0};str_cpy(v.name,sq_name,17);v.bpm=120;v.kit=1;v.repeat=1;v.level=100;v.count=1;
        sq_perf_capture(&v);if(!sq_perf_valid(&v))return SQST_INVALID;
        int rc=sqob_song_save(&sq_store,id+1u,&v,0,0,sq_code_buf,sizeof sq_code_buf);if(rc)return rc;
        rc=sqse_open(&sq_editor,&sq_store,id+1u);if(!rc){sq_s=id;sq_row=0;sq_perf_owner=id;}return rc;
    }
    char old[17];memcpy(old,sq_editor.meta.name,17);uint16_t oldid=sq_editor.id;
    sq_editor.id=id+1u;str_cpy(sq_editor.meta.name,sq_name,17);
    int rc=sq_store_song_save();
    if(rc){sq_editor.id=oldid;memcpy(sq_editor.meta.name,old,17);return rc;}
    if(sq_s!=id){sq_s=id;sq_row=0;}return SQST_OK;
}
static int sq_store_poll(void){
    if(!sq_store_req)return 0;
    if(sq_running||sq_live_on||ud_smp_flash_busy||udw_auto_busy())return 1;
    uint32_t op=sq_store_req,i=sq_store_slot;int rc=SQST_INVALID;uint8_t reason=0;
    uint32_t old=ud_store_debug(DBG_SQ_STORE);udl_io=5;
    if(op==1&&i<SQ_ID_LIMIT){sq_pat_t *p=sq_pat_cached(i);if(p){rc=sqob_pattern_save(&sq_store,i+1u,p,sq_code_buf,sizeof sq_code_buf);if(!rc)sq_cache_flags[sq_cache_find(i)]&=(uint8_t)~SQ_CACHE_DIRTY;}}
    else if(op==2&&i==sq_s)rc=sq_store_song_save();
    else if(op==3&&i==sq_live_bank){sqob_live_t v;sq_store_live_from_ram(&v);rc=sqob_live_save(&sq_store,i+1u,&v);if(!rc){sq_live_dirty=0;rc=sqob_live_global_save(&sq_store,&v);}}
    else if(op==4&&i<SQ_ID_LIMIT){reason=sq_ref_reason(i);rc=reason?SQOB_REFERENCED:sqob_pattern_delete_reason(&sq_store,i+1u,&reason);if(!rc)sq_store_remove_pattern(i);}
    else if(op==5&&i==sq_s){rc=sqob_song_delete(&sq_store,i+1u);if(!rc)sq_store_remove_song(i);}
    else if(op==6){uint8_t raw[9]={1};memcpy(raw+1,&sq_midi,sizeof sq_midi);rc=sqst_put(&sq_store,SQ_SYNC_KEY,raw,sizeof raw);}
    else if(op==7&&i<SQ_ID_LIMIT)rc=sq_store_pattern_named(i);
    else if(op==8&&i<SQ_ID_LIMIT)rc=sq_store_song_named(i);
    else if(op==9&&i<SQ_ID_LIMIT){
        rc=sq_store_song_save();
        if(!rc){if(sq_leave_new)rc=sq_store_song_named(i);else rc=sq_switch_song(i);}
    }
    /* Manifest commit is final even if optional orphan cleanup fails. */
    if(!rc&&(op==2||op==5||op==8||op==9))(void)sqob_sweep(&sq_store);
    udl_io=0;sq_store_result=rc;sq_store_req=0;ud_store_debug(old);
    if(!sq_store.ready)(void)sq_store_mount();
    sq_msg(!rc?(op==4||op==5?"DELETED":"SAVED"):rc==SQOB_REFERENCED?sq_ref_message(reason):rc==SQST_SMALL?"SAVE PATTERNS FIRST":rc==SQST_FULL?"STORAGE FULL":rc==SQST_INVALID?"SAVE REFERENCED PATTERNS FIRST":"STORAGE ERROR");
    if(ud_save_quiet==1u)ud_save_quiet=2u;
    return 1;
}

#include "sequencer_wire.h"
