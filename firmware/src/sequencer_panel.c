/* SPDX-License-Identifier: GPL-3.0-only
 * Persistent SAVE/DELETE uses the foreground object store in the emulator.
 * The temporary decoded workspace counts are NOT the final on-flash limits.
 * Physical NOR writes remain gated pending dynamic catalog integration.
 */
static uint32_t sq_rec_press,sq_play_press;
static uint8_t sq_play_long,sq_sel_long;
static uint32_t sq_sel_press;
static char sq_name[17],sq_notice[40];
enum {SQ_SAVE_OVERWRITE,SQ_SAVE_COPY,SQ_SAVE_NEW};
static uint8_t sq_save_mode;
static int udl_recall(uint32_t slot);
static uint16_t sq_save_dest,sq_leave_dest;
static uint8_t sq_leave_new,sq_leave_choice;
static int udl_recall_song(const sqob_song_t *v);
static uint16_t sq_perf_owner=SQ_NO_PAT;
/* Select even if the assigned kit is empty, so the user can repair the
 * assignment. Playback will still refuse an unavailable kit. */
static int sq_switch_song(uint32_t id){
    if(sqse_open(&sq_editor,&sq_store,id+1u))return SQST_IO;
    sq_s=id;sq_row=0;sq_perf_owner=udl_recall_song(&sq_editor.meta)?SQ_NO_PAT:id;
    return 0;
}
static int sq_recall_start(void){
    if(sq_perf_owner==sq_s)return udl_recall(sq_editor.meta.kit-1u);
    int rc=udl_recall_song(&sq_editor.meta);if(!rc)sq_perf_owner=sq_s;return rc;
}
static void sq_leave_prompt(uint32_t id,uint32_t fresh){sq_leave_dest=id;sq_leave_new=fresh;sq_leave_choice=0;sq_modal=0;sq_confirm=7;sq_notice[0]=0;ud_ui_dirty=1;}
static int udl_recall(uint32_t slot);
static int sq_store_restore(void);
static int sq_store_busy(void);
static int sq_store_live_switch(uint32_t bank);
static void sq_store_request(uint32_t op,uint32_t slot);
static void sq_msg(const char *s){str_cpy(sq_notice,s,sizeof sq_notice);ud_ui_dirty=1;}
static int sq_newpat(uint32_t id){sq_pat_t *p=sq_cache_get(id,1);if(!p)return 0;memset(p,0,sizeof *p);p->used=1;p->len=16;str_cpy(p->name,"PATTERN",17);sq_cache_mark(id);return 1;}
static void sq_newsong(uint32_t id){sq_s=id;sqse_new(&sq_editor,id+1u);}
static void sq_init(void){if(sq_init_done)return;sq_init_done=1;sq_newsong(0);sq_live_defaults();if(sq_store_restore())sq_msg("STORAGE UNAVAILABLE");if(!sq_pat_cached(sq_p)&&sq_newpat(sq_p))sq_cache_flags[sq_cache_find(sq_p)]=SQ_CACHE_VALID|SQ_CACHE_PLACEHOLDER;}
static uint32_t sq_refs(uint32_t p){
    uint32_t n=0;for(uint32_t k=0;k<16;k++)if(sq_live_pat[k]==p+1u)n++;
    if(sq_editor.meta.countpat==p+1u)n++;
    for(uint32_t j=0;j<sq_editor.meta.rows;j++){sqob_row_t r;if(sq_editor_row(j,&r))return n+1u;if(r.pattern==p+1u)n++;}
    return n;
}
static void sq_edit_result(int rc){if(rc)sq_msg(rc==SQST_FULL?"SAVE SONG TO CONTINUE":"ARRANGEMENT ERROR");}
static const char *sq_ref_message(uint32_t reason){return reason==SQ_REF_LIVE?"USED IN LIVE BANK":reason==SQ_REF_SONG?"USED IN SONG":reason==SQ_REF_COUNT?"USED AS COUNT-IN":"PATTERN REFERENCED";}
static uint32_t sq_ref_reason(uint32_t p){
    for(uint32_t k=0;k<16;k++)if(sq_live_pat[k]==p+1u)return SQ_REF_LIVE;
    if(sq_editor.meta.countpat==p+1u)return SQ_REF_COUNT;
    for(uint32_t j=0;j<sq_editor.meta.rows;j++){sqob_row_t r;if(sq_editor_row(j,&r))return 4;if(r.pattern==p+1u)return SQ_REF_SONG;}
    return 0;
}
static void sq_save_pick(uint32_t mode){
    sq_save_mode=mode;
    sq_save_dest=mode==SQ_SAVE_OVERWRITE?(sq_modal==1?sq_p:sq_s):sq_modal==1?sq_pattern_new_id():sq_song_new_id();
    const char *name=mode==SQ_SAVE_NEW?(sq_modal==1?"PATTERN":"SONG"):sq_modal==1?sq_pat_cached(sq_p)->name:sq_editor.meta.name;
    memset(sq_name,' ',16);sq_name[16]=0;memcpy(sq_name,name,str_len(name));sq_pos=0;ud_ui_dirty=1;
}
static void sq_open_name(uint32_t mode){sq_notice[0]=0;sq_modal=mode;sq_save_pick(SQ_SAVE_OVERWRITE);ud_speed_reset();}
static void sq_play_toggle(uint32_t restart){
    if(sq_running&&!restart){uint32_t irq=irq_save();sq_stop();irq_restore(irq);sq_msg("STOPPED");return;}
    if(sq_running&&restart){if(!sq_cache_prepare_start(sq_run_mode==1,sq_initial_pat,sq_run_song)){sq_msg("SAVE PATTERNS TO FREE CACHE");return;}uint32_t irq=irq_save();sq_restart();irq_restore(irq);sq_prefetch_poll();sq_msg("RESTARTED");return;}
    if(sq_mode&&!sq_editor.meta.rows){sq_msg("ADD PATTERNS TO SONG");return;}
    if(sq_mode&&sq_recall_start()){sq_msg("SAVE ASSIGNED USER KIT FIRST");return;}
    if(!sq_mode)sq_perf_owner=SQ_NO_PAT;
    if(!sq_mode&&sq_rec_armed&&sq_recmode){ud_ui_page=UDUI_REC;sq_confirm=6;ud_ui_dirty=1;return;}
    if(!sq_cache_prepare_start(sq_mode,sq_p,sq_s)){sq_msg("SAVE PATTERNS TO FREE CACHE");return;}
    uint32_t irq=irq_save();sq_start(sq_mode,sq_p,sq_s);irq_restore(irq);sq_prefetch_poll();sq_msg(sq_sync_wait?"WAITING FOR CLOCK":"PLAYING");
}
/* Remote song starts must do cache/kit I/O in foreground. */
static void sq_sync_service(void){
    if(!sq_sync_remote)return;
    if(sq_running||sq_live_on||!sq_midi.source||sq_store_busy()||ud_save_quiet||sq_web_busy||ud_smp_flash_busy){sq_sync_remote=0;return;}
    uint32_t mode=sq_mode,pat=sq_p,id=sq_s;
    if((mode&&(!sq_editor.meta.rows||sq_recall_start()))||!sq_cache_prepare_start(mode,pat,id)){
        sq_sync_remote=0;sq_msg("CLOCK START PREPARE ERROR");return;
    }
    if(!mode)sq_perf_owner=SQ_NO_PAT;
    uint32_t f=irq_save();
    if(sq_sync_remote&&!sq_running&&!sq_live_on&&sq_midi.source){sq_sync_remote=0;sq_rec_armed=0;sq_start(mode,pat,id);}
    irq_restore(f);
    sq_msg(sq_running?"WAITING FOR CLOCK":"CLOCK START CANCELLED");
}
static int sq_is_page(void){return ud_ui_page==UDUI_SEQ||ud_ui_page==UDUI_EDIT||ud_ui_page==UDUI_LFO||ud_ui_page==UDUI_REC;}
static int sq_turn(uint32_t role,int32_t range,uint32_t id){return ud_speed(role,panel_enc(role),range,(31u<<16)|id);}
static uint32_t sq_live_ref_turn(uint32_t ref,int32_t delta){
    while(delta){int dir=delta>0?1:-1;uint32_t id=ref?ref-1u:SQ_NO_PAT;
        if(!ref&&dir<0)break;
        uint32_t next=sq_pattern_neighbor(id,dir);
        if(next==SQ_NO_PAT){if(dir<0)ref=0;break;}
        ref=next+1u;delta-=dir;
    }return ref;
}
static void sq_live_bank_turn(int32_t d){
    if(!d)return;
    uint32_t bank=clamp((int32_t)sq_live_bank+d,0,SQOB_LIVE_BANKS-1u);
    if(bank==sq_live_bank)return;
    int rc=sq_store_live_switch(bank);
    if(rc)sq_msg(rc==SQST_FULL?"SAVE BANK FIRST":rc==SQST_SMALL?"SAVE PATTERNS FIRST":"BANK LOAD ERROR");
    else {sq_notice[0]=0;ud_ui_dirty=1;}
}
static int sq_live_input(uint32_t pressed){
    uint32_t mask=1u<<panel.btn[B_SCL],held=fm1_in.buttons&mask;
    if(pressed&mask){
        if(sq_live_on){uint32_t irq=irq_save();sq_live_request_stop();irq_restore(irq);ud_ui_dirty=ui.force=1;return 1;}
        if(ud_ui_page!=UDUI_LIVE){ud_ui_page=UDUI_LIVE;sq_modal=sq_confirm=0;ud_ui_dirty=ui.force=1;}
        sq_sel_press=fm1_ms|1u;sq_sel_long=0;return 1;
    }
    if(sq_sel_press){
        if(held){if(!sq_sel_long&&fm1_ms-(sq_sel_press&~1u)>=700){sq_sel_long=1;
            if(!sq_live_assigned())sq_msg("ASSIGN A PATTERN FIRST");
            else if(sq_running)sq_msg("STOP TRANSPORT FIRST");
            else if(!sq_cache_prepare_live())sq_msg("SAVE PATTERNS TO FREE CACHE");
            else {sq_perf_owner=SQ_NO_PAT;uint32_t irq=irq_save();sq_live_on=1;sq_live_stop=0;sq_live_key=sq_live_queued=255;sq_rec_armed=0;irq_restore(irq);sq_notice[0]=0;ud_ui_dirty=ui.force=1;}
        }return 1;}
        sq_sel_press=0;return 1;
    }
    if(sq_live_on){
        /* Dedicated performance screen: do not change the mode via
         * ordinary page keys or record accidentally. GLO+OCT- remains panic. */
        for(uint32_t k=0;k<4;k++){int32_t d=sq_turn(EN_K1+k,127,0x600|k);if(!d)continue;
            uint32_t irq=irq_save();
            if(!k){if(!sq_midi.source)sq_live_bpm=clamp((int32_t)sq_live_bpm+d,30,300);}
            else if(k==1)sq_live_level=clamp((int32_t)sq_live_level+d,0,100);
            else if(k==2)song.g[G_DJF]=clamp((int32_t)song.g[G_DJF]+d,-64,63);
            else sq_live_trn=clamp((int32_t)sq_live_trn+d,-36,36);
            irq_restore(irq);ud_ui_dirty=1;
        }
        panel_enc(EN_SELECT);panel_enc(EN_ALGO);sq_live_bank_turn(panel_enc(EN_PRESET));return 1;
    }
    if(ud_ui_page!=UDUI_LIVE)return 0;
    uint32_t nav=(1u<<panel.btn[B_ENV])|(1u<<panel.btn[B_FX])|(1u<<panel.btn[B_ARP])|(1u<<panel.btn[B_SEQ])|(1u<<panel.btn[B_EDIT])|(1u<<panel.btn[B_LFO])|(1u<<panel.btn[B_SAVE])|(1u<<panel.btn[B_GLO])|(1u<<panel.btn[B_REC])|(1u<<panel.btn[B_PLAY]);
    if(pressed&(1u<<panel.btn[B_SAVE])){sq_store_request(3,sq_live_bank);return 1;}
    if(pressed&nav){sq_notice[0]=0;return 0;}
    int32_t d=panel_enc(EN_SELECT);if(d){sq_live_page=clamp((int32_t)sq_live_page+d,0,2);ud_ui_dirty=1;}
    d=panel_enc(EN_ALGO);if(d){sq_live_pick=clamp((int32_t)sq_live_pick+d,0,15);ud_ui_dirty=1;}
    sq_live_bank_turn(panel_enc(EN_PRESET));
    for(uint32_t k=0;k<4;k++){d=sq_turn(EN_K1+k,sq_live_page==0?0:127,0x700|(sq_live_page<<5)|sq_live_pick);if(!d)continue;ud_ui_dirty=1;sq_notice[0]=0;
        if(!sq_live_page){
            if(!k){uint16_t val=sq_live_ref_turn(sq_live_pat[sq_live_pick],d);if(val!=sq_live_pat[sq_live_pick]){sq_live_pat[sq_live_pick]=val;sq_live_dirty=1;}}
            if(k==1){sq_live_dirty=1;uint16_t val=sq_live_pat[sq_live_pick];int32_t n=clamp((int32_t)sq_live_pick+d,0,15);while(sq_live_pick<n){sq_live_pat[sq_live_pick]=sq_live_pat[sq_live_pick+1];sq_live_pick++;}while(sq_live_pick>n){sq_live_pat[sq_live_pick]=sq_live_pat[sq_live_pick-1];sq_live_pick--;}sq_live_pat[n]=val;}
        }else if(sq_live_page==1){
            uint32_t irq=irq_save();if(!k){if(!sq_midi.source)sq_live_bpm=clamp((int32_t)sq_live_bpm+d,30,300);}else if(k==1)sq_live_level=clamp((int32_t)sq_live_level+d,0,100);else if(k==2)song.g[G_DJF]=clamp((int32_t)song.g[G_DJF]+d,-64,63);else sq_live_trn=clamp((int32_t)sq_live_trn+d,-36,36);irq_restore(irq);
        }else if(k<2){uint32_t ch=sq_live_ch[sq_live_pick],note=sq_live_note[sq_live_pick];if(!k)ch=clamp((int32_t)ch+d,1,16);else note=clamp((int32_t)note+d,0,127);
            /* No two keys may intercept the same channel/note. */
            uint32_t dup=0;for(uint32_t j=0;j<16;j++)if(j!=sq_live_pick&&sq_live_ch[j]==ch&&sq_live_note[j]==note)dup=1;
            if(dup)sq_msg("MIDI MAP ALREADY USED");else {if(ch!=sq_live_ch[sq_live_pick]||note!=sq_live_note[sq_live_pick])sq_live_dirty=1;sq_live_ch[sq_live_pick]=ch;sq_live_note[sq_live_pick]=note;}
        }
    }
    if(!sq_live_page&&(pressed&(1u<<panel.btn[B_OCTDN]))){if(sq_live_pat[sq_live_pick])sq_live_dirty=1;sq_live_pat[sq_live_pick]=0;ud_ui_dirty=1;}
    return 1;
}
#include "sequencer_browser.h"
static int sq_panel_input(uint32_t pressed){
#define SB(b) (pressed&(1u<<panel.btn[b]))
    sq_init();
    if(sq_store_busy())return 1;
    if(sq_prefetch_miss){sq_prefetch_miss=0;sq_msg("PATTERN PREFETCH MISSED");}
    if(sq_live_input(pressed))return 1;
    if(!sq_pat_cached(sq_p)&&!sq_cache_get(sq_p,1)){sq_msg("SAVE A PATTERN FIRST");return 1;}
    if(SB(B_SEQ)||SB(B_EDIT)||SB(B_LFO)){
        if(!sq_running)sq_mode=SB(B_LFO)?1:0;
        if(SB(B_LFO)&&ud_ui_page==UDUI_LFO)sq_page=(sq_page+1)%4;
        /* Each section owns its last subpage. Refresh a retained browser
         * window on entry, since patterns may have changed elsewhere. */
        if(SB(B_EDIT)&&ud_ui_page!=UDUI_EDIT&&sq_edit_page)sqb_refresh_pending=1;
        sqb_confirm=0;
        ud_ui_page=SB(B_SEQ)?UDUI_SEQ:SB(B_EDIT)?UDUI_EDIT:UDUI_LFO;
        sq_modal=sq_confirm=sq_action=0;ud_ui_hot=255;sq_notice[0]=0;ud_ui_dirty=ui.force=1;
    }else if(SB(B_ENV)||SB(B_FX)||SB(B_ARP)){sq_modal=sq_confirm=0;return 0;}
    if(ud_ui_page==UDUI_EDIT&&sq_edit_page)return sqb_input(pressed);
    if(ud_ui_page==UDUI_EDIT&&!sq_modal&&!sq_confirm&&!sq_play_press){int32_t page=panel_enc(EN_SELECT);if(page>0){sq_edit_page=1;sq_notice[0]=0;sqb_reset();ud_ui_dirty=ui.force=1;return 1;}}
    if(SB(B_REC)&&ud_ui_page!=UDUI_SAVE)sq_rec_press=fm1_ms|1u;
    if(sq_rec_press&&!(fm1_in.buttons&(1u<<panel.btn[B_REC]))){
        uint32_t elapsed=fm1_ms-(sq_rec_press&~1u);sq_rec_press=0;
        if(elapsed>=700){ud_ui_page=UDUI_REC;ui.force=1;}else {if(sq_running&&sq_run_mode){sq_rec_armed=0;sq_msg("SONG RECORD DISABLED");}else{sq_rec_armed^=1;sq_msg(sq_rec_armed?"REC ARMED":"REC OFF");}}
        ud_ui_dirty=1;
    }
    if(SB(B_PLAY)&&ud_ui_page!=UDUI_SAVE&&!sq_modal&&!sq_confirm){sq_play_press=fm1_ms|1u;sq_play_long=0;return 1;}
    if(sq_play_press){
        if(fm1_in.buttons&(1u<<panel.btn[B_PLAY])){if(!sq_play_long&&fm1_ms-(sq_play_press&~1u)>=700){sq_play_long=1;sq_play_toggle(1);}return 1;}
        sq_play_press=0;if(!sq_play_long)sq_play_toggle(0);return 1;
    }
    if(!sq_is_page()&&!sq_confirm)return 0;
    if(SB(B_SAVE)&&ud_ui_page!=UDUI_REC){if(sq_running)sq_msg("STOP TRANSPORT TO SAVE");else sq_open_name(ud_ui_page==UDUI_LFO?2:1);return 1;}
    if(sq_modal){
        static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_:";
        int32_t d=panel_enc(EN_SELECT);if(d){sq_pos=clamp((int32_t)sq_pos+d,0,15);ud_ui_dirty=1;}
        d=sq_turn(EN_K1,37,0x400|sq_pos);
        if(d){int32_t a=0;while(alphabet[a]&&alphabet[a]!=sq_name[sq_pos])a++;if(!alphabet[a])a=0;int32_t n=sizeof alphabet-1;a=(a+d%n+n)%n;sq_name[sq_pos]=alphabet[a];}
        int32_t mode=panel_enc(EN_K2);if(mode){uint32_t pick=clamp((int32_t)sq_save_mode+mode,0,2);if(pick!=sq_save_mode){sq_notice[0]=0;sq_save_pick(pick);}}
        if(SB(B_OCTUP)){
            uint32_t n=16;while(n&&sq_name[n-1]==' ')n--;
            if(!n)sq_msg("ENTER A NAME");
            else if(sq_save_dest==SQ_NO_PAT)sq_msg("NO FREE ID");
            else if(sq_modal==2&&sq_save_mode==SQ_SAVE_NEW&&sq_editor.dirty){sq_name[n]=0;sq_leave_prompt(sq_save_dest,1);}
            else{
                sq_name[n]=0;uint32_t op=sq_modal;
                sq_modal=0;
                sq_store_request(op+6,sq_save_dest);
            }
        }
        if(SB(B_OCTDN))sq_modal=0;
        if(d||pressed)ud_ui_dirty=1;return 1;
    }
    if(sq_confirm==7){
        int32_t d=panel_enc(EN_K2);if(d){sq_leave_choice=clamp((int32_t)sq_leave_choice+d,0,2);ud_ui_dirty=1;}
        if(SB(B_OCTDN)||SB(B_OCTUP)){
            sq_confirm=0;ud_ui_dirty=1;
            if(SB(B_OCTDN)||sq_leave_choice==2)sq_msg("CANCELLED");
            else if(sq_running)sq_msg("STOP TRANSPORT FIRST");
            else if(sq_leave_choice==0)sq_store_request(9,sq_leave_dest);
            else if(sq_leave_new)sq_store_request(8,sq_leave_dest);
            else if(sq_switch_song(sq_leave_dest))sq_msg("SONG LOAD ERROR");
        }return 1;
    }
    if(sq_confirm){
        if(sq_running){sq_confirm=0;sq_msg("STOP TO CHANGE STRUCTURE");return 1;}
        if(SB(B_OCTDN)){sq_confirm=0;ud_ui_dirty=1;}
        else if(SB(B_OCTUP)){
            if(sq_confirm==1){sq_pat_t *p=sq_pat_cached(sq_p);memset(p->hit,0,sizeof p->hit);sq_cache_mark(sq_p);sq_msg("PATTERN CLEARED");}
            if(sq_confirm==2){sq_store_request(4,sq_p);}
            if(sq_confirm==3){sqse_clear(&sq_editor);sq_row=0;sq_msg("SONG CLEARED");}
            if(sq_confirm==4)sq_store_request(5,sq_s);
            if(sq_confirm==6){uint32_t irq=irq_save();sq_start(0,sq_p,sq_s);irq_restore(irq);sq_msg("REPLACE RECORDING");}
            if(sq_confirm==5)sq_edit_result(sqse_delete(&sq_editor,sq_row));
            sq_confirm=0;sq_action=0;ud_ui_dirty=1;
        }return 1;
    }
    int32_t d=sq_turn(EN_PRESET,127,1);
    if(d&&ud_ui_page!=UDUI_REC){
        if(ud_ui_page==UDUI_LFO){
            uint32_t id=sq_song_turn(sq_s,d);
            if(id!=sq_s){
                if(sq_running)sq_msg("STOP TO CHANGE SONG");
                else if(sq_editor.dirty){sq_leave_prompt(id,0);return 1;}
                else if(sq_switch_song(id))sq_msg("SONG LOAD ERROR");
            }
        }
        else{uint32_t id=sq_pattern_turn(sq_p,d,0);
            if(id!=sq_p){if(sq_cache_get(id,0)){uint32_t oldk=sq_cache_find(sq_p);if(oldk<SQ_CACHE_N&&(sq_cache_flags[oldk]&SQ_CACHE_PLACEHOLDER))sq_cache_flags[oldk]=0;sq_p=id;sq_step=0;if(sq_running&&!sq_run_mode)sq_pending_pattern=sq_p;}
            else sq_msg("SAVE A PATTERN FIRST");}}
        sq_action=0;ud_ui_dirty=1;
    }
    sq_pat_t *p=sq_pat_cached(sq_p);sq_song_t *s=&sq_editor.meta;
    int32_t a=panel_enc(EN_ALGO),b=panel_enc(EN_SELECT);
    if(ud_ui_page==UDUI_SEQ){sq_pad=clamp((int32_t)sq_pad+a,0,15);sq_step=clamp((int32_t)sq_step+b,0,p->len>16u?SQ_STEPS-1u:15u);}
    if(ud_ui_page==UDUI_LFO){sq_page=clamp((int32_t)sq_page+b,0,3);if(!sq_page&&!(sq_running&&sq_run_mode==1&&sq_run_song==sq_s))sq_row=clamp((int32_t)sq_row+a,0,s->rows);if(b)sq_action=0;}
    if(a||b)ud_ui_dirty=1;
    for(uint32_t k=0;k<4;k++){
        int32_t range=127;
        if(ud_ui_page==UDUI_REC&&k>=2)range=0;
        if(ud_ui_page==UDUI_LFO&&sq_page==2)range=0;
        if(ud_ui_page==UDUI_SEQ&&k==3)range=0;
        if(ud_ui_page==UDUI_EDIT)range=k==0?SQ_STEPS-1u:0;
        d=sq_turn(EN_K1+k,range,(ud_ui_page<<11)|(sq_page<<9)|(sq_pad<<5)|sq_step);
        if(!d)continue;ud_ui_hot=k;ud_ui_dirty=1;sq_notice[0]=0;
        if(ud_ui_page==UDUI_SEQ){uint32_t irq=irq_save();sq_hit_t *h=&p->hit[sq_pad][sq_step];
            if(k==0){/* Ring: OFF, ON (default velocity 100), explicit 1..127.
                 * Acceleration may skip numeric values, but never OFF or ON. */
                int32_t v=h->vel==0?0:h->vel==128?1:h->vel+1;
                int32_t next=(v+d%129+129)%129;
                if(d>0){if(v==0)next=1;else if(v==1)next=2;else if(v+d>=129)next=0;}
                else if(d<0){if(v==0)next=128;else if(v==1)next=0;else if(v+d<=1)next=1;}
                h->vel=next==0?0:next==1?128:next-1;if(!h->vel)memset(h,0,sizeof *h);}
            else if(h->vel&&k==1)h->timing=clamp((int32_t)h->timing+d,-50,50);
            else if(h->vel&&k==2)h->pitch=clamp((int32_t)h->pitch+d,-24,24);
            else if(h->vel&&k==3)h->layer=clamp((int32_t)h->layer+d,0,2);
            sq_cache_mark(sq_p);irq_restore(irq);
        }else if(ud_ui_page==UDUI_EDIT){if(sq_running){sq_msg("STOP TO CHANGE STRUCTURE");continue;}if(!k){p->len=clamp((int32_t)p->len+d,1,SQ_STEPS);sq_cache_mark(sq_p);if(p->len<=16u&&sq_step>15u)sq_step=15;}else sq_action=k;}
        else if(ud_ui_page==UDUI_REC){if(!k)sq_quant=clamp((int32_t)sq_quant+d,0,100);else if(k==1)sq_recvel=clamp((int32_t)sq_recvel+d,0,127);else if(k==2)sq_recmode=clamp((int32_t)sq_recmode+d,0,1);else sq_reclayer=clamp((int32_t)sq_reclayer+d,0,2);}
        else if(sq_page==0&&sq_row<s->rows){
            if(sq_running){sq_msg("STOP TO CHANGE ARRANGEMENT");continue;}
            sqob_row_t row;if(sq_editor_row(sq_row,&row)){sq_msg("ARRANGEMENT ERROR");continue;}
            if(!k)row.pattern=sq_pattern_turn(row.pattern-1u,d,0)+1u;
            else if(k==1)row.repeat=clamp((int32_t)row.repeat+d,1,127);
            else if(k==2){int32_t bpm=row.bpm?row.bpm:29;int32_t v=clamp(bpm+d,29,300);row.bpm=v==29?0:v;}
            else {uint32_t n=clamp((int32_t)sq_row+d,0,s->rows-1u);int rc=sqse_move(&sq_editor,&sq_store,sq_row,n);if(!rc)sq_row=n;sq_edit_result(rc);continue;}
            sq_edit_result(sqse_replace(&sq_editor,sq_row,&row));
        }
        else if(sq_page==1){if(sq_running){sq_msg("STOP TO CHANGE SONG");continue;}sq_editor.dirty=1;if(!k)s->bpm=clamp((int32_t)s->bpm+d,30,300);else if(k==1){s->kit=clamp((int32_t)s->kit+d,1,8);if(!sq_running)udl_recall(s->kit-1);}else if(k==2)s->repeat=clamp((int32_t)s->repeat+d,1,128);else s->level=clamp((int32_t)s->level+d,0,100);}
        else if(sq_page==2)sq_action=k+1;
        else if(sq_page==3){if(sq_running){sq_msg("STOP TO CHANGE SONG");continue;}sq_editor.dirty=1;if(!k)s->trn=clamp((int32_t)s->trn+d,-36,36);else if(k==1)s->count=clamp((int32_t)s->count+d,1,8);else if(k==2){s->countpat=sq_live_ref_turn(s->countpat,d);}else s->random=clamp((int32_t)s->random+d,0,100);}
    }
    if(SB(B_OCTUP)){
        if(sq_running){sq_msg("STOP TO CHANGE STRUCTURE");return 1;}
        if(ud_ui_page==UDUI_EDIT){if(sq_action==1){sq_open_name(1);sq_save_pick(SQ_SAVE_COPY);}else if(sq_action==2)sq_confirm=1;else if(sq_action==3)sq_confirm=2;}
        if(ud_ui_page==UDUI_LFO&&sq_page==0){sqob_row_t row={(uint16_t)(sq_p+1u),0,1};sq_edit_result(sqse_insert(&sq_editor,sq_row,&row));}
        if(ud_ui_page==UDUI_LFO&&sq_page==2){
            if(sq_action==1){
                sq_open_name(2);sq_save_pick(SQ_SAVE_COPY);
            }else if(sq_action==2)sq_confirm=3;else if(sq_action==3)sq_confirm=4;
        }
        ud_ui_dirty=1;
    }
    if(SB(B_OCTDN)&&ud_ui_page==UDUI_LFO&&!sq_page&&sq_row<s->rows){sq_confirm=5;ud_ui_dirty=1;}
    return 1;
#undef SB
}
/* LCD transfers, not canvas clears, cause the visible blanking on the
 * physical panel. Retain signatures of independently composed regions.
 * Clear only on layout/overlay transitions, wake or explicit invalidation.
 * No extra framebuffer: the existing canvas is reused for changed strips. */
