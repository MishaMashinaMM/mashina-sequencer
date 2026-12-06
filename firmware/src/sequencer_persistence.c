/* SPDX-License-Identifier: GPL-3.0-only
 * First persistent panel integration. The preview arrays are still the
 * working set; the indexed store itself is not limited to those slots.
 * Target writes remain disabled until the loader/layout and cache work.
 * The emulator uses exactly the same object serialization and NOR API.
 */
#define SQST_FREESTANDING 1
#include "sequencer_objects.h"
#define SQ_FLASH_BASE 0x59000u
#define SQ_FLASH_END  0x71000u
_Static_assert(SQ_FLASH_END-SQ_FLASH_BASE==SQST_SECTOR*SQST_SECTORS,"sequencer partition");
static sqst_t sq_store;
static uint16_t sq_store_index[SQST_INDEX_CAP] __attribute__((section(".pool"),aligned(4)));
static uint8_t sq_store_req,sq_store_slot;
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
static void sq_store_song_from_ram(const sq_song_t *s,sqob_song_t *v){
    memset(v,0,sizeof *v);memcpy(v->name,s->name,17);
    v->rows=s->n;v->bpm=s->bpm;v->countpat=s->countpat;v->kit=s->kit;
    v->repeat=s->repeat;v->level=s->level;v->count=s->count;v->random=s->random;v->trn=s->trn;
}
static int sq_store_row_source(void *ctx,uint32_t i,sqob_row_t *v){
    const sq_song_t *s=ctx;if(i>=s->n)return -1;
    v->pattern=s->row[i].pat+1u;v->bpm=s->row[i].bpm;v->repeat=s->row[i].rep;return 0;
}
static int sq_store_song_to_ram(uint32_t i,const sqob_song_t *v){
    if(v->rows>SQ_ROWS||v->countpat>SQ_PN)return SQST_SMALL;
    sq_song_t staged;memset(&staged,0,sizeof staged);memcpy(staged.name,v->name,17);
    staged.used=1;staged.n=v->rows;staged.bpm=v->bpm;staged.countpat=v->countpat;
    staged.kit=v->kit;staged.repeat=v->repeat;staged.level=v->level;staged.count=v->count;staged.random=v->random;staged.trn=v->trn;
    for(uint32_t j=0;j<v->rows;j++){
        sqob_row_t row;int rc=sqob_song_row(&sq_store,i+1u,v,j,&row);
        if(rc)return rc;if(row.pattern>SQ_PN)return SQST_SMALL;
        staged.row[j]=(sq_row_t){row.pattern-1u,row.repeat,row.bpm};
    }
    sq_song[i]=staged;return SQST_OK;
}
static void sq_store_live_from_ram(sqob_live_t *v){
    memset(v,0,sizeof *v);
    v->bpm=sq_live_bpm;v->level=sq_live_level;v->trn=sq_live_trn;v->filter=song.g[G_DJF];
    for(uint32_t j=0;j<16;j++){v->pattern[j]=sq_live_pat[j];v->channel[j]=sq_live_ch[j];v->note[j]=sq_live_note[j];}
}
static int sq_store_live_to_ram(const sqob_live_t *v){
    for(uint32_t j=0;j<16;j++)if(v->pattern[j]>SQ_PN)return SQST_SMALL;
    sq_live_bpm=v->bpm;sq_live_level=v->level;sq_live_trn=v->trn;song.g[G_DJF]=v->filter;
    for(uint32_t j=0;j<16;j++){sq_live_pat[j]=v->pattern[j];sq_live_ch[j]=v->channel[j];sq_live_note[j]=v->note[j];}
    return SQST_OK;
}
static int sq_store_restore(void){
    int rc=sq_store_mount();if(rc)return rc;
    for(uint32_t j=0;j<SQ_PN;j++){
        rc=sqob_pattern_load(&sq_store,j+1u,&sq_pat[j],sq_code_buf,sizeof sq_code_buf);
        if(rc!=SQST_MISSING&&rc)return rc;
    }
    for(uint32_t j=0;j<SQ_SN;j++){
        sqob_song_t v;rc=sqob_song_load(&sq_store,j+1u,&v);
        if(!rc)rc=sq_store_song_to_ram(j,&v);
        if(rc!=SQST_MISSING&&rc)return rc;
    }
    sqob_live_t v;rc=sqob_live_load(&sq_store,1,&v);
    if(!rc)rc=sq_store_live_to_ram(&v);
    return rc==SQST_MISSING?SQST_OK:rc;
}
static int sq_store_busy(void){return sq_store_req!=0;}
static void sq_store_request(uint32_t op,uint32_t slot){
    if(sq_running||sq_live_on){sq_msg("STOP TRANSPORT TO SAVE");return;}
    if(sq_store_req||ud_store_req||ud_smp_flash_busy||udw_auto_busy()){sq_msg("STORAGE BUSY");return;}
    if(!sq_store.ready&&sq_store_mount()){sq_msg("STORAGE UNAVAILABLE");return;}
#if !defined(__EMSCRIPTEN__)
    /* Compile the exact storage path into the application memory audit,
     * but do not arm its writer before installer ownership is verified. */
    sq_msg("DEVICE STORAGE READ ONLY");
    return;
#endif
    uint32_t f=irq_save();sq_store_req=op;sq_store_slot=slot;ud_save_quiet=1;panic_all_req=1;irq_restore(f);
    sq_msg("SAVING...");
}
static void sq_store_remove_pattern(uint32_t slot){
    sq_pat[slot].used=0;
    for(uint32_t j=0;j<SQ_PN;j++)if(sq_pat[j].used){sq_p=j;break;}
    if(!sq_pat[sq_p].used)sq_newpat(sq_p);
    sq_step=0;
}
static void sq_store_remove_song(uint32_t slot){
    sq_song[slot].used=0;
    for(uint32_t j=0;j<SQ_SN;j++)if(sq_song[j].used){sq_s=j;break;}
    if(!sq_song[sq_s].used)sq_newsong(sq_s);
    sq_row=0;
}
/* Called only from the existing quiet foreground store service, after
 * panic has drained notes, voices and the MIDI queue. */
