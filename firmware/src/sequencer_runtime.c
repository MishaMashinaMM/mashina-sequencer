/* SPDX-License-Identifier: GPL-3.0-only
 * Audio reads pinned decoded patterns. Foreground resolves the streamed
 * song editor and prefetches the next pattern before the boundary.
 */
#define SQ_ID_LIMIT 65535u
#define SQ_NO_PAT 65535u
#define SQ_CACHE_MAIN 7u
#define SQ_CACHE_POOL 11u
#define SQ_CACHE_N (SQ_CACHE_MAIN+SQ_CACHE_POOL)
#define SQ_ROW_NONE 65535u
#define SQST_FREESTANDING 1
#include "sequencer_song_edit.h"
static sqst_t sq_store;
static uint16_t sq_store_index[SQST_INDEX_CAP];
static uint8_t sq_code_buf[SQ_CODE_MAX] __attribute__((section(".pool"),aligned(4)));
typedef sqob_song_t sq_song_t;
static sq_pat_t sq_cache_main[SQ_CACHE_MAIN];
static sq_pat_t sq_cache_pool[SQ_CACHE_POOL] __attribute__((section(".pool"),aligned(4)));
static volatile uint16_t sq_cache_id[SQ_CACHE_N];
static volatile uint8_t sq_cache_flags[SQ_CACHE_N];
static uint32_t sq_cache_age[SQ_CACHE_N],sq_cache_clock;
enum {SQ_CACHE_VALID=1,SQ_CACHE_DIRTY=2};
static uint8_t sq_cache_live_pin,sq_prefetch_miss;
static uint16_t sq_p;
static sqse_t sq_editor __attribute__((section(".pool"),aligned(4)));
static uint16_t sq_s,sq_row;
static uint8_t sq_init_done,sq_pad,sq_step,sq_page,sq_action,sq_confirm,sq_modal,sq_pos,sq_rec_armed;
static uint8_t sq_quant,sq_recvel,sq_recmode,sq_reclayer;