static uint32_t sq_draw_layout=~0u,sq_draw_region;
static uint32_t sq_draw_keys[32],sq_draw_sigs[32];
static uint8_t sq_draw_full;
static void sq_draw_begin(uint32_t layout){
    sq_draw_full=ui.force||sq_draw_layout!=layout;
    sq_draw_layout=layout;sq_draw_region=0;
    if(sq_draw_full){memset(sq_draw_keys,0,sizeof sq_draw_keys);lcd_fill(0,0,240,240,T_BG);}
    ui.force=sq_draw_full;
}
static int sq_region_changed(uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint32_t sig){
    uint32_t k=sq_draw_region++,key=x|(y<<8)|(w<<16)|(h<<24);
    if(k>=32u)return 1;
    int changed=sq_draw_full||sq_draw_keys[k]!=key||sq_draw_sigs[k]!=sig;
    sq_draw_keys[k]=key;sq_draw_sigs[k]=sig;return changed;
}
static void sq_blit(uint32_t x,uint32_t y){
    uint32_t sig=2166136261u;
    for(uint32_t i=0;i<cv_w*cv_h;i++)sig=(sig^cv_px[i])*16777619u;
    if(sq_region_changed(x,y,cv_w,cv_h,sig))cv_blit(x,y);
}
static void sq_text_line(uint32_t x,uint32_t y,uint32_t w,const aafont_t *f,const char *s,uint16_t c,uint16_t bg,int align){
    cv_begin(w,f->h,bg);cv_text(align?ink_in(f,s,(int32_t)w):0,0,f,s,c);sq_blit(x,y);
}
static uint16_t sq_row_bg(uint32_t pad){return pad==sq_pad?RGB(48,48,48):pad&1?RGB(23,23,23):RGB(36,36,36);}
/* One canvas per vertical step strip. Its exact signature encodes the
 * visible hit mask, length, edit selection and play cursor. Normal playback
 * updates only the two strips containing the old and new cursor. */