static int sq_store_poll(void){
    if(!sq_store_req)return 0;
    if(sq_running||sq_live_on||ud_smp_flash_busy||udw_auto_busy())return 1;
    uint32_t op=sq_store_req,i=sq_store_slot;int rc=SQST_INVALID;udl_io=5;
    if(op==1&&i<SQ_PN)rc=sqob_pattern_save(&sq_store,i+1u,&sq_pat[i],sq_code_buf,sizeof sq_code_buf);
    else if(op==2&&i<SQ_SN){sqob_song_t v;sq_store_song_from_ram(&sq_song[i],&v);rc=sqob_song_save(&sq_store,i+1u,&v,sq_store_row_source,&sq_song[i],sq_code_buf,sizeof sq_code_buf);}
    else if(op==3){sqob_live_t v;sq_store_live_from_ram(&v);rc=sqob_live_save(&sq_store,1,&v);}
    else if(op==4&&i<SQ_PN){rc=sq_refs(i)?SQOB_REFERENCED:sqob_pattern_delete(&sq_store,i+1u);if(!rc)sq_store_remove_pattern(i);}
    else if(op==5&&i<SQ_SN){rc=sqob_song_delete(&sq_store,i+1u);if(!rc)sq_store_remove_song(i);}
    /* Manifest commit is final even if optional orphan cleanup fails. */
    if(!rc&&(op==2||op==5))(void)sqob_sweep(&sq_store);
    udl_io=0;sq_store_result=rc;sq_store_req=0;
    if(!sq_store.ready)(void)sq_store_mount();
    sq_msg(!rc?(op>=4?"DELETED":"SAVED"):rc==SQOB_REFERENCED?"PATTERN REFERENCED":rc==SQST_FULL?"STORAGE FULL":rc==SQST_INVALID?"SAVE REFERENCED PATTERNS FIRST":"STORAGE ERROR");
    if(ud_save_quiet==1u)ud_save_quiet=2u;
    return 1;
}