static volatile uint8_t sq_running,sq_mode,sq_run_mode,sq_play_step;
static volatile uint16_t sq_play_pattern,sq_pending_pattern;
static uint16_t sq_play_bpm=120;
/* Each bank maps keys to stable one-based pattern IDs; controls are global. */
static const uint8_t sq_white[16]={0,2,4,6,7,9,11,12,14,16,18,19,21,23,24,26};
static uint16_t sq_live_pat[16];
static uint8_t sq_live_ch[16],sq_live_note[16];
static volatile uint8_t sq_live_on,sq_live_stop,sq_live_key=255,sq_live_queued=255;
static volatile uint8_t sq_live_bank,sq_live_key_bank,sq_live_queue_bank,sq_live_loading;
static volatile uint16_t sq_live_queue_pat;
static uint8_t sq_live_dirty;
static const uint16_t *sq_live_preload;
static volatile uint32_t sq_live_reps;
static uint16_t sq_live_bpm=120;
static uint8_t sq_live_level=100;
static int8_t sq_live_trn;
static uint8_t sq_live_page,sq_live_pick;
static void sq_live_defaults(void){for(uint32_t k=0;k<16;k++){sq_live_ch[k]=16;sq_live_note[k]=36+k;}}
static int sq_live_assigned(void){for(uint32_t k=0;k<16;k++)if(sq_live_pat[k])return 1;return 0;}
static sq_song_t sq_active_song;
static uint16_t sq_run_row;
static uint8_t sq_run_rep,sq_run_pass,sq_count_left,sq_play_repeat;
static uint16_t sq_initial_pat;
/* Actual arrangement entry, separate from logical progress during random play. */
static uint16_t sq_run_song,sq_play_row=SQ_ROW_NONE,sq_next_play_row=SQ_ROW_NONE;
static volatile uint16_t sq_next_pat;
static uint16_t sq_next_row;
static uint8_t sq_next_rep,sq_next_pass,sq_next_count,sq_next_repeat;
static volatile uint8_t sq_next_ready,sq_next_need_row,sq_next_random;
static volatile uint32_t sq_next_epoch,sq_next_seed;
static sqob_row_t sq_start_first;
static uint16_t sq_alt_row,sq_alt_pattern;
static volatile uint8_t sq_next_valid;
static uint16_t sq_next_bpm;
static uint32_t sq_rng=0x1234567u,sq_elapsed,sq_step_frames,sq_duration;
static uint16_t sq_fired[SQ_STEPS],sq_next_fired;
static uint32_t sq_hits_played;
#include "sequencer_cache.h"
static uint32_t sq_rand(void){sq_rng^=sq_rng<<13;sq_rng^=sq_rng>>17;sq_rng^=sq_rng<<5;return sq_rng;}
static uint32_t sq_frames(uint32_t bpm){return (FS*15u+bpm/2u)/bpm;}
static void sq_stop(void){sq_running=0;sq_cache_live_pin=0;if(sq_run_mode==2){sq_live_on=sq_live_stop=0;sq_live_key=sq_live_queued=255;sq_live_queue_pat=0;}}
static void sq_choose_next(void){
    sq_next_epoch++;sq_next_ready=1;sq_next_need_row=sq_next_random=0;
    sq_next_valid=1;sq_next_play_row=sq_play_row;sq_next_count=sq_count_left;
    sq_next_row=sq_run_row;sq_next_rep=sq_run_rep;sq_next_pass=sq_run_pass;sq_next_repeat=sq_play_repeat;
    if(sq_run_mode==2){sq_next_valid=!sq_live_stop;sq_next_pat=sq_live_queued<16?sq_live_queue_pat:sq_play_pattern;sq_next_bpm=sq_live_bpm;return;}
    if(!sq_run_mode){sq_next_pat=sq_pending_pattern;sq_next_bpm=sq_play_bpm;return;}
    const sq_song_t *s=&sq_active_song;
    if(sq_count_left){
        sq_next_count--;
        if(sq_next_count){sq_next_pat=s->countpat-1u;sq_next_bpm=s->bpm;return;}
        sq_next_row=0;sq_next_rep=0;
    }else{
        if(!s->random&&sq_run_rep+1u<sq_play_repeat){sq_next_rep++;sq_next_pat=sq_play_pattern;sq_next_bpm=sq_play_bpm;return;}
        sq_next_rep=0;sq_next_row++;
        if(sq_next_row>=s->rows){sq_next_row=0;sq_next_pass++;if(s->repeat!=128&&sq_next_pass>=s->repeat){sq_next_valid=0;return;}}
    }
    sq_next_play_row=sq_next_row;
    if(sq_next_row&&s->random&&sq_rand()%100u<s->random){sq_next_random=1;sq_next_seed=sq_rand();}
    sq_next_ready=0;sq_next_need_row=1;
}
static void sq_prepare(void){sq_step_frames=sq_frames(sq_play_bpm);sq_duration=sq_step_frames*sq_pat_cached(sq_play_pattern)->len;memset(sq_fired,0,sizeof sq_fired);sq_next_fired=0;sq_choose_next();}
static void sq_position_start(uint32_t pat){
    sq_play_row=SQ_ROW_NONE;sq_run_row=sq_run_rep=sq_run_pass=sq_play_step=0;sq_elapsed=0;sq_count_left=0;sq_play_repeat=1;
    sq_initial_pat=pat;sq_play_pattern=sq_pending_pattern=pat;sq_play_bpm=sq_active_song.bpm;
    if(sq_run_mode==1){
        if(sq_active_song.countpat){sq_count_left=sq_active_song.count;sq_play_pattern=sq_active_song.countpat-1u;}
        else {sq_play_row=0;sq_play_pattern=sq_start_first.pattern-1u;sq_play_repeat=sq_start_first.repeat;sq_play_bpm=sq_start_first.bpm?sq_start_first.bpm:sq_active_song.bpm;}
    }
}
static void sq_start(uint32_t mode,uint32_t pat,uint32_t songid){
    sq_prefetch_miss=0;sq_run_mode=mode;sq_run_song=songid;if(mode)sq_rec_armed=0;
    sq_active_song=sq_editor.meta;sq_hits_played=0;
    if(mode&&!sq_active_song.rows)return;
    sq_position_start(pat);
    if(!mode&&sq_rec_armed&&sq_recmode){sq_pat_t *p=sq_pat_cached(pat);if(!p)return;memset(p->hit,0,sizeof p->hit);sq_cache_mark(pat);}
    if(!sq_pat_cached(sq_play_pattern))return;
    sq_prepare();sq_running=1;
}
static void sq_live_trigger(uint32_t key){
    if(!sq_live_on||sq_live_stop||sq_live_loading||key>=16||!sq_live_pat[key])return;
    uint32_t pat=sq_live_pat[key]-1;
    if(!sq_pat_cached(pat))return;
    if(!sq_running){sq_run_mode=2;sq_rec_armed=0;sq_run_row=sq_run_rep=sq_run_pass=sq_count_left=sq_play_step=0;
        sq_elapsed=sq_hits_played=0;sq_play_pattern=pat;sq_play_bpm=sq_live_bpm;
        sq_live_key=key;sq_live_key_bank=sq_live_bank;sq_live_queued=255;sq_live_reps=1;sq_prepare();sq_running=1;
    }else if(sq_run_mode==2){
        sq_live_queued=key==sq_live_key&&sq_live_bank==sq_live_key_bank?255:key;
        sq_live_queue_bank=sq_live_bank;sq_live_queue_pat=pat;sq_choose_next();
    }
}
static void sq_live_request_stop(void){
    if(!sq_live_on)return;
    if(!sq_running){sq_cache_live_pin=0;sq_live_on=sq_live_stop=0;sq_live_key=sq_live_queued=255;sq_live_queue_pat=0;return;}
    sq_live_stop=1;sq_live_queued=255;sq_choose_next();
}
static int sq_live_midi(uint32_t note,uint32_t channel){
    if(!sq_live_on)return 0;
    for(uint32_t k=0;k<16;k++)if(sq_live_pat[k]&&sq_live_ch[k]==channel+1&&sq_live_note[k]==note){sq_live_trigger(k);return 1;}
    return 0;
}
static void sq_restart(void){
    sq_position_start(sq_initial_pat);
    if(!sq_pat_cached(sq_play_pattern)){sq_stop();return;}sq_prepare();sq_running=1;
}
static void sq_fire(const sq_hit_t *h,uint32_t pad){
    if(!h->vel)return;uint32_t vel=h->vel==128?100:h->vel;
    uint32_t mask=h->layer?h->layer:3;int32_t trn=h->pitch+(sq_run_mode==2?sq_live_trn:sq_run_mode==1?sq_active_song.trn:0);
    sq_hits_played+=ud_seq_hit(&ud_device,pad,vel,mask,trn,sq_run_mode==2?sq_live_level:sq_run_mode==1?sq_active_song.level:100);
}
static void sq_scan(uint32_t pat,uint32_t step,int32_t phase,uint32_t frames,uint16_t *fired,int early){
    const sq_pat_t *p=sq_pat_cached(pat);if(!p)return;for(uint32_t pad=0;pad<16;pad++){
        uint16_t bit=1u<<pad;if(*fired&bit)continue;const sq_hit_t *h=&p->hit[pad][step];if(!h->vel)continue;
        if(early&&h->timing>=0)continue;
        int32_t due=(int32_t)frames*h->timing/100;
        if(phase>=due){*fired|=bit;sq_fire(h,pad);}
    }
}
static void sq_advance(void){
    if(!sq_running)return;
    if(ud_smp_flash_busy){sq_stop();return;}
    while(sq_elapsed>=sq_duration){
        if(sq_run_mode==2)sq_choose_next();
        if(!sq_next_valid){sq_stop();return;}if(!sq_next_ready||!sq_pat_cached(sq_next_pat)){sq_prefetch_miss=1;sq_stop();return;}sq_elapsed-=sq_duration;
        if(sq_run_mode==2){
            if(sq_next_pat!=sq_play_pattern)sq_live_reps=1;
            else if(sq_live_reps<999999u)sq_live_reps++;
            if(sq_live_queued<16){sq_live_key=sq_live_queued;sq_live_key_bank=sq_live_queue_bank;sq_live_queued=255;}
        }
        sq_play_row=sq_next_play_row;sq_play_repeat=sq_next_repeat;sq_play_pattern=sq_next_pat;sq_play_bpm=sq_next_bpm;sq_run_row=sq_next_row;sq_run_rep=sq_next_rep;sq_run_pass=sq_next_pass;sq_count_left=sq_next_count;
        uint16_t early=sq_next_fired;sq_prepare();sq_fired[0]=early;
    }
}
static void sq_block(uint32_t n){
    if(!sq_running)return;
    if(!sq_run_mode&&sq_pending_pattern!=sq_next_pat&&!sq_next_fired)sq_choose_next();
    uint32_t step=sq_elapsed/sq_step_frames;sq_play_step=step;int32_t phase=(int32_t)(sq_elapsed-step*sq_step_frames);
    sq_scan(sq_play_pattern,step,phase,sq_step_frames,&sq_fired[step],0);
    if(step+1<sq_pat_cached(sq_play_pattern)->len)sq_scan(sq_play_pattern,step+1,phase-(int32_t)sq_step_frames,sq_step_frames,&sq_fired[step+1],1);
    /* A live launch can change until the boundary, including STOP.
     * Never pre-trigger a different live pattern's first step. Negative
     * step-1 hits are clamped to that boundary; internal offsets remain. */
    if(sq_next_valid&&sq_next_ready&&sq_run_mode!=2){uint32_t next_frames=sq_frames(sq_next_bpm);int32_t next_phase=(int32_t)sq_elapsed-(int32_t)sq_duration;
        if(next_phase>=-(int32_t)(next_frames/2u))sq_scan(sq_next_pat,0,next_phase,next_frames,&sq_next_fired,1);}
    sq_elapsed+=n;
}
static void sq_record_pad(uint32_t pad,uint32_t vel){
    if(!sq_running||sq_run_mode||!sq_rec_armed||pad>=16)return;
    sq_pat_t *p=sq_pat_cached(sq_play_pattern);if(!p)return;uint32_t nearest=(sq_elapsed+sq_step_frames/2u)/sq_step_frames;int32_t delta=(int32_t)sq_elapsed-(int32_t)(nearest*sq_step_frames);
    int32_t timing=clamp(delta*100/(int32_t)sq_step_frames,-50,50)*(100-(int32_t)sq_quant)/100;uint32_t early=nearest>=p->len;if(early&&sq_next_valid){p=sq_pat_cached(sq_next_pat);if(!p)return;}uint32_t step=early?0:nearest;
    p->hit[pad][step]=(sq_hit_t){sq_recvel?sq_recvel:vel,timing,0,sq_reclayer};sq_cache_mark(early&&sq_next_valid?sq_next_pat:sq_play_pattern);if(early)sq_next_fired|=1u<<pad;else sq_fired[step]|=1u<<pad;
}
static void sq_record_note(uint32_t note,uint32_t vel,uint32_t channel){
    if(!sq_running||sq_run_mode||!sq_rec_armed)return;
    uint32_t rx=ud_effective_rx(&ud_device,0);if(rx&&rx!=channel+1u)return;
    sq_pat_t *p=sq_pat_cached(sq_play_pattern);if(!p)return;uint32_t nearest=(sq_elapsed+sq_step_frames/2u)/sq_step_frames;
    int32_t delta=(int32_t)sq_elapsed-(int32_t)(nearest*sq_step_frames);
    int32_t timing=clamp(delta*100/(int32_t)sq_step_frames,-50,50)*(100-(int32_t)sq_quant)/100;
    uint32_t early=nearest>=p->len;if(early&&sq_next_valid){p=sq_pat_cached(sq_next_pat);if(!p)return;}uint32_t step=nearest>=sq_duration/sq_step_frames?0:nearest;const ud_kit_t *kit=ud_track_kit(&ud_device,0);
    for(uint32_t pad=0;pad<16;pad++)if(kit->pad[pad].enabled&&kit->pad[pad].note==note&&(!kit->pad[pad].channel||kit->pad[pad].channel==channel+1)){
        p->hit[pad][step]=(sq_hit_t){sq_recvel?sq_recvel:vel,timing,0,sq_reclayer};sq_cache_mark(early&&sq_next_valid?sq_next_pat:sq_play_pattern);
        if(nearest<sq_duration/sq_step_frames)sq_fired[step]|=1u<<pad;else sq_next_fired|=1u<<pad;
    }
}