static void sq_grid_draw(const sq_pat_t *p,uint32_t base,uint32_t cursor){
    if(sq_region_changed(0,41,22,160,sq_pad)){
        cv_begin(22,160,T_BG);
        for(uint32_t pad=0;pad<16;pad++){uint16_t bg=sq_row_bg(pad);char b[8];cv_rect(0,pad*10,22,10,bg);fmt_int(b,pad+1);cv_text_in(1,pad*10+CAP_IN(X,10),18,&AF_X,b,pad==sq_pad?T_VALUE:T_MID,bg);}
        cv_blit(0,41);
    }
    for(uint32_t st=0;st<16;st++){
        uint32_t pos=base+st,mask=0;
        for(uint32_t pad=0;pad<16;pad++)if(p->hit[pad][pos].vel)mask|=1u<<pad;
        uint32_t sig=mask|((uint32_t)sq_pad<<16)|((pos>=p->len)<<20)|((pos==sq_step)<<21)|((pos==cursor)<<22);
        uint32_t x=22+st*13;
        if(!sq_region_changed(x,41,13,160,sig))continue;
        cv_begin(13,160,T_BG);
        for(uint32_t pad=0;pad<16;pad++){
            uint32_t y=pad*10;cv_rect(0,y,13,10,sq_row_bg(pad));
            uint16_t col=pos>=p->len?RGB(18,18,18):mask&(1u<<pad)?T_VALUE:pos%4==0?RGB(67,67,67):RGB(44,44,44);
            cv_rect(0,y+1,11,8,col);if(pos==cursor)cv_rect(0,y+1,1,8,T_TEXT);if(pad==sq_pad&&pos==sq_step)cv_frame(0,y,11,10,T_TEXT);
        }cv_blit(x,41);
    }
    if(sq_region_changed(230,41,10,160,sq_pad)){
        cv_begin(10,160,T_BG);for(uint32_t pad=0;pad<16;pad++)cv_rect(0,pad*10,10,10,sq_row_bg(pad));cv_blit(230,41);
    }
}
static void sq_value(uint32_t k,const char *label,int32_t val,uint32_t y,uint32_t h){char b[20];fmt_int(b,val);sq_card(k,label,b,y,h);}
static void sq_pct(uint32_t k,const char *label,int32_t val,uint32_t y,uint32_t h){char b[20];udg_num(b,val,0);str_cpy(b+str_len(b),"%",2);sq_card(k,label,b,y,h);}
static void sq_inline(uint32_t k,const char *label,const char *val,uint32_t y){uint16_t bg=RGB(36,36,36);cv_begin(115,10,bg);char b[3]={'K',(char)('1'+k),0};cv_text(2,CAP_IN(X,10),&AF_X,b,T_VALUE);cv_text(19,CAP_IN(X,10),&AF_X,label,T_TEXT);cv_text_r(112,CAP_IN(X,10),&AF_X,val,T_VALUE,bg);sq_blit(3+(k&1)*119,y+(k>>1)*10);}
static void sq_format_ref(char *b,uint32_t ref){if(ref<1000u){b[0]='0'+ref/100;b[1]='0'+ref/10%10;b[2]='0'+ref%10;b[3]=0;}else fmt_int(b,ref);}
static void sq_live_label(char *b,uint32_t ref){if(!ref){str_cpy(b,"EMPTY",24);return;}sq_format_ref(b,ref);uint32_t n=str_len(b);b[n++]=' ';if(!sq_pattern_name(ref-1u,b+n))str_cpy(b+n,"MISSING",17);}
static void sq_live_settings_draw(int compact){char b[24];const char *unit;fmt_int(b,sq_sync_bpm_display(sq_live_bpm));draw_engine_grid_cell_sized(0,sq_midi.source?"EXT BPM":"BPM",b,T_VALUE,(sq_live_bpm-30)*1000/270,0,compact);fmt_int(b,sq_live_level);str_cpy(b+str_len(b),"%",2);draw_engine_grid_cell_sized(1,"LEVEL",b,T_VALUE,sq_live_level*10,0,compact);djf_format(song.g[G_DJF],b,&unit);str_cpy(b+str_len(b),unit,sizeof b-str_len(b));draw_engine_grid_cell_sized(2,"DJ FILTER",b,T_VALUE,-1,0,compact);udg_num(b,sq_live_trn,1);draw_engine_grid_cell_sized(3,"TRANSPOSE",b,T_VALUE,(sq_live_trn+36)*1000/72,0,compact);}
static int sq_live_draw(void){
    if(ud_ui_page!=UDUI_LIVE)return 0;static uint32_t last=~0u,last_reps=~0u,last_sync=~0u;uint32_t sig=((uint32_t)sq_live_on<<24)|((uint32_t)sq_live_stop<<23)|((uint32_t)sq_running<<22)|((uint32_t)sq_live_key<<12)|((uint32_t)sq_live_queued<<4)|sq_play_step;
    uint32_t sync=sq_sync_bpm|((uint32_t)sq_sync_wait<<16)|((uint32_t)sq_sync_paused<<20);
    if(sig!=last||last_reps!=sq_live_reps||sync!=last_sync){last=sig;last_reps=sq_live_reps;last_sync=sync;ud_ui_dirty=1;}if(!ud_ui_dirty&&!ui.force)return 1;ud_ui_dirty=0;ud_ui_edit_signature=~0u;ud_glo_drawn=255;sq_draw_begin(0x100u|(sq_live_on?4u:sq_live_page));char b[32];
    if(sq_live_on){
        sq_text_line(3,1,234,&AF_M,"LIVE PERFORMANCE",T_VALUE,T_BG,1);
        if(sq_running){
            cv_begin(240,19,T_BG);sq_live_label(b,sq_play_pattern+1);cv_text_fit(3,0,&AF_M,b,T_TEXT,T_BG,163);
            b[0]='x';fmt_int(b+1,sq_live_reps);if(sq_live_reps==999999u)str_cpy(b+str_len(b),"+",2);
            cv_text_r(237,CAP_IN(S,19),&AF_S,b,T_TEXT,T_BG);sq_blit(0,19);
        }else {cv_begin(240,19,T_BG);cv_text(3,0,&AF_M,"PRESS WHITE KEY",T_TEXT);sq_blit(0,19);}
        if(sq_sync_paused)str_cpy(b,"CLOCK STOP",sizeof b);else if(sq_sync_wait)str_cpy(b,"CLOCK WAIT",sizeof b);else if(sq_live_stop)str_cpy(b,"STOP AT END",sizeof b);else if(sq_live_queued<16)sq_live_label(b,sq_live_queue_pat+1u);else str_cpy(b,"NO QUEUED PATTERN",sizeof b);
        sq_text_line(3,38,234,&AF_S,b,T_VALUE,T_BG,0);cv_begin(240,9,T_BG);uint32_t steps=sq_running&&sq_pat_cached(sq_play_pattern)->len>16u?SQ_STEPS:16u,cell=steps==SQ_STEPS?7u:15u;for(uint32_t st=0;st<steps;st++)cv_rect(3+st*cell,1,cell-2u,7,sq_running&&st==sq_play_step?T_TEXT:sq_running&&st<sq_pat_cached(sq_play_pattern)->len?T_VALUE:RGB(42,42,42));sq_blit(0,54);sq_live_settings_draw(1);
        sq_text_line(3,205,234,&AF_X,sq_notice[0]?sq_notice:"PRESET: BANK / SEL: STOP AT END",T_TEXT,T_BG,0);
        cv_begin(240,18,T_BG);cv_rect(3,1,234,16,T_VALUE);str_cpy(b,"BANK ",sizeof b);fmt_int(b+5,sq_live_bank+1u);str_cpy(b+str_len(b),"/16",4);cv_text(8,1,&AF_S,b,T_INK);cv_text_r(232,1,&AF_S,"PRESET",T_INK,T_VALUE);sq_blit(0,222);
    }else if(sq_live_page==1){sq_text_line(3,1,234,&AF_M,"LIVE SETTINGS",T_VALUE,T_BG,1);sq_live_settings_draw(0);}
    else if(!sq_live_page){
        sq_text_line(3,1,234,&AF_M,"LIVE PATTERNS",T_VALUE,T_BG,1);
        /* All 16 keys remain visible: 01..08 left, 09..16 right.
         * Separate canvases preserve the existing LCD scratch size. */
        for(uint32_t col=0;col<2;col++){
            cv_begin(115,152,T_BG);cv_text(3,0,&AF_X,"KEY",T_MID);cv_text(24,0,&AF_X,"PATTERN",T_MID);
            for(uint32_t row=0;row<8;row++){
                uint32_t k=col*8+row,y=10+row*17;
                uint16_t bg=k==sq_live_pick?T_VALUE:row&1?RGB(23,23,23):RGB(36,36,36),ink=k==sq_live_pick?T_INK:T_TEXT;
                cv_rect(0,y,115,16,bg);b[0]='0'+(k+1)/10;b[1]='0'+(k+1)%10;b[2]=0;
                cv_text(3,y+CAP_IN(X,16),&AF_X,b,ink);
                sq_live_label(b,sq_live_pat[k]);cv_text_fit(24,y+CAP_IN(X,16),&AF_X,b,ink,bg,88);
            }sq_blit(3+col*119,26);
        }
        if(sq_live_pat[sq_live_pick])fmt_int(b,sq_live_pat[sq_live_pick]);else str_cpy(b,"EMPTY",6);sq_inline(0,"PAT",b,181);
        fmt_int(b,sq_live_pick+1);sq_inline(1,"MOVE",b,181);
        sq_text_line(3,198,234,&AF_X,sq_notice[0]?sq_notice:"PRESET: BANK / OCT- CLEAR",T_TEXT,T_BG,0);
    }else{
        sq_text_line(3,1,234,&AF_M,"LIVE MIDI MAP",T_VALUE,T_BG,1);
        uint32_t first=sq_live_pick>=10?sq_live_pick-9:0;
        cv_begin(240,150,T_BG);cv_text(5,0,&AF_X,"KEY",T_MID);cv_text(48,0,&AF_X,sq_live_page==2?"CHANNEL":"PATTERN",T_MID);if(sq_live_page==2)cv_text(163,0,&AF_X,"NOTE",T_MID);
        for(uint32_t row=0;row<10;row++){uint32_t k=first+row;if(k>=16)break;uint32_t y=10+row*14;uint16_t bg=k==sq_live_pick?T_VALUE:k&1?RGB(23,23,23):RGB(36,36,36),ink=k==sq_live_pick?T_INK:T_TEXT;cv_rect(0,y,240,14,bg);fmt_int(b,k+1);cv_text(5,y+CAP_IN(X,14),&AF_X,b,ink);
            if(sq_live_page==2){fmt_int(b,sq_live_ch[k]);cv_text(48,y+CAP_IN(X,14),&AF_X,b,ink);fmt_int(b,sq_live_note[k]);cv_text(163,y+CAP_IN(X,14),&AF_X,b,ink);}else{sq_live_label(b,sq_live_pat[k]);cv_text_fit(48,y+CAP_IN(X,14),&AF_X,b,ink,bg,185);}
        }sq_blit(0,26);
        if(sq_live_page==2){fmt_int(b,sq_live_ch[sq_live_pick]);sq_inline(0,"CH",b,181);fmt_int(b,sq_live_note[sq_live_pick]);sq_inline(1,"NOTE",b,181);}else{if(sq_live_pat[sq_live_pick])fmt_int(b,sq_live_pat[sq_live_pick]);else str_cpy(b,"EMPTY",6);sq_inline(0,"PAT",b,181);fmt_int(b,sq_live_pick+1);sq_inline(1,"MOVE",b,181);}
        sq_text_line(3,198,234,&AF_X,sq_notice[0]?sq_notice:sq_live_page==2?"PRESET: BANK / ALGO: KEY":"PRESET: BANK / OCT- CLEAR",T_TEXT,T_BG,0);
    }
    if(!sq_live_on){cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,"SEL",T_INK,T_VALUE);str_cpy(b,"BANK ",sizeof b);fmt_int(b+5,sq_live_bank+1u);str_cpy(b+str_len(b),"/16",4);if(sq_live_dirty)str_cpy(b+str_len(b)," *",3);cv_text(51,1,&AF_S,b,T_TEXT);fmt_int(b,sq_live_page+1);str_cpy(b+str_len(b),"/3",3);cv_text_r(237,1,&AF_S,b,T_VALUE,T_BG);sq_blit(0,222);}
    ui.force=0;return 1;
}
static int sqb_draw(void){
    if(ud_ui_page!=UDUI_EDIT||!sq_edit_page)return 0;
    static uint8_t last_running=255;if(last_running!=sq_running){last_running=sq_running;ud_ui_dirty=1;}
    if(!ud_ui_dirty&&!ui.force)return 1;
    ud_ui_dirty=0;ud_ui_edit_signature=~0u;ud_glo_drawn=255;sq_draw_begin(0x200u|(sqb_confirm?1u:0u)|(!sqb_count?2u:0u));
    char b[40],v[24];
    sq_text_line(3,1,234,&AF_M,"PATTERN BROWSER",T_VALUE,T_BG,1);
    cv_begin(240,17,T_BG);cv_text(3,2,&AF_X,"FILTER",T_MID);
    const char *filter=sqb_filter==0?"ID":sqb_filter==1?"A-Z":sqb_filter==28?"0-9":sqb_filter==29?"#":v;
    v[0]='A'+sqb_filter-2;v[1]=0;
    cv_rect(49,0,42,16,T_VALUE);cv_text_in(49,1,42,&AF_S,filter,T_INK,T_VALUE);
    fmt_int(b,sqb_total?sqb_pos+1u:0);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),sqb_total);
    cv_text_r(237,1,&AF_S,b,T_VALUE,T_BG);sq_blit(0,19);
    for(uint32_t col=0;col<2;col++){
        cv_begin(115,144,T_BG);
        for(uint32_t row=0;row<8;row++){
            uint32_t k=col*8u+row,y=row*18u;if(k>=sqb_count)break;
            int selected=sqb_first+k==sqb_pos;
            uint16_t bg=selected?T_VALUE:row&1?RGB(23,23,23):RGB(36,36,36),ink=selected?T_INK:T_TEXT;
            cv_rect(0,y,115,17,bg);sq_format_ref(b,sqb_list[k].id+1u);
            uint32_t n=str_len(b);b[n++]=' ';str_cpy(b+n,sqb_list[k].name,17);
            cv_text_fit(3,y+CAP_IN(X,17),&AF_X,b,ink,bg,109);
        }sq_blit(3+col*119,37);
    }
    if(!sqb_count)sq_text_line(3,88,234,&AF_S,"NO MATCHING SAVED PATTERNS",T_MID,T_BG,1);
    fmt_int(b,sqb_total?sqb_first/16u+1u:0);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),(sqb_total+15u)/16u);sq_inline(0,"PAGE",b,183);
    sq_inline(1,"END","FIRST/LAST",183);
    fmt_int(b,sqb_length);sq_inline(2,"LENGTH",sqb_length?b:"ALL",183);
    fmt_int(b,sqb_pads?sqb_pads-1u:0u);sq_inline(3,"PADS",sqb_pads?b:"ALL",183);
    sq_text_line(3,205,234,&AF_X,sq_notice[0]?sq_notice:"ALGO: FILTER / PRESET: BROWSE",T_TEXT,T_BG,0);
    sq_text_line(3,214,234,&AF_X,"OCT+: SELECT / OCT-: DELETE / PLAY",T_MID,T_BG,0);
    cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,"EDIT",T_INK,T_VALUE);cv_text(51,1,&AF_S,"PATTERN BROWSER",T_TEXT);cv_text_r(237,1,&AF_S,"2/2",T_VALUE,T_BG);sq_blit(0,222);
    if(sqb_confirm){
        uint32_t id=sqb_selected();sq_live_label(b,id==SQ_NO_PAT?0:id+1u);
        cv_begin(220,74,RGB(25,25,25));cv_rect(0,0,220,2,T_VALUE);cv_text_in(0,10,220,&AF_M,"DELETE PATTERN?",T_VALUE,RGB(25,25,25));
        cv_text_in(0,31,220,&AF_S,b,T_TEXT,RGB(25,25,25));cv_text_in(0,53,220,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,RGB(25,25,25));cv_blit(10,81);
    }
    ui.force=0;return 1;
}
static int sq_panel_draw(void){
    if(sq_live_draw())return 1;
    if(sqb_draw())return 1;
    if(!sq_is_page()){sq_draw_layout=~0u;return 0;}
    /* Snapshot transport fields together; never move the edit cursor in
     * response to audio playback. Repeated pattern IDs can be distinct rows. */
    uint32_t irq=irq_save();
    uint32_t following=sq_running&&sq_run_mode==1&&sq_run_song==sq_s&&ud_ui_page==UDUI_LFO&&sq_page==0;
    uint32_t playing_row=following?sq_play_row:SQ_ROW_NONE;
    uint32_t playing_bpm=sq_sync_bpm_display(sq_running?sq_play_bpm:sq_editor.meta.bpm);
    uint32_t now=(sq_running?(1u<<31):0u)|((uint32_t)sq_play_pattern<<8)|sq_play_step|((uint32_t)sq_sync_wait<<25)|((uint32_t)sq_sync_paused<<27);
    irq_restore(irq);
    static uint32_t last_draw_step=~0u,last_draw_row=~0u,last_draw_bpm=~0u,last_follow=~0u;
    if(now!=last_draw_step||playing_row!=last_draw_row||playing_bpm!=last_draw_bpm||following!=last_follow){last_draw_step=now;last_draw_row=playing_row;last_draw_bpm=playing_bpm;last_follow=following;ud_ui_dirty=1;}
    if(!ud_ui_dirty&&!ui.force)return 1;
    sq_init();if(!sq_pat_cached(sq_p)&&!sq_cache_get(sq_p,1))return 1;ud_ui_dirty=0;ud_ui_edit_signature=~0u;ud_glo_drawn=255;
    sq_draw_begin(0x300u|((uint32_t)ud_ui_page<<4)|(ud_ui_page==UDUI_LFO?sq_page:0u)|((uint32_t)!!sq_modal<<12)|((uint32_t)sq_confirm<<13));sq_pat_t *p=sq_pat_cached(sq_p);sq_song_t *s=&sq_editor.meta;char b[40],v[24];
    /* The section, page and selected object belong to the permanent
     * bottom breadcrumb, just as in the original DRUMS editor. */
    const char *section=ud_ui_page==UDUI_SEQ?"SEQ":ud_ui_page==UDUI_EDIT?"EDIT":ud_ui_page==UDUI_REC?"REC":"LFO";
    const char *group=ud_ui_page==UDUI_REC?"SETTINGS":ud_ui_page!=UDUI_LFO?"PATTERN":sq_page==0?"ARRANGE":sq_page==1?"SETTINGS":sq_page==2?"TOOLS":"PERFORMANCE";
    cv_begin(240,27,T_BG);
    fmt_int(b,playing_bpm);str_cpy(b+str_len(b)," BPM",5);cv_text_r(237,1,&AF_S,b,T_TEXT,T_BG);
    if(sq_running)cv_text(3,1,&AF_S,sq_sync_paused?"CLOCK STOP":sq_sync_wait?"CLOCK WAIT":following&&playing_row==SQ_ROW_NONE?"COUNT-IN":sq_run_mode==1?"SONG PLAY":"PAT PLAY",T_VALUE);
    else if(ud_ui_page==UDUI_REC)cv_text(3,1,&AF_S,sq_rec_armed?"REC ARMED":"REC SETTINGS",T_VALUE);
    else if(ud_ui_page==UDUI_SEQ||ud_ui_page==UDUI_EDIT){fmt_int(b,p->len);str_cpy(b+str_len(b)," STEPS",7);cv_text(3,1,&AF_S,b,T_TEXT);}
    else{fmt_int(b,s->rows);str_cpy(b+str_len(b)," ENTRIES",9);cv_text(3,1,&AF_S,b,T_TEXT);}
    const char *hint=following?"PLAY: STOP / SELECT: PAGE":sq_notice[0]?sq_notice:ud_ui_page==UDUI_SEQ?"PRESET: PAT / ALGO: PAD / SEL: STEP":ud_ui_page==UDUI_LFO?sq_page==0?"SEL: PAGE / ALGO: ROW / OCT+ ADD":"SELECT: PAGE / PRESET: SONG":"SAVE: STORE / OCT+: CONFIRM";
    cv_text_fit(3,ud_ui_page==UDUI_REC?13:18,&AF_X,hint,T_MID,T_BG,234);
    sq_blit(0,0);
    if(ud_ui_page==UDUI_SEQ){
        uint32_t base=sq_step&16u;
        cv_begin(240,12,T_BG);
        for(uint32_t st=0;st<16;st++){uint32_t pos=base+st;fmt_int(b,pos+1);cv_text_in(22+st*13,0,13,&AF_X,b,pos==sq_step?T_VALUE:T_TEXT,T_BG);}sq_blit(0,29);
        sq_grid_draw(p,base,(now>>31)&&((now>>8)&65535u)==sq_p?(now&255u):~0u);
        sq_hit_t *h=&p->hit[sq_pad][sq_step];fmt_int(b,h->vel);sq_inline(0,"HIT",h->vel==0?"OFF":h->vel==128?"ON":b,201);
        udg_num(b,h->timing,1);str_cpy(b+str_len(b),"%",2);sq_inline(1,"TIME",b,201);
        udg_num(b,h->pitch,1);sq_inline(2,"TRN",b,201);sq_inline(3,"LAYER",h->layer==1?"A":h->layer==2?"B":"BOTH",201);
    }else if(ud_ui_page==UDUI_EDIT){sq_value(0,"LENGTH",p->len,45,78);sq_card(1,"DUPLICATE",sq_action==1?"SELECTED":"COPY",45,78);sq_card(2,"CLEAR",sq_action==2?"SELECTED":"HITS",45,78);sq_card(3,"DELETE",sq_action==3?"SELECTED":"PATTERN",45,78);}
    else if(ud_ui_page==UDUI_REC){sq_pct(0,"QUANTIZE",sq_quant,45,78);fmt_int(b,sq_recvel);sq_card(1,"VELOCITY",sq_recvel?b:"INPUT",45,78);sq_card(2,"REC MODE",sq_recmode?"REPLACE":"OVERDUB",45,78);sq_card(3,"LAYER",sq_reclayer==1?"A":sq_reclayer==2?"B":"BOTH",45,78);}
    else if(sq_page==0){
        /* Same 10px single-line cards as SEQ; ten 16px list rows.
         * Draw in two bands to stay within the shared LCD canvas. */
        uint32_t focus=following?(playing_row<s->rows?playing_row:0):sq_row;
        uint32_t first=focus>=10?focus-9:0;
        cv_begin(240,12,T_BG);cv_text(4,0,&AF_X,"POS   PATTERN",T_MID);cv_text(170,0,&AF_X,"REP   BPM",T_MID);sq_blit(0,29);
        for(uint32_t band=0;band<2;band++){
            cv_begin(240,80,T_BG);
            for(uint32_t k=0;k<5;k++){
                uint32_t j=first+band*5+k;if(j>s->rows)break;uint32_t y=k*16;
                uint32_t selected=following?j==playing_row:j==sq_row;
                uint16_t bg=selected?T_VALUE:j&1?RGB(23,23,23):RGB(36,36,36),ink=selected?T_INK:T_TEXT;
                cv_rect(0,y,240,15,bg);fmt_int(b,j+1);cv_text(3,y+CAP_IN(S,15),&AF_S,b,ink);
                if(j==s->rows){cv_text(35,y+CAP_IN(S,15),&AF_S,"+ ADD PATTERN",ink);continue;}
                sqob_row_t row;if(sq_editor_row(j,&row)){cv_text(35,y+CAP_IN(S,15),&AF_S,"READ ERROR",ink);continue;}sqob_row_t *r=&row;sq_live_label(b,r->pattern);cv_text_fit(35,y+CAP_IN(S,15),&AF_S,b,ink,bg,130);
                fmt_int(b,r->repeat);cv_text(172,y+CAP_IN(S,15),&AF_S,b,ink);fmt_int(b,r->bpm);cv_text(209,y+CAP_IN(S,15),&AF_S,r->bpm?b:"DEF",ink);
            }sq_blit(0,41+band*80);
        }
        sqob_row_t row;uint32_t pos=following?playing_row:sq_row;sqob_row_t *r=pos<s->rows&&!sq_editor_row(pos,&row)?&row:0;
        if(following&&!r)str_cpy(b,"--",3);else fmt_int(b,r?r->pattern:sq_p+1);sq_inline(0,"PATTERN",b,201);
        fmt_int(b,r?r->repeat:1);sq_inline(1,"REPEAT",b,201);
        if(r&&r->bpm)fmt_int(b,r->bpm);else str_cpy(b,"DEFAULT",8);sq_inline(2,"BPM",b,201);
        if(following&&!r)str_cpy(b,"--",3);else fmt_int(b,(following?playing_row:sq_row)+1);sq_inline(3,"MOVE",b,201);
    }else if(sq_page==1){sq_value(0,"DEFAULT BPM",s->bpm,45,78);fmt_int(b,s->kit);if(ud_ui_kit_used[s->kit-1]){str_cpy(b+str_len(b)," ",2);str_cpy(b+str_len(b),ud_ui_kit_names[s->kit-1],17);}sq_card(1,"USER KIT",b,45,78);fmt_int(b,s->repeat);sq_card(2,"SONG REPEAT",s->repeat==128?"LOOP":b,45,78);sq_pct(3,"SONG LEVEL",s->level,45,78);}
    else if(sq_page==2){sq_card(0,"DUPLICATE",sq_action==1?"SELECTED":"COPY SONG",45,78);sq_card(1,"CLEAR",sq_action==2?"SELECTED":"ARRANGEMENT",45,78);sq_card(2,"DELETE",sq_action==3?"SELECTED":"SONG",45,78);}
    else {sq_value(0,"TRANSPOSE",s->trn,45,78);sq_value(1,"COUNT-IN REPS",s->count,45,78);if(s->countpat)sq_live_label(v,s->countpat);else str_cpy(v,"OFF",4);sq_card(2,"COUNT-IN PATTERN",v,45,78);sq_pct(3,"RANDOM",s->random,45,78);}
    cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,section,T_INK,T_VALUE);
    uint32_t gw=ud_ui_page==UDUI_LFO&&sq_page==3?88:65;
    cv_rect(48,1,gw,16,RGB(58,58,58));cv_text_in(50,1,gw-4,&AF_S,group,T_TEXT,RGB(58,58,58));
    if(ud_ui_page!=UDUI_REC){
        uint32_t ref=(ud_ui_page==UDUI_LFO?sq_s:sq_p)+1;
        sq_format_ref(b,ref);uint32_t n=str_len(b);b[n++]=' ';str_cpy(b+n,ud_ui_page==UDUI_LFO?s->name:p->name,17);
        uint32_t x=52+gw;cv_text_fit(x,CAP_IN(X,18),&AF_X,b,T_VALUE,T_BG,207-x);
    }
    if(ud_ui_page==UDUI_LFO){fmt_int(v,sq_page+1);str_cpy(v+str_len(v),"/4",3);}else if(ud_ui_page==UDUI_SEQ&&p->len>16u)str_cpy(v,sq_step>=16u?"2/2":"1/2",4);else str_cpy(v,ud_ui_page==UDUI_EDIT?"1/2":"1/1",4);
    cv_text_r(237,1,&AF_S,v,T_VALUE,T_BG);sq_blit(0,222);
    if(sq_modal){
        uint16_t bg=RGB(25,25,25);cv_begin(232,112,bg);cv_rect(0,0,232,2,T_VALUE);
        cv_text_in(0,7,232,&AF_M,sq_modal==1?"SAVE PATTERN":"SAVE SONG",T_VALUE,bg);
        for(uint32_t j=0;j<16;j++){char c[2]={sq_name[j]?sq_name[j]:' ',0};uint16_t cb=j==sq_pos?T_VALUE:RGB(45,45,45);cv_rect(4+j*14,27,13,22,cb);cv_text_in(4+j*14,30,13,&AF_S,c,j==sq_pos?T_INK:T_TEXT,cb);}
        cv_text(8,55,&AF_X,"K2 MODE",T_MID);
        cv_text_in(69,52,155,&AF_S,sq_save_mode==SQ_SAVE_NEW?"NEW":sq_save_mode==SQ_SAVE_COPY?"SAVE AS NEW":"OVERWRITE",T_VALUE,bg);
        str_cpy(b,"DEST: ",sizeof b);if(sq_save_dest==SQ_NO_PAT)str_cpy(b+6,"NONE",5);else sq_format_ref(b+6,sq_save_dest+1u);
        cv_text_in(0,71,232,&AF_S,b,T_TEXT,bg);
        cv_text_in(0,94,232,&AF_X,sq_notice[0]?sq_notice:"OCT+ SAVE / OCT- CANCEL",T_TEXT,bg);cv_blit(4,64);
    }
    if(sq_confirm==7){
        uint16_t bg=RGB(25,25,25);cv_begin(232,100,bg);cv_rect(0,0,232,2,T_VALUE);
        cv_text_in(0,8,232,&AF_M,"UNSAVED SONG",T_VALUE,bg);
        str_cpy(b,sq_leave_new?"NEW SONG ":"OPEN SONG ",sizeof b);sq_format_ref(b+str_len(b),sq_leave_dest+1u);cv_text_in(0,31,232,&AF_S,b,T_TEXT,bg);
        cv_text(8,55,&AF_X,"K2",T_MID);cv_text_in(38,49,184,&AF_M,sq_leave_choice==0?"SAVE":sq_leave_choice==1?"DISCARD":"CANCEL",T_VALUE,bg);
        cv_text_in(0,79,232,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,bg);cv_blit(4,70);
    }else if(sq_confirm){cv_begin(220,74,RGB(25,25,25));cv_rect(0,0,220,2,T_VALUE);cv_text_in(0,10,220,&AF_M,sq_confirm==6?"CLEAR FOR RECORD?":sq_confirm==1?"CLEAR HITS?":sq_confirm==2?"DELETE PATTERN?":sq_confirm==3?"CLEAR SONG?":sq_confirm==4?"DELETE SONG?":"REMOVE ENTRY?",T_VALUE,RGB(25,25,25));if(sq_confirm<=2){fmt_int(b,sq_refs(sq_p));str_cpy(b+str_len(b)," REFERENCES",12);cv_text_in(0,31,220,&AF_S,b,T_TEXT,RGB(25,25,25));}cv_text_in(0,53,220,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,RGB(25,25,25));cv_blit(10,81);}
    ui.force=0;return 1;
}
