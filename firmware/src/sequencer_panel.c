/* SPDX-License-Identifier: GPL-3.0-only
 * First on-device UI iteration. RAM scratch objects only; no flash writes.
 * The temporary object counts are NOT the final on-flash limits.
 * Pattern/song audition uses the RAM runtime; permanent storage is pending.
 */
static uint32_t sq_rec_press,sq_play_press;
static uint8_t sq_play_long;
static char sq_name[17],sq_notice[40];
static int udl_recall(uint32_t slot);
static void sq_msg(const char *s){str_cpy(sq_notice,s,sizeof sq_notice);ud_ui_dirty=1;}
static void sq_newpat(uint32_t p){memset(&sq_pat[p],0,sizeof sq_pat[p]);sq_pat[p].used=1;sq_pat[p].len=16;str_cpy(sq_pat[p].name,"PATTERN",17);}
static void sq_newsong(uint32_t s){memset(&sq_song[s],0,sizeof sq_song[s]);sq_song[s].used=1;sq_song[s].repeat=1;sq_song[s].level=100;sq_song[s].bpm=120;sq_song[s].count=1;sq_song[s].kit=1;str_cpy(sq_song[s].name,"SONG",17);}
static void sq_init(void){if(sq_init_done)return;sq_init_done=1;sq_newpat(0);sq_newsong(0);}
static uint32_t sq_refs(uint32_t p){uint32_t n=0;for(uint32_t s=0;s<SQ_SN;s++)if(sq_song[s].used){if(sq_song[s].countpat==p+1)n++;for(uint32_t j=0;j<sq_song[s].n;j++)if(sq_song[s].row[j].pat==p)n++;}return n;}
static void sq_open_name(uint32_t mode){sq_modal=mode;sq_pos=0;const char *name=mode==1?sq_pat[sq_p].name:sq_song[sq_s].name;memset(sq_name,' ',16);sq_name[16]=0;memcpy(sq_name,name,str_len(name));ud_speed_reset();ud_ui_dirty=1;}
static void sq_play_toggle(uint32_t restart){
    if(sq_running&&!restart){uint32_t irq=irq_save();sq_stop();irq_restore(irq);sq_msg("STOPPED");return;}
    if(sq_running&&restart){uint32_t irq=irq_save();sq_restart();irq_restore(irq);sq_msg("RESTARTED");return;}
    if(sq_mode&&(!sq_song[sq_s].n||udl_recall(sq_song[sq_s].kit-1))){sq_msg("SONG NEEDS PATTERN / KIT");return;}
    if(!sq_mode&&sq_rec_armed&&sq_recmode){ud_ui_page=UDUI_REC;sq_confirm=6;ud_ui_dirty=1;return;}
    uint32_t irq=irq_save();sq_start(sq_mode,sq_p,sq_s);irq_restore(irq);sq_msg("PLAYING (RAM)");
}
static int sq_is_page(void){return ud_ui_page==UDUI_SEQ||ud_ui_page==UDUI_EDIT||ud_ui_page==UDUI_LFO||ud_ui_page==UDUI_REC;}
static int sq_turn(uint32_t role,int32_t range,uint32_t id){return ud_speed(role,panel_enc(role),range,(31u<<16)|id);}
static int sq_panel_input(uint32_t pressed){
#define SB(b) (pressed&(1u<<panel.btn[b]))
    sq_init();
    if(SB(B_SEQ)||SB(B_EDIT)||SB(B_LFO)){
        if(!sq_running)sq_mode=SB(B_LFO)?1:0;
        ud_ui_page=SB(B_SEQ)?UDUI_SEQ:SB(B_EDIT)?UDUI_EDIT:UDUI_LFO;
        sq_modal=sq_confirm=sq_action=0;sq_notice[0]=0;ud_ui_dirty=ui.force=1;
    }else if(SB(B_SCL)||SB(B_ENV)||SB(B_FX)||SB(B_ARP)){sq_modal=sq_confirm=0;return 0;}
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
    if(SB(B_SAVE)&&ud_ui_page!=UDUI_REC){sq_open_name(ud_ui_page==UDUI_LFO?2:1);return 1;}
    if(sq_modal){
        static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_:";
        int32_t d=panel_enc(EN_SELECT);if(d){sq_pos=clamp((int32_t)sq_pos+d,0,15);ud_ui_dirty=1;}
        d=sq_turn(EN_K1,37,0x400|sq_pos);
        if(d){int32_t a=0;while(alphabet[a]&&alphabet[a]!=sq_name[sq_pos])a++;if(!alphabet[a])a=0;int32_t n=sizeof alphabet-1;a=(a+d%n+n)%n;sq_name[sq_pos]=alphabet[a];}
        if(SB(B_OCTUP)){uint32_t n=16;while(n&&sq_name[n-1]==' ')n--;if(n){char *dest=sq_modal==1?sq_pat[sq_p].name:sq_song[sq_s].name;memset(dest,0,17);memcpy(dest,sq_name,n);sq_modal=0;sq_msg("RENAMED IN RAM");}}
        if(SB(B_OCTDN))sq_modal=0;
        if(d||pressed)ud_ui_dirty=1;return 1;
    }
    if(sq_confirm){
        if(sq_running){sq_confirm=0;sq_msg("STOP TO CHANGE STRUCTURE");return 1;}
        if(SB(B_OCTDN)){sq_confirm=0;ud_ui_dirty=1;}
        else if(SB(B_OCTUP)){
            if(sq_confirm==1){memset(sq_pat[sq_p].hit,0,sizeof sq_pat[sq_p].hit);sq_msg("PATTERN CLEARED");}
            if(sq_confirm==2){if(sq_refs(sq_p))sq_msg("PATTERN REFERENCED");else{sq_pat[sq_p].used=0;for(uint32_t j=0;j<SQ_PN;j++)if(sq_pat[j].used){sq_p=j;break;}if(!sq_pat[sq_p].used)sq_newpat(sq_p);}}
            if(sq_confirm==3){sq_song[sq_s].n=0;sq_row=0;sq_msg("SONG CLEARED");}
            if(sq_confirm==4){sq_song[sq_s].used=0;for(uint32_t j=0;j<SQ_SN;j++)if(sq_song[j].used){sq_s=j;break;}if(!sq_song[sq_s].used)sq_newsong(sq_s);sq_row=0;}
            if(sq_confirm==6){uint32_t irq=irq_save();sq_start(0,sq_p,sq_s);irq_restore(irq);sq_msg("REPLACE RECORDING");}
            if(sq_confirm==5){sq_song_t *s=&sq_song[sq_s];if(sq_row<s->n){for(uint32_t j=sq_row;j+1<s->n;j++)s->row[j]=s->row[j+1];s->n--;}}
            sq_confirm=0;sq_action=0;ud_ui_dirty=1;
        }return 1;
    }
    int32_t d=sq_turn(EN_PRESET,127,1);
    if(d&&ud_ui_page!=UDUI_REC){
        uint32_t max=ud_ui_page==UDUI_LFO?SQ_SN:SQ_PN;uint8_t *sel=ud_ui_page==UDUI_LFO?&sq_s:&sq_p;
        *sel=clamp((int32_t)*sel+d,0,max-1);if(ud_ui_page==UDUI_LFO){if(!sq_song[*sel].used)sq_newsong(*sel);sq_row=0;if(!sq_running)udl_recall(sq_song[*sel].kit-1);}else if(!sq_pat[*sel].used)sq_newpat(*sel);
        if(ud_ui_page!=UDUI_LFO&&sq_running&&!sq_run_mode)sq_pending_pattern=sq_p;
        sq_action=0;ud_ui_dirty=1;
    }
    sq_pat_t *p=&sq_pat[sq_p];sq_song_t *s=&sq_song[sq_s];
    int32_t a=panel_enc(EN_ALGO),b=panel_enc(EN_SELECT);
    if(ud_ui_page==UDUI_SEQ){sq_pad=clamp((int32_t)sq_pad+a,0,15);sq_step=clamp((int32_t)sq_step+b,0,15);}
    if(ud_ui_page==UDUI_LFO){sq_page=clamp((int32_t)sq_page+a,0,3);sq_row=clamp((int32_t)sq_row+b,0,s->n);if(a)sq_action=0;}
    if(a||b)ud_ui_dirty=1;
    for(uint32_t k=0;k<4;k++){
        int32_t range=127;
        if(ud_ui_page==UDUI_REC&&k>=2)range=0;
        if(ud_ui_page==UDUI_LFO&&sq_page==2)range=0;
        if(ud_ui_page==UDUI_SEQ&&k==3)range=0;
        if(ud_ui_page==UDUI_EDIT)range=k==0?15:0;
        d=sq_turn(EN_K1+k,range,(ud_ui_page<<10)|(sq_page<<8)|(sq_pad<<4)|sq_step);
        if(!d)continue;ud_ui_dirty=1;sq_notice[0]=0;
        if(ud_ui_page==UDUI_SEQ){uint32_t irq=irq_save();sq_hit_t *h=&p->hit[sq_pad][sq_step];
            if(k==0){int32_t v=h->vel==128?0:h->vel==0?1:h->vel+1;int32_t next=(v+d%129+129)%129;
                if(d>0){if(v==0)next=1;else if(v==1)next=2;else if(v+d>=129)next=0;}else if(d<0){if(v==0)next=128;else if(v==1)next=0;else if(v+d<=1)next=1;}
                h->vel=next==0?128:next==1?0:next-1;if(!h->vel)memset(h,0,sizeof *h);}
            else if(h->vel&&k==1)h->timing=clamp((int32_t)h->timing+d,-50,50);
            else if(h->vel&&k==2)h->pitch=clamp((int32_t)h->pitch+d,-24,24);
            else if(h->vel&&k==3)h->layer=clamp((int32_t)h->layer+d,0,2);
            irq_restore(irq);
        }else if(ud_ui_page==UDUI_EDIT){if(sq_running){sq_msg("STOP TO CHANGE STRUCTURE");continue;}if(!k)p->len=clamp((int32_t)p->len+d,1,16);else sq_action=k;}
        else if(ud_ui_page==UDUI_REC){if(!k)sq_quant=clamp((int32_t)sq_quant+d,0,100);else if(k==1)sq_recvel=clamp((int32_t)sq_recvel+d,0,127);else if(k==2)sq_recmode=clamp((int32_t)sq_recmode+d,0,1);else sq_reclayer=clamp((int32_t)sq_reclayer+d,0,2);}
        else if(sq_page==0&&sq_row<s->n){if(sq_running){sq_msg("STOP TO CHANGE ARRANGEMENT");continue;}sq_row_t *row=&s->row[sq_row];if(!k){int32_t n=clamp((int32_t)row->pat+d,0,SQ_PN-1);if(sq_pat[n].used)row->pat=n;}else if(k==1)row->rep=clamp((int32_t)row->rep+d,1,127);else if(k==2){int32_t bpm=row->bpm?row->bpm:29;int32_t v=clamp(bpm+d,29,300);row->bpm=v==29?0:v;}else {uint32_t n=clamp((int32_t)sq_row+d,0,s->n-1);sq_row_t tmp=*row;while(sq_row<n){s->row[sq_row]=s->row[sq_row+1];sq_row++;}while(sq_row>n){s->row[sq_row]=s->row[sq_row-1];sq_row--;}s->row[n]=tmp;}}
        else if(sq_page==1){if(!k)s->bpm=clamp((int32_t)s->bpm+d,30,300);else if(k==1)s->kit=clamp((int32_t)s->kit+d,1,8);else if(k==2)s->repeat=clamp((int32_t)s->repeat+d,1,128);else s->level=clamp((int32_t)s->level+d,0,100);}
        else if(sq_page==2)sq_action=k+1;
        else if(sq_page==3){if(!k)s->trn=clamp((int32_t)s->trn+d,-36,36);else if(k==1)s->count=clamp((int32_t)s->count+d,1,8);else if(k==2){int32_t n=clamp((int32_t)s->countpat+d,0,SQ_PN);if(!n||sq_pat[n-1].used)s->countpat=n;}else s->random=clamp((int32_t)s->random+d,0,100);}
    }
    if(SB(B_OCTUP)){
        if(sq_running){sq_msg("STOP TO CHANGE STRUCTURE");return 1;}
        if(ud_ui_page==UDUI_EDIT){if(sq_action==1){uint32_t n=0;while(n<SQ_PN&&sq_pat[n].used)n++;if(n<SQ_PN){sq_pat[n]=*p;sq_p=n;sq_open_name(1);}else sq_msg("PREVIEW SLOTS FULL");}else if(sq_action==2)sq_confirm=1;else if(sq_action==3)sq_confirm=2;}
        if(ud_ui_page==UDUI_LFO&&sq_page==0){if(s->n<SQ_ROWS){for(uint32_t j=s->n;j>sq_row;j--)s->row[j]=s->row[j-1];s->row[sq_row]=(sq_row_t){sq_p,1,0};s->n++;}else sq_msg("PREVIEW ROWS FULL");}
        if(ud_ui_page==UDUI_LFO&&sq_page==2){if(sq_action==1){uint32_t n=0;while(n<SQ_SN&&sq_song[n].used)n++;if(n<SQ_SN){sq_song[n]=*s;sq_s=n;sq_open_name(2);}else sq_msg("PREVIEW SLOTS FULL");}else if(sq_action==2)sq_confirm=3;else if(sq_action==3)sq_confirm=4;}
        ud_ui_dirty=1;
    }
    if(SB(B_OCTDN)&&ud_ui_page==UDUI_LFO&&!sq_page&&sq_row<s->n){sq_confirm=5;ud_ui_dirty=1;}
    return 1;
#undef SB
}
static void sq_value(uint32_t k,const char *label,int32_t val,uint32_t y,uint32_t h){char b[20];fmt_int(b,val);sq_card(k,label,b,y,h);}
static void sq_pct(uint32_t k,const char *label,int32_t val,uint32_t y,uint32_t h){char b[20];udg_num(b,val,0);str_cpy(b+str_len(b),"%",2);sq_card(k,label,b,y,h);}
static int sq_panel_draw(void){
    if(!sq_is_page())return 0;static uint32_t last_draw_step=~0u;uint32_t now=(sq_running?(1u<<16):0u)|(sq_play_pattern<<8)|sq_play_step;if(now!=last_draw_step){last_draw_step=now;ud_ui_dirty=1;}if(!ud_ui_dirty&&!ui.force)return 1;
    sq_init();ud_ui_dirty=ui.force=0;ud_ui_edit_signature=~0u;ud_glo_drawn=255;
    lcd_fill(0,0,240,240,T_BG);sq_pat_t *p=&sq_pat[sq_p];sq_song_t *s=&sq_song[sq_s];char b[40],v[24];
    const char *title=ud_ui_page==UDUI_SEQ?"SEQ":ud_ui_page==UDUI_EDIT?"EDIT":ud_ui_page==UDUI_REC?"REC":"LFO";
    cv_begin(240,31,T_BG);cv_text(3,1,&AF_M,title,T_VALUE);if(sq_running)cv_text(55,1,&AF_X,sq_run_mode?"SONG PLAY":"PAT PLAY",T_VALUE);
    fmt_int(b,sq_running?sq_play_bpm:s->bpm);str_cpy(b+str_len(b)," BPM",5);cv_text_r(237,1,&AF_S,b,T_TEXT,T_BG);
    if(ud_ui_page!=UDUI_REC){fmt_int(b,(ud_ui_page==UDUI_LFO?sq_s:sq_p)+1);str_cpy(b+str_len(b)," ",2);str_cpy(b+str_len(b),ud_ui_page==UDUI_LFO?s->name:p->name,17);cv_text_fit(3,17,&AF_S,b,T_TEXT,T_BG,216);}
    if(ud_ui_page==UDUI_LFO){fmt_int(v,sq_page+1);str_cpy(v+str_len(v),"/4",3);cv_text_r(237,17,&AF_X,v,T_VALUE,T_BG);}
    cv_blit(0,0);
    if(ud_ui_page==UDUI_SEQ){
        cv_begin(240,124,T_BG);
        for(uint32_t st=0;st<16;st++){fmt_int(b,st+1);cv_text_in(22+st*13,0,13,&AF_X,b,st==sq_step?T_VALUE:T_TEXT,T_BG);}
        for(uint32_t pad=0;pad<16;pad++){uint32_t y=10+pad*7;fmt_int(b,pad+1);cv_text_in(1,y-1,18,&AF_X,b,pad==sq_pad?T_VALUE:T_MID,T_BG);
            for(uint32_t st=0;st<16;st++){uint16_t col=p->hit[pad][st].vel?T_VALUE:st%4==0?RGB(58,58,58):RGB(32,32,32);if(st>=p->len)col=RGB(18,18,18);
                cv_rect(22+13*st,y,11,6,col);if(sq_running&&sq_play_pattern==sq_p&&sq_play_step==st)cv_rect(22+13*st,y,1,6,T_TEXT);if(pad==sq_pad&&st==sq_step){cv_rect(22+13*st,y,11,1,T_TEXT);cv_rect(22+13*st,y+4,11,1,T_TEXT);}}
        }cv_blit(0,32);
        sq_hit_t *h=&p->hit[sq_pad][sq_step];fmt_int(b,h->vel);sq_card(0,"HIT / VEL",h->vel==0?"OFF":h->vel==128?"ON":b,156,30);
        sq_pct(1,"TIMING",h->timing,156,30);sq_value(2,"TRANSPOSE",h->pitch,156,30);sq_card(3,"LAYER",h->layer==1?"A":h->layer==2?"B":"BOTH",156,30);
    }else if(ud_ui_page==UDUI_EDIT){sq_value(0,"LENGTH",p->len,45,78);sq_card(1,"DUPLICATE",sq_action==1?"SELECTED":"COPY",45,78);sq_card(2,"CLEAR",sq_action==2?"SELECTED":"HITS",45,78);sq_card(3,"DELETE",sq_action==3?"SELECTED":"PATTERN",45,78);}
    else if(ud_ui_page==UDUI_REC){sq_pct(0,"QUANTIZE",sq_quant,45,78);fmt_int(b,sq_recvel);sq_card(1,"VELOCITY",sq_recvel?b:"INPUT",45,78);sq_card(2,"REC MODE",sq_recmode?"REPLACE":"OVERDUB",45,78);sq_card(3,"LAYER",sq_reclayer==1?"A":sq_reclayer==2?"B":"BOTH",45,78);}
    else if(sq_page==0){
        uint32_t first=sq_row>=5?sq_row-4:0;cv_begin(240,108,T_BG);cv_text(4,0,&AF_X,"POS   PATTERN",T_MID);cv_text(170,0,&AF_X,"REP   BPM",T_MID);
        for(uint32_t k=0;k<5;k++){uint32_t j=first+k;if(j>s->n)break;uint32_t y=12+k*19;uint16_t bg=j==sq_row?T_VALUE:k&1?RGB(23,23,23):RGB(36,36,36);uint16_t ink=j==sq_row?T_INK:T_TEXT;cv_rect(0,y,240,18,bg);fmt_int(b,j+1);cv_text(3,y+2,&AF_S,b,ink);if(j==s->n){cv_text(35,y+2,&AF_S,"+ ADD PATTERN",ink);continue;}sq_row_t *r=&s->row[j];fmt_int(b,r->pat+1);str_cpy(b+str_len(b)," ",2);str_cpy(b+str_len(b),sq_pat[r->pat].name,17);cv_text_fit(35,y+2,&AF_S,b,ink,bg,130);fmt_int(b,r->rep);cv_text(172,y+2,&AF_S,b,ink);fmt_int(b,r->bpm);cv_text(209,y+2,&AF_S,r->bpm?b:"DEF",ink);}
        cv_blit(0,32);sq_row_t *r=&s->row[sq_row<s->n?sq_row:0];sq_value(0,"PATTERN",r->pat+1,156,30);sq_value(1,"REPEAT",r->rep,156,30);fmt_int(b,r->bpm);sq_card(2,"BPM",r->bpm?b:"DEFAULT",156,30);sq_value(3,"MOVE",sq_row+1,156,30);
    }else if(sq_page==1){sq_value(0,"DEFAULT BPM",s->bpm,45,78);fmt_int(b,s->kit);if(ud_ui_kit_used[s->kit-1]){str_cpy(b+str_len(b)," ",2);str_cpy(b+str_len(b),ud_ui_kit_names[s->kit-1],17);}sq_card(1,"USER KIT",b,45,78);fmt_int(b,s->repeat);sq_card(2,"SONG REPEAT",s->repeat==128?"LOOP":b,45,78);sq_pct(3,"SONG LEVEL",s->level,45,78);}
    else if(sq_page==2){sq_card(0,"DUPLICATE",sq_action==1?"SELECTED":"COPY SONG",45,78);sq_card(1,"CLEAR",sq_action==2?"SELECTED":"ARRANGEMENT",45,78);sq_card(2,"DELETE",sq_action==3?"SELECTED":"SONG",45,78);}
    else {sq_value(0,"TRANSPOSE",s->trn,45,78);sq_value(1,"COUNT-IN REPS",s->count,45,78);if(s->countpat){fmt_int(v,s->countpat);str_cpy(v+str_len(v)," ",2);str_cpy(v+str_len(v),sq_pat[s->countpat-1].name,17);}else str_cpy(v,"OFF",4);sq_card(2,"COUNT-IN PATTERN",v,45,78);sq_pct(3,"RANDOM",s->random,45,78);}
    draw_text_line(3,222,234,&AF_X,sq_notice[0]?sq_notice:ud_ui_page==UDUI_SEQ?"PRESET: PAT / ALGO: PAD / SEL: STEP":ud_ui_page==UDUI_LFO?"PRESET: SONG / ALGO: PAGE":"RAM PREVIEW / OCT+: CONFIRM",T_TEXT,T_BG,0);
    if(sq_modal){cv_begin(232,84,RGB(25,25,25));cv_rect(0,0,232,2,T_VALUE);cv_text_in(0,8,232,&AF_M,"SAVE NAME (RAM)",T_VALUE,RGB(25,25,25));for(uint32_t j=0;j<16;j++){char c[2]={sq_name[j],0};uint16_t bg=j==sq_pos?T_VALUE:RGB(45,45,45);cv_rect(4+j*14,33,13,22,bg);cv_text_in(4+j*14,36,13,&AF_S,c,j==sq_pos?T_INK:T_TEXT,bg);}cv_text_in(0,65,232,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,RGB(25,25,25));cv_blit(4,77);}
    if(sq_confirm){cv_begin(220,74,RGB(25,25,25));cv_rect(0,0,220,2,T_VALUE);cv_text_in(0,10,220,&AF_M,sq_confirm==6?"CLEAR FOR RECORD?":sq_confirm==1?"CLEAR HITS?":sq_confirm==2?"DELETE PATTERN?":sq_confirm==3?"CLEAR SONG?":sq_confirm==4?"DELETE SONG?":"REMOVE ENTRY?",T_VALUE,RGB(25,25,25));if(sq_confirm<=2){fmt_int(b,sq_refs(sq_p));str_cpy(b+str_len(b)," REFERENCES",12);cv_text_in(0,31,220,&AF_S,b,T_TEXT,RGB(25,25,25));}cv_text_in(0,53,220,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,RGB(25,25,25));cv_blit(10,81);}
    return 1;
}
