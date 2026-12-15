/* SPDX-License-Identifier: GPL-3.0-only
 * Pad-centric panel preview. GLO retains the existing global settings / BT UI.
 * All kit edits are short, IRQ-protected updates; storage is deferred.
 */
#if FELUCCA_UNIFIED_DRUMS
static uint32_t irq_save(void);
static void irq_restore(uint32_t f);
static void ud_store_request(uint32_t op);
static int ud_store_pending(void);
static uint8_t ud_store_status,ud_store_bad_track;
static uint8_t ud_store_track,ud_store_slot,ud_store_project,ud_store_section,ud_store_allow;
enum { UDSV_USER, UDSV_TOOLS, UDSV_COUNT, UDSV_PRESETS=2, UDSV_SECTIONS=3, UDSV_PROJECTS=4 };
static uint8_t ud_ui_save_mode,ud_ui_slot,ud_ui_browse,ud_ui_project,ud_ui_section,ud_ui_allow,ud_ui_confirm_op,ud_ui_save_action=4;
static uint8_t ud_ui_kit_used[UD_KIT_COUNT],ud_ui_proj_used[32],ud_ui_meta_scan; /* Scan once, then only after a library mutation. */
static char ud_ui_kit_names[UD_KIT_COUNT][17],ud_ui_proj_names[32][17];
/* Cached one-based kit references for each stored project section. */
static uint8_t ud_ui_proj_refs[32][4];
static uint8_t ud_ui_name_on,ud_ui_name_pos,ud_ui_name_op;
static char ud_ui_name[17],ud_store_name[17];
static void ud_ui_meta_invalidate(void){ud_ui_meta_scan=0;}
enum { UDUI_MAP,UDUI_MIX,UDUI_VEL,UDUI_FX,UDUI_EDIT,UDUI_SAVE,UDUI_GLO,UDUI_PERF,UDUI_LFO,UDUI_BANK,UDUI_HUMAN,UDUI_ALT,UDUI_SEQ,UDUI_REC,UDUI_LIVE };
static uint8_t ud_ui_active=1,ud_ui_page=UDUI_GLO,ud_ui_pad,ud_ui_layer,ud_ui_sub,ud_ui_dirty=1;
static uint8_t ud_ui_hot=255,ud_fx_page,ud_env_page,ud_arp_page;
static uint8_t ud_cm_settle;
static uint32_t ud_cm_settle_ms;
#define UD_FX_PAGES 8u
static uint32_t ud_ui_edit_signature=~0u;
/* Reuse the original MASHINA speed curve; each encoder's history belongs
 * to its current destination, never to the previous page/track/layer. */
static int32_t accel(uint32_t role,int32_t s,int32_t range);
static uint32_t ud_speed_key[NE];
static int32_t ud_speed(uint32_t role,int32_t s,int32_t range,uint32_t key)
{
    if(!s)return 0;
    if(ud_speed_key[role]!=key||range<=16||(ui_prefs&PREF_ACCEL_OFF)){
        ud_speed_key[role]=key;ui.enc_t[role]=0;
    }
    return accel(role,s,range);
}
static void ud_speed_reset(void){memset(ui.enc_t,0,sizeof ui.enc_t);memset(ud_speed_key,0,sizeof ud_speed_key);}
#define udg_track (ud_device.selected)
#define udg_tracks (ud_device.tracks)
static const uint8_t ud_ui_models[]={255u,255u,255u,255u,255u,255u,UD_SMP_MODEL};
#define UD_UI_MODELS 7u
static const char *const ud_ui_model_names[]={"","","","","","","DRUM-SMP"};
static uint32_t ud_ui_model(void){return 6u;}
static const char *ud_ui_sound_name(uint32_t model,uint32_t kind){(void)model;return ud_smp_name(kind);}
typedef struct{const char *name;uint8_t field;} ud_ui_control_t;
static const ud_ui_control_t ud_ui_map[]={{"MIDI NOTE",0},{"PAD ON",11},{"SAMPLE",3},{"",255}};
static const ud_ui_control_t ud_ui_mix[]={{"LAYER ON",1},{"LEVEL",4},{"PAN",5},{"PITCH",6}};
static const ud_ui_control_t ud_ui_vel[]={{"VEL MIN",9},{"VEL MAX",10},{"CURVE",8},{"OFFSET",7}};
static const ud_ui_control_t ud_ui_perf[]={{"CHOKE",46},{"RETRIGGER",47},{"V>S",48},{"CHANNEL",45}};
static const ud_ui_control_t ud_ui_lfo[]={{"DESTINATION",49},{"WAVE / MODE",50},{"RATE",51},{"DEPTH",52}};
static const ud_ui_control_t ud_ui_bank[]={{"MODE",53},{"BANK A",54},{"BANK B",55}};
static const ud_ui_control_t ud_ui_human[]={{"HUMANIZE",56},{"DEPTH",57},{"TARGET",58}};
static const ud_ui_control_t ud_ui_alt[]={{"HIT 1 A",59},{"HIT 1 B",60},{"HIT 2 A",61},{"HIT 2 B",62}};
static int ud_ui_arp(void){return ud_ui_page==UDUI_HUMAN||ud_ui_page==UDUI_ALT;}
static uint32_t ud_ui_env_index(void){return ud_ui_page==UDUI_PERF?3u:ud_ui_page==UDUI_VEL?2u:ud_ui_page==UDUI_MIX?1u:0u;}
static uint32_t ud_ui_env_page(uint32_t i){return i==3?UDUI_PERF:i==2?UDUI_VEL:i==1?UDUI_MIX:UDUI_MAP;}
static int ud_ui_env(void){return ud_ui_page==UDUI_MAP||ud_ui_page==UDUI_MIX||ud_ui_page==UDUI_VEL||ud_ui_page==UDUI_PERF;}
static const ud_ui_control_t ud_ui_fx[]={{"CHORUS",12},{"DELAY",13},{"REVERB",14},{"DIST",15}};
static const ud_ui_control_t ud_ui_x[]={
 {"MORPH",16},{"TUNE",17},{"TONE",18},{"DECAY",19},{"NOISE",20},{"FM ENV",21},{"FOLD",22},{"HANDS",25},
 {"OSC LAYER",41},{"OSC FB",42},{"METAL BP",43},{"KIT FB",44},{"WAVE",26},{"FILTER",27},{"SNAP",28},{"P MOD",29},
 {"DRIVE",30},{"A PITCH",31},{"A P MOD",32},{"A DECAY",33},{"A NOISE",34},{"A COLOR",35},{"B PITCH",36},{"B P MOD",37},
 {"B DECAY",38},{"B NOISE",39},{"B COLOR",40}
};
static const ud_ui_control_t ud_ui_lab[]={{"PITCH",16},{"SWEEP",17},{"BODY",18},{"SNAP",19},{"NOISE",20},{"TONE",21},{"DRIVE",22},{"WIRES",23},{"WEIGHT",24},{"METAL",25}};
static const ud_ui_control_t ud_ui_ind[]={{"GRAIN",16},{"DECAY",17},{"WEIGHT",18},{"STRIKE",19},{"MOTION",20},{"AIR",21},{"CRUNCH",22},{"TAIL",23}};
static const ud_ui_control_t ud_ui_classic[]={{"TUNE",16},{"DECAY",17},{"ATTACK",18},{"TONE",19},{"BODY",20},{"SNAP",21},{"DRIVE",22},{"GRAIN",23}};
static const ud_ui_control_t *ud_ui_fields(uint32_t *count)
{
    *count=4;
    if(ud_is_smp(ud_ui_models[ud_ui_model()])&&(ud_ui_page==UDUI_EDIT||ud_ui_page==UDUI_LFO)){*count=0;return ud_ui_map;}
    switch(ud_ui_page){
    case UDUI_MAP:*count=3;return ud_ui_map;case UDUI_MIX:return ud_ui_mix;case UDUI_VEL:return ud_ui_vel;case UDUI_PERF:return ud_ui_perf;case UDUI_LFO:return ud_ui_lfo;case UDUI_BANK:*count=3;return ud_ui_bank;case UDUI_HUMAN:*count=3;return ud_ui_human;case UDUI_ALT:return ud_ui_alt;case UDUI_FX:return ud_ui_fx;
    case UDUI_EDIT:switch(ud_ui_model()){
        case 0:*count=sizeof ud_ui_x/sizeof *ud_ui_x;return ud_ui_x;
        case 1:*count=sizeof ud_ui_lab/sizeof *ud_ui_lab;return ud_ui_lab;
        case 3:return *count=8,ud_ui_ind;default:return *count=8,ud_ui_classic;
    }
    default:*count=0;return ud_ui_map;
    }
}
/* Original global effect page descriptors, keeping the actual MASHINA
 * parameter names, ranges, enum order and units. DIST was track-scoped
 * in MASHINA; here the shared controls shape every pad/layer independently. */
static const char *const ud_fx_titles[UD_FX_PAGES]={"PAD FX","DIST","DLY","DLY 2","DLY 3","REVERB","REVERB 2","CHORUS"};
static const char *const ud_fx_groups[UD_FX_PAGES]={"PAD FX","DIST","DELAY","DELAY","DELAY","REVERB","REVERB","CHORUS"};
static const param_desc_t ud_reso_follow={"FOLLOW",F_ENUM,0,4,0,N_RFOLW,0};
static const param_desc_t *ud_fx_desc(uint32_t pg,uint32_t k,int16_t **vp){
    *vp=0;
    if(!pg||pg>=UD_FX_PAGES||k>=4)return 0;
    if(pg==1){
        static const uint8_t ids[]={P_DIST,P_DTYPE,P_DTONE};
        if(k>=3)return 0;
        *vp=&ud_fx_dist[k];return &TP[ids[k]];
    }
    for(uint32_t i=0;i<NPAGES;++i)if(PAGES[i].fam==FAM_FX&&str_eq(PAGES[i].title,ud_fx_titles[pg])){
        const param_desc_t *pd=page_desc(&PAGES[i],k,vp);
        if(pd==&RESO_FOLW)return &ud_reso_follow;
        return pd;
    }
    return 0;
}
/* REC destination byte: engine index (3 bits), pad (4), layer (1).
 * Engine index 6 denotes a shared FX parameter, 7 a GLO destination. */
static int ud_cm_glo_range(uint32_t f,int32_t *lo,int32_t *hi){
    *lo=0;*hi=100;
    if(f==0)*hi=16;else if(f==1)*hi=127;else if(f==2){*lo=-64;*hi=64;}
    else if(f==3){*lo=-36;*hi=36;}else if(f==4){*lo=-50;*hi=50;}else if(f==5)*hi=50;
    else if(f>=26&&f<=28){*lo=-15;*hi=15;}else if(f==29)*hi=1;else if(f==30){*lo=-64;*hi=63;}else if(f>=31)return 0;
    return 1;
}
static int ud_cm_range(uint32_t model,uint32_t field,int32_t *lo,int32_t *hi){
    *lo=0;*hi=127;
    if(model!=6u)return 0;
    if(UD_SMP&&model==6u&&((field>=16&&field<=44)||(field>=48&&field<=52)))return 0;
    if(field==1||field==11||(field>=53&&field<=56))*hi=1;
    else if(field==57){*lo=1;*hi=100;}else if(field==58)*hi=4;else if(field>=59&&field<=62)*hi=100;
    else if(field==5){*lo=-64;*hi=64;}
    else if(field==6){*lo=-24;*hi=24;}
    else if(field==7||(field>=12&&field<=15))*hi=100;
    else if(field==8)*hi=3;
    else if(field==9||field==10)*lo=1;
    else if(field==45)*hi=16;
    else if(field==46)*hi=7;
    else if(field==47)*hi=1;
    else if(field==48||field==52)*hi=127;
    else if(field==49)*hi=7;else if(field==50)*hi=9;else if(field==51)*hi=63;
    else if(field==2||field==3)return 0;
    else if(field>=16){
        if(model==0){
            if(field>44)return 0;
            if(field==25||field>=41)*hi=15;
            else if(field==26||field==29)*hi=3;
            else if(field==27)*hi=2;
            else if(field==28||field==30)*hi=1;
            else if(field==23||field==24)*hi=255;
        }else if(field>=(model==1?26u:24u))return 0;
    }
    return model<UD_UI_MODELS;
}
static void ud_cm_capture(uint32_t target,uint32_t field){
    if(cm_wait!=2||cm_count>=CM_N)return;
    uint32_t lock=irq_save();
    uint8_t *r=cm_rows[cm_count];r[0]=cm_heard_cc;r[1]=(udg_track<<4)|cm_heard_ch;
    r[2]=target;r[3]=field;r[4]=CM_ON;r[5]=0;r[6]=127;
    cm_pick=cm_count++;cm_wait=0;cm_ui_open=1;cm_delete=0;
    ud_cm_settle=1;ud_cm_settle_ms=fm1_ms;irq_restore(lock);ui.force=1;ud_ui_dirty=1;
}
static const char *ud_cm_label(uint32_t target,uint32_t field){
    if(UD_SMP&&(target&7)==6&&(field&128u)){field&=127u;target=(target&~7u)|5u;}
    if((target&7)==7){static const char *const names[]={"MIDI RX","TRACK LEVEL","TRACK PAN","TRANSPOSE","FINE","TRACK OFFSET","CHORUS","DELAY","REVERB","DIST"};
        if(field<10)return names[field];if(field<26)return "PAD MIXER LEVEL";if(field<30)return G_EQ_DESC[field-26].label;if(field==30)return "DJ FILTER";return "?";}
    if((target&7)==6){int16_t *vp;const param_desc_t *pd=ud_fx_desc(field/4,field%4,&vp);return pd?pd->label:"FX";}
    const ud_ui_control_t *groups[]={ud_ui_map,ud_ui_mix,ud_ui_vel,ud_ui_fx,ud_ui_perf,ud_ui_lfo};
    if(field>=53&&field<=55)return ud_ui_bank[field-53].name;
    if(field>=56&&field<=58)return ud_ui_human[field-56].name;
    if(field>=59&&field<=62)return ud_ui_alt[field-59].name;
    for(uint32_t i=0;i<6;++i)for(uint32_t j=0;j<4;++j)if(groups[i][j].field==field)return groups[i][j].name;
    const ud_ui_control_t *f=ud_ui_classic;uint32_t n=8;
    switch(target&7){case 0:f=ud_ui_x;n=sizeof ud_ui_x/sizeof *ud_ui_x;break;case 1:f=ud_ui_lab;n=10;break;case 2:return "RETIRED";case 3:f=ud_ui_ind;break;}
    for(uint32_t j=0;j<n;++j)if(f[j].field==field)return f[j].name;
    return "?";
}
static int ud_cm_compatible(const uint8_t *r){
    uint32_t m=r[2]&7,t=r[1]>>4,p=(r[2]>>3)&15,l=r[2]>>7;
    if(UD_SMP&&m==6&&(r[3]&128u))return t<UD_TRACKS&&ud_get_track(&ud_device,t,p,l,2)==UD_SMP_MODEL;
    if(m==6){int16_t *v;return ud_fx_desc(r[3]/4,r[3]%4,&v)!=0;}
    if(m==7){int32_t lo,hi;return t<UD_TRACKS&&ud_cm_glo_range(r[3],&lo,&hi);}
    return 0;
}
static void ud_cm_fx_adjust(uint32_t previous){
    uint32_t v=song.g[G_RTYPE];if(v==previous)return;
    if(v==3){song.g[G_RDAMP]=0;song.g[G_RPRE]=0;}
    else {if(previous==3)song.g[G_RDAMP]=GP[G_RDAMP].def;song.g[G_RPRE]=clamp(song.g[G_RPRE],v==2||v==4?-24:0,v==2||v==4?24:100);}
}
static void ud_cm_receive(uint32_t ch,uint32_t cc,uint32_t value){
    int random=ud_random_receive(&ud_device,ch,cc,value,fm1_ms);
    if(random){if(random==2)ud_ui_dirty=1;return;}
    /* Same direct-set semantics as MASHINA, on any input channel. */
    if(cc>=88u&&cc<=90u){
        if(cc==88u)ud_device.live_rx[0]=(uint8_t)(value>=64u?1u:2u);
        ud_ui_dirty=1;return;
    }
    if(cm_wait==1&&ml_free_cc(cc)){cm_heard_cc=cc;cm_heard_ch=ch;cm_wait=2;cm_ui_open=0;ud_ui_dirty=1;ui.force=1;return;}
    for(uint32_t i=0;i<cm_count&&i<CM_N;++i){
        const uint8_t *r=cm_rows[i];
        if(r[0]!=cc||(r[1]&15)!=ch||!(r[4]&CM_ON)||!ud_cm_compatible(r))continue;
        uint32_t a=r[4]&CM_REV?r[6]:r[5],b=r[4]&CM_REV?r[5]:r[6];
        uint32_t out=r[4]&CM_TGL?(value<64?a:b):(a*(127-value)+b*value+63)/127;
        uint32_t m=r[2]&7;
        if(UD_SMP&&m==6&&(r[3]&128u)){
            int32_t lo,hi;uint32_t field=r[3]&127u;if(!ud_cm_range(6,field,&lo,&hi))continue;
            ud_set_track(&ud_device,r[1]>>4,(r[2]>>3)&15,r[2]>>7,field,lo+((int32_t)out*(hi-lo)+63)/127);
        }else if(m==6){int16_t *vp;const param_desc_t *pd=ud_fx_desc(r[3]/4,r[3]%4,&vp);
            if(!pd||!vp)continue;uint32_t prev=song.g[G_RTYPE];
            *vp=pd->min+((int32_t)out*(pd->max-pd->min)+63)/127;ud_cm_fx_adjust(prev);
        }else if(m==7){
            int32_t lo,hi;uint32_t f=r[3];if(!ud_cm_glo_range(f,&lo,&hi))continue;
            int32_t v=lo+((int32_t)out*(hi-lo)+63)/127;udg_track_t *t=&udg_tracks[r[1]>>4];
            if(f==0){t->rx=v;uint32_t track=r[1]>>4;if(track==0u)ud_device.live_rx[0]=0;}else if(f==1)t->level=v;else if(f==2)t->pan=v;else if(f==3)t->trn=v;else if(f==4)t->fine=v;else if(f==5)t->delay=v;
            else if(f<10)t->fx[f-6]=v;else if(f<26)t->pad[f-10]=v;else if(f<29)global_eq_gain[f-26]=v;else if(f==29)global_eq_on=v;else if(f==30)song.g[G_DJF]=v;
        }else{
            int32_t lo,hi;if(!ud_cm_range(m,r[3],&lo,&hi))continue;
            ud_set_track(&ud_device,r[1]>>4,(r[2]>>3)&15,r[2]>>7,r[3],lo+((int32_t)out*(hi-lo)+63)/127);
        }
        ud_ui_dirty=1;
    }
}
static void ud_fx_turn(uint32_t k,int32_t delta){
    int16_t *vp;const param_desc_t *pd=ud_fx_desc(ud_fx_page,k,&vp);
    if(!pd||!vp)return;
    if(cm_wait==2){ud_cm_capture(6,ud_fx_page*4+k);return;}
    delta=ud_speed(EN_K1+k,delta,pd->fmt==F_ENUM?0:pd->max-pd->min,(1u<<16)|ud_fx_page*4u+k);
    uint32_t lock=irq_save();
    int32_t previous=*vp;
    *vp=(int16_t)param_turn(pd,*vp,delta);
    if(ud_fx_page==5&&k==0&&previous!=*vp){
        /* Match the original model-dependent PITCH/FOLLOW and PRE/AIR. */
        if(*vp==3){song.g[G_RDAMP]=0;song.g[G_RPRE]=0;}
        else{if(previous==3)song.g[G_RDAMP]=GP[G_RDAMP].def;song.g[G_RPRE]=clamp(song.g[G_RPRE],*vp==2||*vp==4?-24:0,*vp==2||*vp==4?24:100);}
    }
    irq_restore(lock);ud_ui_hot=k;ud_ui_dirty=1;
}
static void ud_ui_change(uint32_t k,uint32_t f,int32_t delta)
{
    if(cm_wait==2){int32_t lo,hi;uint32_t m=ud_ui_model();if(ud_cm_range(m,f,&lo,&hi))ud_cm_capture(m|(ud_ui_pad<<3)|(ud_ui_layer<<7),f|(UD_SMP&&m==6u?128u:0u));return;}
    int32_t lo,hi;uint32_t model=ud_ui_model();
    int32_t range=ud_cm_range(model,f,&lo,&hi)?hi-lo:0;
    delta=ud_speed(EN_K1+k,delta,range,(2u<<16)|((uint32_t)ud_ui_page<<13)|(udg_track<<11)|(ud_ui_pad<<7)|(ud_ui_layer<<6)|f);
    int32_t old=ud_get_track(&ud_device,udg_track,ud_ui_pad,ud_ui_layer,f),v=old+delta;
    if(f==2)return;
    if(f==1||f==11)v=clamp(v,0,1);
    if(f==3)v=clamp(v,0,ud_kind_count(ud_ui_models[ud_ui_model()])-1);
    uint32_t lock=irq_save();ud_set_track(&ud_device,udg_track,ud_ui_pad,ud_ui_layer,f,v);irq_restore(lock);
    ud_ui_dirty=1;
}
/* Four-track runtime controls; complete current performance storage. */
enum { UDG_MIX,UDG_PADS,UDG_TUNE,UDG_SEND,UDG_EQ,UDG_SYS,UDG_BT,UDG_MACROS,UDG_SYNC,UDG_MIDIOUT,
#if SQ_USB_BANK_RUNTIME
    UDG_USB_STORAGE,
#endif
    UDG_COUNT };
static uint8_t udg_page,udg_group;
#define udg_load (LOAD_ECO-sys_load)
/* Kit references are one-based physical slots, not inherited melodic names. */
static void ud_kit_label(char *b,uint32_t track,uint32_t cap)
{
    uint32_t ref=ud_device.kit_ref[track];
    if(!ref||ref>UD_KIT_COUNT){str_cpy(b,"UNASSIGNED",cap);return;}
    if(ud_ui_kit_used[ref-1]){str_cpy(b,ud_ui_kit_names[ref-1],cap);return;}
    str_cpy(b,ref<=UD_KIT_USER?"USER ":"LIB ",cap);
    uint32_t n=str_len(b);
    b[n]='0';b[n+1]='0'+ref/10;b[n+2]='0'+ref%10;b[n+3]=0;
}
/* Small region signatures, not another framebuffer. Canvas bands are
 * transmitted only when the pixels differ. A forced page entry invalidates
 * the signatures; a knob turn never invalidates unrelated regions. */
static uint32_t ud_glo_cache[32],ud_save_cache[32],ud_pad_cache[3],ud_foot_cache;
static uint8_t ud_glo_drawn=255,ud_save_drawn=255,ud_name_drawn;
static int ud_changed(uint32_t *old,uint32_t sig,int full)
{
    if(!full&&*old==sig)return 0;
    *old=sig;return 1;
}
static void ud_cv_bands(uint32_t x,uint32_t y,uint32_t rows,uint32_t *cache,int full)
{
    for(uint32_t r=0;r<cv_h;r+=rows,++cache){
        uint32_t h=cv_h-r<rows?cv_h-r:rows;
        const uint16_t *p=cv_px+r*cv_w;
        uint32_t sig=2166136261u;
        for(uint32_t j=0;j<h*cv_w;++j)sig=(sig^p[j])*16777619u;
        if(ud_changed(cache,sig,full)){
            lcd_sync();
            GFX_HOOK_SENT(cv_w*h);
            lcd_blit(x,y+r,cv_w,h,p);
        }
    }
}
static void ud_cv_region(uint32_t x,uint32_t y,uint32_t *cache,int full)
{
    uint32_t sig=2166136261u;
    for(uint32_t j=0;j<cv_w*cv_h;++j)sig=(sig^cv_px[j])*16777619u;
    if(ud_changed(cache,sig,full))cv_blit(x,y);
}
static uint32_t ud_text_sig(const char *s,uint32_t seed)
{
    return str_hash(seed,s);
}
static const char *const udg_pages[]={"MIXER","PAD MIXER","TUNING","SENDS","EQ","SYSTEM","BLUETOOTH","CC MACROS","SYNC","MIDI OUT"
#if SQ_USB_BANK_RUNTIME
    ,"USB STORAGE"
#endif
};
static uint8_t udg_seen[16],udg_activity[4];
#if defined(FELUCCA_WEB) && FELUCCA_WEB
/* Visual-only scan list on the browser; no assertion of real radio links. */
static uint8_t udg_bt_on,udg_bt_scan,udg_bt_pick,udg_bt_links;
#endif
static uint32_t udg_last[16];
static void udg_enter(void)
{
    ui.home=ui.menu=0;ui.force=1;ud_ui_dirty=1;
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    if(udg_page==UDG_BT)for(uint32_t i=0;i<NPAGES;++i)if(str_eq(PAGES[i].title,"BLUETOOTH")){ui.page=i;break;}
#endif
}
static char sq_notice[40];
static void udg_input(void)
{
    int32_t d=panel_enc(EN_SELECT);
    if(d){udg_page=clamp((int32_t)udg_page+d,0,UDG_COUNT-1);ud_ui_hot=255;udg_enter();}
    d=panel_enc(EN_PRESET);
    if(d&&udg_page==UDG_PADS){
        udg_group=clamp((int32_t)udg_group+d,0,3);ud_ui_dirty=1;
    }
    d=panel_enc(EN_ALGO);
    if(d&&udg_page<=UDG_SEND){
        udg_track=0;
        ud_ui_dirty=1;
    }
    if(d&&udg_page==UDG_BT){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
        {uint8_t force=ui.force;ble_page_knob(2,d);ui.force=force;}
#elif defined(FELUCCA_WEB) && FELUCCA_WEB
        if(udg_bt_on)udg_bt_pick=clamp((int32_t)udg_bt_pick+d,0,1);
#endif
        ud_ui_dirty=1;
    }
    udg_track_t *t=&udg_tracks[udg_track];
    for(uint32_t k=0;k<4;++k){
        d=panel_enc(EN_K1+k);if(!d)continue;ud_ui_hot=k;
        if(cm_wait==2){uint32_t f=255;
            if(udg_page==UDG_MIX)f=k==3?30:k;
            else if(udg_page==UDG_PADS)f=10+udg_group*4+k;
            else if(udg_page==UDG_TUNE&&k<3)f=3+k;
            else if(udg_page==UDG_SEND)f=6+k;
            else if(udg_page==UDG_EQ)f=26+k;
            if(f!=255){ud_cm_capture(7,f);break;}continue;
        }
        uint32_t f=255;
        if(udg_page==UDG_MIX)f=k==3?30:k;
        else if(udg_page==UDG_PADS)f=10+udg_group*4+k;
        else if(udg_page==UDG_TUNE&&k<3)f=3+k;
        else if(udg_page==UDG_SEND)f=6+k;
        else if(udg_page==UDG_EQ)f=26+k;
        int32_t lo,hi;
        d=ud_speed(EN_K1+k,d,f!=255&&ud_cm_glo_range(f,&lo,&hi)?hi-lo:0,(4u<<16)|((uint32_t)udg_page<<10)|(udg_track<<8)|f);
        uint32_t lock=irq_save();
        switch(udg_page){
        case UDG_MIX:
            if(k==0){t->rx=clamp((int32_t)t->rx+d,0,16);ud_device.live_rx[0]=0;}
            if(k==1)t->level=clamp((int32_t)t->level+d,0,127);
            if(k==2)t->pan=clamp((int32_t)t->pan+d,-64,64);
            if(k==3)song.g[G_DJF]=clamp((int32_t)song.g[G_DJF]+d,-64,63);
            break;
        case UDG_PADS:{uint32_t p=udg_group*4+k;t->pad[p]=clamp((int32_t)t->pad[p]+d,0,100);break;}
        case UDG_TUNE:
            if(k==0)t->trn=clamp((int32_t)t->trn+d,-36,36);
            if(k==1)t->fine=clamp((int32_t)t->fine+d,-50,50);
            if(k==2)t->delay=clamp((int32_t)t->delay+d,0,50);
            break;
        case UDG_SEND:t->fx[k]=clamp((int32_t)t->fx[k]+d,0,100);break;
        case UDG_EQ:
            if(k<3)global_eq_gain[k]=clamp((int32_t)global_eq_gain[k]+d,-15,15);
            else global_eq_on=clamp(global_eq_on+d,0,1);
            break;
        case UDG_SYNC:case UDG_MIDIOUT:
            sq_notice[0]=0;
            if(!sq_running&&!sq_live_on){
                if(udg_page==UDG_SYNC){uint8_t *v=k==0?&sq_midi.source:k==1?&sq_midi.clock_out:k==2?&sq_midi.transport_rx:&sq_midi.transport_tx;*v=clamp((int32_t)*v+d,0,k?1:4);if(!k){sq_sync_config_source=sq_midi.source;sq_sync_reset_grid();sq_sync_bpm=0;sq_sync_period_q8=0;}}
                else if(k==0)sq_midi.note_out=clamp((int32_t)sq_midi.note_out+d,0,1);
                else if(k==1)sq_midi.channel=clamp((int32_t)sq_midi.channel+d,1,16);
                else if(k==2)sq_midi.local=clamp((int32_t)sq_midi.local+d,0,1);
                else sq_midi.gate=clamp((int32_t)sq_midi.gate+d*5,5,200);
            }break;
        case UDG_SYS:if(k==0)sys_load=LOAD_ECO-clamp((int32_t)udg_load+d,0,2);break;
        case UDG_BT:
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
            irq_restore(lock);if(k!=2){uint8_t force=ui.force;ble_page_knob(k,d);ui.force=force;}ud_ui_dirty=1;continue;
#elif defined(FELUCCA_WEB) && FELUCCA_WEB
            if(k==0){udg_bt_on=d>0;if(!udg_bt_on)udg_bt_scan=udg_bt_links=0;}
            if(udg_bt_on&&k==1)udg_bt_scan=d>0;
            if(udg_bt_on&&k==3){if(d>0)udg_bt_links|=1u<<udg_bt_pick;else udg_bt_links&=~(1u<<udg_bt_pick);}
#endif
            break;
        }
        irq_restore(lock);ud_ui_dirty=1;
    }
}
static void udg_text(uint32_t x,uint32_t y,uint32_t w,const aafont_t *f,const char *s,uint16_t ink,uint16_t bg)
{draw_text_line(x,y,w,f,s,ink,bg,1);}
static void udg_num(char *b,int32_t v,int sign)
{if(sign&&v>0){b[0]='+';fmt_int(b+1,v);}else fmt_int(b,v);}
static void udg_footer(void)
{
    static const char *const hint[]={
        "K1 RX / K2 LEVEL / K3 PAN / K4 DJ",
        "PRESET: PADS / K: LEVEL",
        "K1 TRANSPOSE / K2 FINE / K3 DELAY",
        "K1-K4: EFFECT SENDS",
        "K1-3: GAIN / K4: EQ ON/OFF",
        "K1: LOAD / CPU & POLY: INFO",
        "ALGORITHM: DEVICE / K: RADIO, LINK",
        "OCT+ LEARN / OCT- DELETE",
        "SAVE: STORE / STOP TO EDIT",
        "SAVE: STORE / STOP TO EDIT"
#if SQ_USB_BANK_RUNTIME
        ,"OCT+ BROWSE"
#endif
    };
    char b[8];fmt_int(b,udg_page+1);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),UDG_COUNT);
    if(udg_page!=UDG_BT){
        lcd_fill(0,202,240,20,T_BG);
        draw_text_line(4,204,232,&AF_X,udg_page>=UDG_SYNC&&sq_notice[0]?sq_notice:hint[udg_page],T_TEXT,T_BG,0);
    }
    cv_begin(240,18,T_BG);
    cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,"GLO",T_INK,T_VALUE);
    cv_rect(48,1,65,16,RGB(58,58,58));cv_text_in(51,1,59,&AF_S,udg_page<=UDG_EQ?"MIX":"SYSTEM",T_TEXT,RGB(58,58,58));
    cv_free_text(117,1,&AF_S,udg_pages[udg_page],T_VALUE,T_BG,94);
    cv_text_r(237,1,&AF_S,b,T_VALUE,T_BG);cv_blit(0,222);
}
static void udg_dot(uint32_t i,int on)
{
    const uint16_t bg=i==udg_track?T_VALUE:(i&1?RGB(23,23,23):RGB(36,36,36));
    cv_begin(20,20,bg);
    for(int32_t y=-5;y<=5;++y)for(int32_t x=-5;x<=5;++x){
        int32_t r=x*x+y*y;if(r<=25)cv_pset(10+x,10+y,on?T_TEXT:r>=17?RGB(85,85,85):RGB(0,0,0));
    }
    cv_blit(210,51+i*38);
}
static void udg_activity_draw(uint32_t rows)
{
    uint32_t now=fm1_ticks();
    for(uint32_t c=0;c<16;++c){uint8_t v=ud_preview_rx[c];if(v!=udg_seen[c]){udg_seen[c]=v;udg_last[c]=now;}}
    for(uint32_t i=0;i<UD_TRACKS;++i){
        uint32_t active=0,rx=ud_effective_rx(&ud_device,i);
        for(uint32_t c=0;c<16;++c)if((!rx||rx==c+1)&&udg_last[c]&&(uint32_t)(now-udg_last[c])<180u)active=1;
        if((rows&(1u<<i))||active!=udg_activity[i])udg_dot(i,active);
        udg_activity[i]=active;
    }
}
/* Shared GLO meter palette: accent signal, white readout, visible track. */
#define UDG_METER_BG RGB(52,52,52)
#define UDG_METER_FG T_VALUE
#define UDG_CARD_BG RGB(30,30,30)
static void udg_round(uint32_t x,uint32_t y,uint32_t w,uint32_t h,uint16_t color)
{
    /* Four-pixel stepped radius, identical on LCD and web framebuffer. */
    lcd_fill(x+3,y,w-6,1,color);
    lcd_fill(x+1,y+1,w-2,2,color);
    lcd_fill(x,y+3,w,h-6,color);
    lcd_fill(x+1,y+h-3,w-2,2,color);
    lcd_fill(x+3,y+h-1,w-6,1,color);
}
static void udg_icon_rect(uint32_t x,uint32_t y,uint32_t w,uint32_t h)
{
    for(uint32_t j=0;j<h;++j)for(uint32_t i=0;i<w;++i)
        cv_pset(x+i,y+j,UDG_METER_FG);
}
static void udg_sys_card(uint32_t k,const char *label)
{
    uint32_t x=4+k*78;
    udg_round(x+18,54,40,40,RGB(48,48,48));
    cv_begin(32,32,RGB(48,48,48));
    if(k==0){ /* LOAD: three outline slider controls */
        for(uint32_t i=0;i<3;++i){
            uint32_t a=6+i*10,b=6+(i==1?14:i==2?7:0);
            udg_icon_rect(a,4,2,24);
            udg_icon_rect(a-3,b,8,2);
            udg_icon_rect(a-3,b+2,2,5);
            udg_icon_rect(a+3,b+2,2,5);
            udg_icon_rect(a-3,b+7,8,2);
        }
    }else if(k==1){ /* CPU: chip outline and pins */
        udg_icon_rect(8,8,16,2);udg_icon_rect(8,22,16,2);
        udg_icon_rect(8,10,2,12);udg_icon_rect(22,10,2,12);
        for(uint32_t i=0;i<3;++i){
            uint32_t a=10+i*5;
            udg_icon_rect(a,3,2,5);udg_icon_rect(a,24,2,5);
            udg_icon_rect(3,a,5,2);udg_icon_rect(24,a,5,2);
        }
        udg_icon_rect(13,13,6,2);udg_icon_rect(13,17,6,2);
    }else{ /* POLY: three overlapping voice/wave traces */
        for(uint32_t i=0;i<3;++i){
            uint32_t y=5+i*9;
            udg_icon_rect(3,y+3,5,2);udg_icon_rect(8,y,2,5);
            udg_icon_rect(10,y,4,2);udg_icon_rect(14,y,2,7);
            udg_icon_rect(16,y+5,5,2);udg_icon_rect(21,y+2,2,5);
            udg_icon_rect(23,y+2,6,2);
        }
    }
    cv_blit(x+22,58);
    udg_text(x+2,105,72,&AF_S,label,T_TEXT,T_BG);
}
static void udg_sys_values(int full)
{
    char b[32];
    uint32_t load=udg_load,cpu=song.cpu_q8*100u/256u,busy=ud_busy(&ud_device),cap=ud_device.cost_limit,work=ud_work(&ud_device);
    if(ud_changed(&ud_glo_cache[0],load,full))udg_text(6,134,72,&AF_M,N_LOAD[load],T_TEXT,T_BG);
    if(ud_changed(&ud_glo_cache[1],cpu,full)){
        fmt_int(b,cpu);str_cpy(b+str_len(b),"%",2);
        udg_text(84,134,72,&AF_M,b,T_TEXT,T_BG);
    }
    if(ud_changed(&ud_glo_cache[2],busy|(work<<8)|(cap<<20),full)){
        fmt_int(b,busy);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),UD_VOICES);
        udg_text(162,134,72,&AF_M,b,T_TEXT,T_BG);
        fmt_int(b,work);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),cap);
        udg_text(162,156,72,&AF_S,b,T_MID,T_BG);
    }
}
static void sq_card(uint32_t k,const char *label,const char *value,uint32_t y,uint32_t h){
    if(h>=70){draw_engine_grid_cell(k,label,value,T_VALUE,-1,k==ud_ui_hot);return;}
    uint32_t x=3+(k&1u)*119u;uint16_t bg=RGB(36,36,36);
    cv_begin(115,h,bg);cv_rect(0,0,115,1,RGB(58,58,58));
    char b[5]={'K',(char)('1'+k),0};cv_text(4,3,&AF_X,b,T_VALUE);cv_text_fit(23,3,&AF_X,label,T_TEXT,bg,88);
    if(h<40)cv_text_in(2,h-17,111,&AF_S,value,T_VALUE,bg);else cv_text_fit(4,h/2-5,&AF_M,value,T_VALUE,bg,107);cv_blit(x,y+(k>>1)*(h+2));
}
static void udg_mix_status(void){
    uint32_t now=fm1_ticks(),active=0,rx=ud_effective_rx(&ud_device,0);
    for(uint32_t c=0;c<16;c++){uint8_t v=ud_preview_rx[c];if(v!=udg_seen[c]){udg_seen[c]=v;udg_last[c]=now;}if((!rx||rx==c+1)&&udg_last[c]&&(uint32_t)(now-udg_last[c])<180u)active=1;}
    char b[20];str_cpy(b,"POLY ",sizeof b);fmt_int(b+5,ud_busy(&ud_device));
    cv_begin(240,12,T_BG);cv_text(4,CAP_IN(X,12),&AF_X,"ACT",T_MID);for(int32_t y=-3;y<=3;y++)for(int32_t x=-3;x<=3;x++)if(x*x+y*y<=9)cv_pset(31+x,6+y,active?T_TEXT:RGB(55,55,55));
    cv_text_r(236,CAP_IN(X,12),&AF_X,b,T_MID,T_BG);cv_blit(0,15);
}
static void udg_draw(void)
{
    int full=ui.force||ud_glo_drawn!=udg_page,dirty=ud_ui_dirty;
    ud_glo_drawn=udg_page;ud_ui_dirty=0;ui.force=0;
    char b[32];const udg_track_t *t=&udg_tracks[udg_track];
    if(udg_page==UDG_MIX){
        if(!full&&!dirty){udg_mix_status();return;}
        if(full)lcd_fill(0,0,240,240,T_BG);ui.force=full;
        ud_kit_label(b,0,sizeof b);draw_text_line(4,0,232,&AF_S,b,T_TEXT,T_BG,0);udg_mix_status();
        if(ud_effective_rx(&ud_device,0))fmt_int(b,ud_effective_rx(&ud_device,0));else str_cpy(b,"ANY",4);
        draw_engine_grid_cell(0,"MIDI RX",b,T_VALUE,-1,ud_ui_hot==0);
        fmt_int(b,t->level);draw_engine_grid_cell(1,"LEVEL",b,T_VALUE,t->level*1000/127,ud_ui_hot==1);
        udg_num(b,t->pan,1);draw_engine_grid_cell(2,"PAN",b,T_VALUE,(t->pan+64)*1000/128,ud_ui_hot==2);
        const char *unit;djf_format(song.g[G_DJF],b,&unit);str_cpy(b+str_len(b),unit,sizeof b-str_len(b));draw_engine_grid_cell(3,"DJ FILTER",b,T_VALUE,-1,ud_ui_hot==3);
        ui.force=0;
        if(full){cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,"GLO",T_INK,T_VALUE);cv_text(51,1,&AF_S,"MIXER",T_TEXT);cv_text_r(237,1,&AF_S,SQ_USB_BANK_RUNTIME?"1/11":"1/10",T_VALUE,T_BG);cv_blit(0,222);}
        return;
    }
#if SQ_USB_BANK_RUNTIME
    if(udg_page==UDG_USB_STORAGE){
        if(!full&&!dirty)return;
        lcd_fill(0,0,240,240,T_BG);
        draw_text_line(4,5,232,&AF_M,"USB STORAGE",T_VALUE,T_BG,0);
        draw_text_line(4,47,232,&AF_M,usb_bank_host?"USB HOST MODE":"CONNECT POWERED STICK",T_TEXT,T_BG,0);
        draw_text_line(4,83,232,&AF_M,"OCT+ BROWSE BANKS",T_VALUE,T_BG,0);
        draw_text_line(4,123,232,&AF_S,"ALL 16 SAMPLE SLOTS REPLACED",T_TEXT,T_BG,0);
        draw_text_line(4,145,232,&AF_S,"PATTERNS / SONGS KEPT",T_TEXT,T_BG,0);
        if(usb_bank_host)draw_text_line(4,176,232,&AF_S,"OCT- EXIT USB HOST",T_VALUE,T_BG,0);
        udg_footer();return;
    }
#endif
    if(udg_page==UDG_BT){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
        ui.force=full;
        ble_page_draw();
        if(full)udg_footer();
        return;
#elif defined(FELUCCA_WEB) && FELUCCA_WEB
        if(!full&&!dirty)return;
        if(full)lcd_fill(0,0,240,240,T_BG);
        cv_begin(240,74,T_BG);
        cv_text(4,2,&AF_S,"K1 RADIO",T_TEXT);cv_text_r(115,2,&AF_M,udg_bt_on?"ON":"OFF",T_VALUE,T_BG);
        cv_text(124,2,&AF_S,"K2 SCAN",T_TEXT);cv_text_r(236,2,&AF_M,udg_bt_scan?"ON":"OFF",T_VALUE,T_BG);
        cv_rect(0,24,240,1,RGB(58,58,58));
        cv_text(4,29,&AF_S,"STATUS",T_TEXT);cv_text_r(236,29,&AF_M,udg_bt_on?(udg_bt_scan?"SCANNING":"READY"):"RADIO OFF",T_VALUE,T_BG);
        cv_text(4,48,&AF_M,"MAX 2 MIDI DEVICES",T_TEXT);
        ud_cv_region(0,0,&ud_glo_cache[0],full);
        if(full){
            cv_begin(240,18,RGB(58,58,58));cv_text(4,2,&AF_S,"NO.",T_TEXT);cv_text(34,2,&AF_S,"MIDI DEVICE",T_TEXT);
            cv_text_r(236,2,&AF_S,"STATUS",T_TEXT,RGB(58,58,58));cv_blit(0,74);
        }
        for(uint32_t j=0;j<4;++j){
            uint32_t show=udg_bt_on&&(udg_bt_scan||udg_bt_links)&&j<2;
            uint16_t bg=show&&j==udg_bt_pick?T_VALUE:(j&1?RGB(23,23,23):RGB(36,36,36)),ink=show&&j==udg_bt_pick?T_INK:T_TEXT;
            cv_begin(240,24,bg);
            if(show){fmt_int(b,j+1);cv_text(4,3,&AF_M,b,ink);cv_text(34,3,&AF_M,j?"SMC PAD":"JP-1",ink);cv_text_r(236,5,&AF_S,udg_bt_links&(1u<<j)?"LINKED":"FOUND",ink,bg);}
            else if(!j)cv_text(34,3,&AF_M,udg_bt_on?"NO DEVICES FOUND":"RADIO OFF",ink);
            ud_cv_region(0,92+j*24,&ud_glo_cache[1+j],full);
        }
        if(full){
            draw_text_line(4,189,232,&AF_S,"ALGORITHM: DEVICE",T_TEXT,T_BG,0);
            draw_text_line(4,205,232,&AF_S,"K4 CONNECT > / DROP <",T_TEXT,T_BG,0);
            udg_footer();
        }
        return;
#endif
    }
    if(udg_page==UDG_SYNC||udg_page==UDG_MIDIOUT){
        static uint32_t last=~0u;uint32_t sig=sq_sync_bpm|((uint32_t)sq_running<<16)|((uint32_t)sq_sync_wait<<17)|((uint32_t)sq_sync_paused<<19);
        if(!full&&!dirty&&sig==last)return;last=sig;
        if(full)lcd_fill(0,0,240,240,T_BG);ui.force=full;
        if(udg_page==UDG_SYNC){
            static const char *const src[]={"INT","USB","TRS","BT1","BT2"};
            if(sq_midi.source){str_cpy(b,sq_sync_bpm?"EXT BPM ":"WAITING CLOCK",sizeof b);if(sq_sync_bpm)fmt_int(b+8,sq_sync_bpm);}
            else str_cpy(b,"INTERNAL CLOCK",sizeof b);
            draw_text_line(4,5,232,&AF_M,b,T_TEXT,T_BG,0);
            draw_engine_grid_cell(0,"CLOCK IN",src[sq_midi.source],T_VALUE,-1,ud_ui_hot==0);
            draw_engine_grid_cell(1,"CLOCK OUT",sq_midi.clock_out?(sq_midi.source?"INACTIVE":"USB"):"OFF",T_VALUE,-1,ud_ui_hot==1);
            draw_engine_grid_cell(2,"TRANSPORT RX",sq_midi.transport_rx?"ON":"OFF",T_VALUE,-1,ud_ui_hot==2);
            draw_engine_grid_cell(3,"TRANSPORT TX",sq_midi.transport_tx?"ON":"OFF",T_VALUE,-1,ud_ui_hot==3);
        }else{
            draw_text_line(4,5,232,&AF_M,"SEQUENCED MIDI NOTES",T_TEXT,T_BG,0);
            draw_engine_grid_cell(0,"OUTPUT",sq_midi.note_out?"USB":"OFF",T_VALUE,-1,ud_ui_hot==0);
            fmt_int(b,sq_midi.channel);draw_engine_grid_cell(1,"CHANNEL",b,T_VALUE,-1,ud_ui_hot==1);
            draw_engine_grid_cell(2,"LOCAL AUDIO",sq_midi.local?"ON":"OFF",T_VALUE,-1,ud_ui_hot==2);
            fmt_int(b,sq_midi.gate);str_cpy(b+str_len(b),"ms",3);draw_engine_grid_cell(3,"NOTE GATE",b,T_VALUE,-1,ud_ui_hot==3);
        }
        ui.force=0;udg_footer();return;
    }
    if(!full&&!dirty){
        if(udg_page==UDG_MIX)udg_activity_draw(0);
        if(udg_page==UDG_SYS)udg_sys_values(0);
        return;
    }
    if(full)lcd_fill(0,0,240,240,T_BG);
    if(udg_page==UDG_MIX||udg_page==UDG_TUNE){
        const int tuning=udg_page==UDG_TUNE;
        if(full){
            draw_text_line(4,5,230,&AF_M,udg_pages[udg_page],T_TEXT,T_BG,0);
            const char *const mix[]={"RX","LEVEL","PAN","ACT"},*const tune[]={"TRN","FINE","DLY"};
            for(uint32_t k=0;k<3;++k){b[0]='K';b[1]='1'+k;b[2]=0;udg_text(tuning?108+k*44:108+k*33,19,tuning?44:33,&AF_X,b,T_VALUE,T_BG);}
            draw_text_line(4,32,24,&AF_S,"TRK",T_TEXT,T_BG,0);
            draw_text_line(30,32,78,&AF_S,"KIT",T_TEXT,T_BG,0);
            for(uint32_t k=0;k<(tuning?3u:4u);++k)udg_text(tuning?108+k*44:108+k*33,32,tuning?44:33,&AF_S,tuning?tune[k]:mix[k],T_TEXT,T_BG);
        }
        uint32_t row_changed=0;
        for(uint32_t j=0;j<UD_TRACKS;++j){
            const udg_track_t *r=&udg_tracks[j];
            uint16_t bg=j==udg_track?T_VALUE:(j&1?RGB(23,23,23):RGB(36,36,36)),ink=j==udg_track?T_INK:T_TEXT;
            char name[24];ud_kit_label(name,j,sizeof name);
            int32_t a=tuning?r->trn:ud_effective_rx(&ud_device,j),v=tuning?r->fine:r->level,c=tuning?r->delay:r->pan;
            uint32_t sig=ud_text_sig(name,2166136261u);
            sig=(sig^(uint32_t)a)*16777619u;sig=(sig^(uint32_t)v)*16777619u;sig=(sig^(uint32_t)c)*16777619u;sig=(sig^(j==udg_track))*16777619u;
            if(!ud_changed(&ud_glo_cache[j],sig,full))continue;
            row_changed|=1u<<j;
            cv_begin(240,36,bg);
            b[0]='T';b[1]='1'+j;b[2]=0;cv_text(4,10,&AF_S,b,ink);
            cv_clip_text(30,10,&AF_S,name,ink,bg,76);
            for(uint32_t k=0;k<3;++k){
                if(!tuning&&!k&&!a)str_cpy(b,"ANY",4);
                else udg_num(b,k==0?a:k==1?v:c,tuning?k<2:k==2);
                cv_text_in(tuning?108+k*44:108+k*33,8,tuning?44:33,&AF_M,b,ink,bg);
            }
            cv_blit(0,49+j*38);
        }
        if(!tuning)udg_activity_draw(full?1u:row_changed);
    }else{
        if(udg_page==UDG_PADS||udg_page==UDG_SEND){
            b[0]='T';b[1]='1'+udg_track;b[2]=' ';b[3]=0;ud_kit_label(b+3,udg_track,sizeof b-3);
            if(ud_changed(&ud_glo_cache[20],ud_text_sig(b,2166136261u),full))draw_text_line(4,5,232,&AF_M,b,T_TEXT,T_BG,0);
        }else if(full)draw_text_line(4,5,232,&AF_M,udg_pages[udg_page],T_TEXT,T_BG,0);
        if(udg_page==UDG_PADS){
            for(uint32_t j=0;j<16;++j){
                uint32_t active=j/4==udg_group,h=t->pad[j]*112u/100u;
                if(!ud_changed(&ud_glo_cache[j],t->pad[j]|(active<<8),full))continue;
                /* 16 exact 15px columns. No write may reach x=240. */
                cv_begin(15,137,T_BG);
                fmt_int(b,j+1);cv_text_in(0,0,15,&AF_X,b,active?T_VALUE:T_TEXT,T_BG);
                cv_rect(2,22,10,112,UDG_METER_BG);
                if(h)cv_rect(2,134-h,10,h,UDG_METER_FG);
                if(active){cv_rect(0,19,15,1,UDG_METER_FG);cv_rect(0,136,15,1,UDG_METER_FG);}
                cv_blit(j*15,32);
            }
            for(uint32_t k=0;k<4;++k){
                uint32_t v=t->pad[udg_group*4+k];
                if(!ud_changed(&ud_glo_cache[16+k],v,full))continue;
                fmt_int(b,v);str_cpy(b+str_len(b),"%",2);
                cv_begin(60,33,T_BG);
                cv_text_in(0,12,60,&AF_M,b,T_TEXT,T_BG);
                b[0]='K';b[1]='1'+k;b[2]=0;cv_text_in(0,0,60,&AF_X,b,T_VALUE,T_BG);
                cv_blit(k*60,169);
            }
        }else if(udg_page==UDG_SEND){
            static const char *const n[]={"K1 DIST","K2 CHOR","K3 DLY","K4 REV"};
            for(uint32_t k=0;k<4;++k){
                if(!ud_changed(&ud_glo_cache[k],t->fx[k],full))continue;
                uint32_t h=t->fx[k]*112u/100u;
                cv_begin(60,166,T_BG);
                cv_text_in(0,0,60,&AF_S,n[k],T_TEXT,T_BG);
                fmt_int(b,t->fx[k]);str_cpy(b+str_len(b),"%",2);cv_text_in(0,22,60,&AF_M,b,T_TEXT,T_BG);
                cv_rect(12,52,36,112,UDG_METER_BG);if(h)cv_rect(12,164-h,36,h,UDG_METER_FG);
                cv_blit(k*60,34);
            }
        }else if(udg_page==UDG_EQ){
            static const char *const n[]={"K1 LOW","K2 MID","K3 HIGH"};
            if(ud_changed(&ud_glo_cache[3],global_eq_on,full)){
                cv_begin(131,26,T_BG);cv_rrect(0,0,131,26,4,global_eq_on?UDG_METER_FG:UDG_METER_BG,T_BG);
                cv_text_in(2,3,127,&AF_M,global_eq_on?"K4 EQ: ON":"K4 EQ: OFF",global_eq_on?T_INK:T_TEXT,global_eq_on?UDG_METER_FG:UDG_METER_BG);
                cv_blit(105,3);
            }
            for(uint32_t k=0;k<3;++k){
                int32_t v=global_eq_gain[k],h=(v<0?-v:v)*56/15;
                if(!ud_changed(&ud_glo_cache[k],(uint32_t)(v+15)|((uint32_t)global_eq_on<<8),full))continue;
                cv_begin(80,169,T_BG);cv_text_in(0,0,80,&AF_M,n[k],T_TEXT,T_BG);
                udg_num(b,v,1);str_cpy(b+str_len(b),"dB",3);cv_text_in(0,23,80,&AF_M,b,T_TEXT,T_BG);
                cv_rect(16,52,48,112,UDG_METER_BG);
                if(h)cv_rect(16,v>0?108-h:108,48,h,global_eq_on?UDG_METER_FG:RGB(121,33,6));
                cv_rect(10,107,60,1,T_TEXT);cv_blit(k*80,33);
            }
        }else if(udg_page==UDG_SYS){
            if(full){udg_sys_card(0,"K1 LOAD");udg_sys_card(1,"CPU");udg_sys_card(2,"POLY");}
            udg_sys_values(full);
        }
    }
    if(full)udg_footer();
}
/* New sequencer screens share the DRUMS renderer and encoder acceleration. */
#include "sequencer_panel.c"
static int ud_ui_input(uint32_t pressed)
{
#define UDP(b) (pressed&(1u<<panel.btn[b]))
    if((fm1_in.buttons&(1u<<panel.btn[B_GLO]))&&UDP(B_OCTDN)){panic_all_req=1;ud_ui_dirty=1;return 1;}
    if(ud_store_pending())return 1; /* keep confirmed operation arguments stable */
    if(UDP(B_GLO)&&!sq_live_on){ud_ui_active=1;ud_ui_page=UDUI_GLO;udg_enter();if(udg_page==UDG_MACROS&&cm_wait!=2)cm_ui_open=1;return 1;}
#if SQ_USB_BANK_RUNTIME
    if(ud_ui_page==UDUI_GLO&&udg_page==UDG_USB_STORAGE){
        if(UDP(B_OCTUP)){usb_bank_request=1;return 1;}
        if(UDP(B_OCTDN)&&usb_bank_host){usb_bank_request=2;return 1;}
        if(UDP(B_SAVE))return 1;
    }
#endif
    if(ud_ui_page==UDUI_GLO&&udg_page>=UDG_SYNC&&UDP(B_SAVE)){sq_store_request(6,0);return 1;}
    if(sq_panel_input(pressed))return 1;
    if(!ud_ui_active&&!UDP(B_SCL))return 0;
    if(UDP(B_SCL)||UDP(B_EDIT)||UDP(B_FX)||UDP(B_ENV)||UDP(B_LFO)||UDP(B_SEQ)||UDP(B_ARP)||UDP(B_SAVE)){
        uint32_t was=ud_ui_active;ud_ui_active=1;
        if(UDP(B_SCL)){ud_ui_page=UDUI_MAP;}
        else if(UDP(B_LFO)){ud_ui_page=UDUI_LFO;}
        else if(UDP(B_SEQ)){ud_ui_page=UDUI_BANK;}
        else if(UDP(B_ARP)){if(was&&(ud_ui_arp()||ud_ui_page==UDUI_BANK))ud_arp_page=(ud_arp_page+1)%3;ud_ui_page=ud_arp_page==2?UDUI_BANK:ud_arp_page?UDUI_ALT:UDUI_HUMAN;}
        else if(UDP(B_ENV)){if(was&&ud_ui_env())ud_env_page=(ud_env_page+1)%4;ud_ui_page=ud_ui_env_page(ud_env_page);}
        else if(UDP(B_FX)){if(was&&ud_ui_page==UDUI_FX)ud_fx_page=(ud_fx_page+1)%UD_FX_PAGES;ud_ui_page=UDUI_FX;}
        else if(UDP(B_SAVE)){if(ud_ui_page!=UDUI_SAVE){ud_ui_name_on=0;ud_ui_allow=0;}ud_ui_page=UDUI_SAVE;}
        else{
            uint32_t count;
            if(was&&ud_ui_page==UDUI_EDIT){ud_ui_fields(&count);ud_ui_sub=count?(uint8_t)((ud_ui_sub+1)%((count+3)/4)):0;}
            else{ud_ui_page=UDUI_EDIT;}
        }
        ud_ui_dirty=1;
    }
    if(!ud_ui_active)return 0;
    kb_mask=perf_mask=fx_lock_on=0;song.grid=0;
    if(ud_ui_page==UDUI_BANK){
        if(UDP(B_OCTDN)&&UDP(B_OCTUP)){uint32_t lock=irq_save();ud_device.bank_on^=1u;ud_device.bank_pick=0;irq_restore(lock);ud_ui_dirty=1;}
        if((UDP(B_OCTDN)!=0)!=(UDP(B_OCTUP)!=0)){
            ud_device.bank_on=1;
            uint32_t lock=irq_save();ud_device.bank_pick=UDP(B_OCTDN)?1:2;ud_bank_refresh(&ud_device);irq_restore(lock);ud_ui_dirty=1;
        }
    }
    if(ud_ui_page==UDUI_GLO){udg_input();if(udg_page==UDG_MACROS&&cm_wait!=2){cm_ui_open=1;ui.force=1;}return 1;}
    if(ud_ui_page==UDUI_SAVE){
        static const char alphabet[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_:";
        int32_t d=panel_enc(EN_SELECT);
        if(ud_ui_name_on){
            uint32_t pos=ud_ui_name_pos;
            char old=ud_ui_name[pos];
            if(d)ud_ui_name_pos=clamp((int32_t)ud_ui_name_pos+d,0,15);
            d=panel_enc(EN_ALGO);if(d)ud_ui_name_pos=clamp((int32_t)ud_ui_name_pos+d,0,15);
            d=ud_speed(EN_PRESET,panel_enc(EN_PRESET),sizeof alphabet-2,(5u<<16)|ud_ui_name_pos);
            for(uint32_t k=0;k<4;++k)d+=ud_speed(EN_K1+k,panel_enc(EN_K1+k),sizeof alphabet-2,(5u<<16)|ud_ui_name_pos);
            if(d){uint32_t i=0;while(alphabet[i]&&alphabet[i]!=ud_ui_name[ud_ui_name_pos])++i;
                if(!alphabet[i])i=0;
                /* Circular alphabet in both directions, including blank. */
                const int32_t count=(int32_t)sizeof alphabet-1;
                int32_t next=((int32_t)i+d%count)%count;
                if(next<0)next+=count;
                ud_ui_name[ud_ui_name_pos]=alphabet[next];}
            if(UDP(B_OCTDN)||UDP(B_REC)){ud_ui_name_on=0;ud_store_allow=0;ud_ui_dirty=1;return 1;}
            if(UDP(B_OCTUP)||UDP(B_PLAY)){
                uint32_t n=16;while(n&&ud_ui_name[n-1]==' ')--n;
                memset(ud_store_name,0,sizeof ud_store_name);memcpy(ud_store_name,ud_ui_name,n);
                if(n){ud_store_request(ud_ui_name_op);ud_ui_name_on=0;}
            }
            if(pos!=ud_ui_name_pos||old!=ud_ui_name[pos]||!ud_ui_name_on)ud_ui_dirty=1;
            return 1;
        }
        if(d){ud_ui_save_mode=clamp((int32_t)ud_ui_save_mode+d,0,UDSV_COUNT-1);ud_ui_save_action=ud_ui_save_mode==UDSV_TOOLS?0:ud_ui_save_mode==UDSV_PRESETS?3:4;ud_ui_allow=0;
            if(ud_store_status!=1){ud_store_status=0;ud_store_bad_track=0;}ud_ui_dirty=1;}
        d=panel_enc(EN_ALGO);
        if(d&&ud_ui_save_mode==UDSV_USER){
            udg_track=0;
            if(ud_device.kit_ref[udg_track])ud_ui_slot=ud_device.kit_ref[udg_track]-1;
            ud_ui_allow=0;ud_ui_dirty=1;
        }
        d=ud_speed(EN_PRESET,panel_enc(EN_PRESET),ud_ui_save_mode==UDSV_USER?UD_KIT_USER-1:ud_ui_save_mode==UDSV_PRESETS?UD_KIT_COUNT-1:0,(6u<<16)|ud_ui_save_mode);
        if(d){if(ud_ui_save_mode==UDSV_USER)ud_ui_slot=clamp((int32_t)ud_ui_slot+d,0,UD_KIT_USER-1);
            else if(ud_ui_save_mode==UDSV_PRESETS)ud_ui_browse=clamp((int32_t)ud_ui_browse+d,0,UD_KIT_COUNT-1);
            else if(ud_ui_save_mode==UDSV_PROJECTS)ud_ui_project=clamp((int32_t)ud_ui_project+d,0,7);
            else if(ud_ui_save_mode==UDSV_SECTIONS)ud_ui_section=clamp((int32_t)ud_ui_section+d,0,3);
            ud_ui_allow=0;ud_ui_dirty=1;}
        for(uint32_t k=0;k<4;++k){d=panel_enc(EN_K1+k);if(!d)continue;
            ud_ui_allow=0;
            d=ud_speed(EN_K1+k,d,k==0?(ud_ui_save_mode==UDSV_USER?UD_KIT_USER-1:ud_ui_save_mode==UDSV_PRESETS?UD_KIT_COUNT-1:0):0,(6u<<16)|ud_ui_save_mode);
            if(ud_ui_save_mode==UDSV_USER&&k==0)ud_ui_slot=clamp((int32_t)ud_ui_slot+d,0,UD_KIT_USER-1);
            else if(ud_ui_save_mode==UDSV_PRESETS&&k<2)ud_ui_browse=clamp((int32_t)ud_ui_browse+d*(k?UD_KIT_USER:1),0,UD_KIT_COUNT-1);
            else if(ud_ui_save_mode==UDSV_SECTIONS&&k==0)ud_ui_section=clamp((int32_t)ud_ui_section+d,0,3);
            else if((ud_ui_save_mode==UDSV_SECTIONS&&k==1)||(ud_ui_save_mode==UDSV_PRESETS&&k==3))continue;
            else if(ud_ui_save_mode==UDSV_PROJECTS&&k==0)ud_ui_project=clamp((int32_t)ud_ui_project+d,0,7);
            else if(ud_ui_save_mode==UDSV_PROJECTS&&k==1)ud_ui_section=clamp((int32_t)ud_ui_section+d,0,3);
            else {ud_ui_save_action=d>0?k+1:0;if(d<0)ud_ui_allow=0;}
            ud_ui_dirty=1;}
        uint32_t op=0;
        if(ud_store_status!=1){
            if(UDP(B_OCTDN)){ud_ui_save_action=0;ud_ui_allow=0;ud_ui_dirty=1;return 1;}
            if(UDP(B_PLAY)||UDP(B_REC)||UDP(B_OCTUP)){
                uint32_t act=UDP(B_PLAY)?4:UDP(B_REC)?(ud_ui_save_mode==UDSV_USER?2:3):ud_ui_save_action;
                if(ud_ui_save_mode==UDSV_USER)op=act==2?4:act==3?7:act==4?3:0;
                else if(ud_ui_save_mode==UDSV_PRESETS&&(act==3||UDP(B_PLAY)||UDP(B_REC)))op=4;
                else if(ud_ui_save_mode==UDSV_SECTIONS||ud_ui_save_mode==UDSV_PROJECTS)op=act==3?6:act==4?5:0;
                else if(ud_ui_save_mode==UDSV_TOOLS)op=act==1?1:act==2?2:0;
                if(ud_ui_save_mode==UDSV_TOOLS){if(UDP(B_PLAY))op=1;if(UDP(B_REC))op=2;}
            }
            if(op){
                ud_store_track=udg_track;ud_store_slot=ud_ui_save_mode==UDSV_PRESETS?ud_ui_browse:ud_ui_slot;
                ud_store_project=ud_ui_project;ud_store_section=ud_ui_section;ud_store_allow=0;
                uint32_t idx=ud_ui_project*4+ud_ui_section;
                uint32_t occupied=op==3?ud_ui_kit_used[ud_ui_slot]:op==5?ud_ui_proj_used[idx]:op==7?ud_ui_kit_used[ud_ui_slot]:0;
                if((op==3||op==5||op==7||op==8||op==9)&& (occupied||op>=8) && (!ud_ui_allow||ud_ui_confirm_op!=op)){
                    ud_ui_allow=1;ud_ui_confirm_op=op;ud_ui_save_action=op==7?3:ud_ui_save_action;ud_ui_dirty=1;return 1;
                }
                ud_store_allow=ud_ui_allow&&ud_ui_confirm_op==op;ud_ui_allow=0;
                memset(ud_store_name,0,sizeof ud_store_name);
                if(op==3||op==5){
                    const char *nm=op==3?ud_ui_kit_names[ud_ui_slot]:ud_ui_proj_names[idx];
                    memset(ud_ui_name,' ',16);ud_ui_name[16]=0;
                    if(nm[0])memcpy(ud_ui_name,nm,str_len(nm));
                    else if(op==3){memcpy(ud_ui_name,"USER 000",8);ud_ui_name[6]='0'+(ud_ui_slot+1)/10;ud_ui_name[7]='0'+(ud_ui_slot+1)%10;}
                    else {ud_ui_name[0]='P';ud_ui_name[1]='1'+ud_ui_project;ud_ui_name[2]=':';ud_ui_name[3]='A'+ud_ui_section;}
                    ud_speed_reset();ud_ui_name_on=1;ud_ui_name_pos=0;ud_ui_name_op=op;
                }else ud_store_request(op);
                ud_ui_dirty=1;
            }
        }
        return 1;
    }
    if(ud_ui_page==UDUI_FX){
        /* SELECT is exclusively page navigation throughout FX.
         * PRESETS selects pad only on PAD FX; ALGORITHM selects layer
         * there and jumps between effect groups on global pages. */
        int32_t d=panel_enc(EN_SELECT);
        if(d){ud_fx_page=clamp((int32_t)ud_fx_page+d,0,UD_FX_PAGES-1);ud_ui_dirty=1;}
        int32_t pad=panel_enc(EN_PRESET);
        d=panel_enc(EN_ALGO);
        if(!ud_fx_page){
            if(pad){ud_ui_pad=clamp((int32_t)ud_ui_pad+pad,0,15);ud_ui_dirty=1;}
            if(d){ud_ui_layer=clamp((int32_t)ud_ui_layer+d,0,1);ud_ui_dirty=1;}
        }else if(d){
            static const uint8_t heads[]={0,1,2,5,7};
            uint32_t g=ud_fx_page>=7?4:ud_fx_page>=5?3:ud_fx_page>=2?2:1;
            ud_fx_page=heads[clamp((int32_t)g+d,0,4)];ud_ui_dirty=1;
        }
        for(uint32_t k=0;k<4;++k){
            d=panel_enc(EN_K1+k);
            if(!d)continue;
            if(ud_fx_page)ud_fx_turn(k,d);
            else{ud_ui_hot=k;ud_ui_change(k,ud_ui_fx[k].field,d);}
            if(cm_ui_open)break;
        }
        return 1;
    }
    /* SEL, ENV and EDIT share PAD FX encoder assignments.
     * Preserve the current EDIT page when selecting a different pad/layer;
     * clamp to the last available page if its engine has fewer parameters. */
    int32_t select=panel_enc(EN_SELECT),preset=panel_enc(EN_PRESET);
    int32_t d=preset;
    if(d){ud_ui_pad=clamp((int32_t)ud_ui_pad+d,0,15);ud_ui_dirty=1;}
    d=panel_enc(EN_ALGO);
    if(d){ud_ui_layer=clamp((int32_t)ud_ui_layer+d,0,1);ud_ui_dirty=1;}
    if(select&&ud_ui_env()){ud_env_page=clamp((int32_t)ud_ui_env_index()+select,0,3);ud_ui_page=ud_ui_env_page(ud_env_page);ud_ui_dirty=1;}
    if(select&&(ud_ui_arp()||ud_ui_page==UDUI_BANK)){ud_arp_page=clamp((int32_t)ud_arp_page+select,0,2);ud_ui_page=ud_arp_page==2?UDUI_BANK:ud_arp_page?UDUI_ALT:UDUI_HUMAN;ud_ui_dirty=1;}
    uint32_t count;const ud_ui_control_t *fields=ud_ui_fields(&count);
    if(ud_ui_page==UDUI_EDIT){
        uint32_t last=count?(count+3)/4-1:0;
        ud_ui_sub=clamp(ud_ui_sub,0,last);
        if(select){ud_ui_sub=clamp((int32_t)ud_ui_sub+select,0,(int32_t)last);ud_ui_dirty=1;}
    }
    for(uint32_t k=0;k<4;++k){
        d=panel_enc(EN_K1+k);
        uint32_t i=k+(ud_ui_page==UDUI_EDIT?4u*ud_ui_sub:0);
        if(d&&i<count){ud_ui_hot=k;ud_ui_change(k,fields[i].field,d);if(cm_ui_open)break;}
    }
    if(pressed)ud_ui_dirty=1;
    return 1;
#undef UDP
}
static void ud_ui_ref_label(char *b,uint32_t track)
{
    uint32_t ref=ud_device.kit_ref[track];
    b[0]='T';b[1]='1'+track;b[2]=' ';b[3]=0;
    if(!ref){str_cpy(b+3,"UNASSIGNED",16);return;}
    str_cpy(b+3,ref<=UD_KIT_USER?"USER ":"LIB ",16);
    uint32_t n=str_len(b);b[n]='0';b[n+1]='0'+ref/10;b[n+2]='0'+ref%10;b[n+3]=0;
}
static const char *ud_ui_value(char *b,uint32_t field,int32_t v)
{
    if(field==1||field==11||(field>=53&&field<=56))return v?"ON":"OFF";
    if(field==58){static const char *const names[]={"ALL","PITCH","VELOCITY","TIMING","TONE"};return names[clamp(v,0,4)];}
    if(field==57||(field>=59&&field<=62)){fmt_int(b,v);str_cpy(b+str_len(b),"%",2);return b;}
    if(field==45&&!v)return "ANY";
    if(field==46&&!v)return "OFF";
    if(field==47)return v?"RESTART":"OVERLAP";
    if(field==49){static const char *const names[]={"LEVEL","PAN","PITCH","TONE","DIST","CHORUS","DELAY","REVERB"};
        if(v==UDLFO_PITCH&&ud_is_classic(ud_ui_models[ud_ui_model()]))return "PITCH HIT";
        return names[clamp(v,0,7)];}
    if(field==50){static const char *const names[]={"SIN FREE","TRI FREE","SQR FREE","SAW FREE","RND FREE","SIN TRIG","TRI TRIG","SQR TRIG","SAW TRIG","RND TRIG"};return names[clamp(v,0,9)];}
    if(field==51){uint32_t r=ud_lfo_rate10(clamp(v,0,63));fmt_int(b,r/10);uint32_t n=str_len(b);b[n++]='.';b[n++]='0'+r%10;b[n]=0;str_cpy(b+n," Hz",4);return b;}
    if(field==52){if(!v)return "OFF";fmt_int(b,(v*100+63)/127);str_cpy(b+str_len(b),"%",2);return b;}
    if(field==2)return ud_ui_model_names[ud_ui_model()];
    if(field==3)return ud_ui_sound_name(ud_ui_model(),clamp(v,0,ud_kind_count(ud_ui_models[ud_ui_model()])-1));
    if(field==48&&ud_is_smp(ud_ui_models[ud_ui_model()]))return "N/A";
    if(field==8){static const char *const s[]={"LINEAR","SOFT","HARD","FIXED"};return s[clamp(v,0,3)];}
    fmt_int(b,v);if(field>=12&&field<=15)str_cpy(b+str_len(b),"%",2);
    return b;
}
/* SAVE: same panel geometry, four-column knob cards, grids and breadcrumb
 * as MASHINA's ui_lzsave.c. No legacy melodic storage is invoked. */
static void ud_sv_num(char *b,uint32_t ref){b[0]='0';b[1]='0'+ref/10;b[2]='0'+ref%10;b[3]=0;}
static void ud_sv_card(uint32_t k,const char *label,const char *value,int active,int full){
    uint32_t x=2+k*60;uint16_t bg=RGB(30,30,30);
    uint32_t sig=ud_text_sig(value,ud_text_sig(label,2166136261u))^(uint32_t)active;
    if(!ud_changed(&ud_save_cache[1+k],sig,full))return;
    cv_begin(56,40,bg);
    if(label[0]&&!str_eq(label,"NAME")){
        char tag[3]={'K','1'+k,0};
        cv_text(2,3,&AF_X,tag,T_VALUE);cv_text_in(16,3,38,&AF_X,label,T_TEXT,bg);
    }else cv_text_in(0,3,56,&AF_X,label,T_TEXT,bg);
    cv_text_in(0,17,56,&AF_M,value,active?T_VALUE:T_MID,bg);
    if(active){cv_rect(0,0,56,1,T_VALUE);cv_rect(0,39,56,1,T_VALUE);}
    cv_blit(x,26);
}
static uint32_t ud_sv_preview_ref(uint32_t track){
    uint32_t idx=ud_ui_project*4+ud_ui_section;
    return track<UD_TRACKS&&ud_ui_proj_used[idx]?ud_ui_proj_refs[idx][track]:0;
}
static const char *ud_sv_preview_name(uint32_t track){
    uint32_t ref=ud_sv_preview_ref(track);
    return ref&&ref<=UD_KIT_COUNT&&ud_ui_kit_used[ref-1]?ud_ui_kit_names[ref-1]:ref?"UNAVAILABLE":"--";
}
static void ud_ui_save_draw(int force){
    static const char *const label[]={"USER","TOOLS"};
    static const char *const group[]={"SOUND","SYSTEM"};
    static const char *const states[]={"","PLEASE WAIT","SAVED","LOADED","NO SAVED PERFORMANCE","STORAGE ERROR","FOREIGN DATA - BLOCKED","ERROR","INVALID / READ ONLY","STORAGE I/O ERROR","ASSIGN AT LEAST ONE KIT","REFERENCED - CONFIRM","FOREIGN DATA - BLOCKED","BUSY","ERROR","ERROR","ERROR","SAVE EDITED KIT FIRST"};
    uint32_t p=ud_ui_save_mode,sel=ud_ui_section,pr=ud_ui_project,idx=pr*4+sel;
    char b[40],v[20];
    uint8_t modal=ud_ui_name_on?1u:ud_ui_allow?2u:0u;
    int full=force||ud_save_drawn!=p||(ud_name_drawn&&ud_name_drawn!=modal);
    int open=modal&&ud_name_drawn!=modal;
    ud_save_drawn=p;ud_name_drawn=modal;
    if(full)lcd_fill(0,0,240,240,T_BG);
    /* An open dialog owns its pixels; restore the page only on exit. */
    if(modal&&!full&&!open)goto name_modal;
    if(p<=UDSV_TOOLS){
        ud_kit_label(b,udg_track,sizeof b);
    }else{b[0]='P';b[1]='1'+pr;b[2]=0;str_cpy(b+2," ",2);str_cpy(b+3,ud_ui_proj_used[pr*4]?ud_ui_proj_names[pr*4]:"NO NAME",sizeof b-3);}
    if(ud_changed(&ud_save_cache[0],ud_text_sig(b,2166136261u),full))draw_text_line(4,3,232,&AF_M,b,T_VALUE,T_BG,0);
    if(p==UDSV_USER){
        ud_sv_num(b,ud_ui_slot+1);ud_sv_card(0,"SLOT",b,1,full);
        ud_sv_card(1,"LOAD",ud_ui_save_action==2?"OCT+":"",ud_ui_save_action==2,full);
        ud_sv_card(2,"ERASE",ud_ui_save_action==3?"OCT+":"",ud_ui_save_action==3,full);
        ud_sv_card(3,"SAVE",ud_ui_save_action==4?"OCT+":"",ud_ui_save_action==4,full);
        uint32_t first=0;
        cv_begin(240,140,T_BG);
        for(uint32_t i=first;i<UD_KIT_COUNT;++i){
            uint32_t y=(i-first)*14;int pick=i==ud_ui_slot;
            uint16_t bg=pick?T_VALUE:(i&1?RGB(23,23,23):RGB(36,36,36)),ink=pick?T_INK:T_TEXT;
            ud_sv_num(b,i+1);cv_rect(0,y,240,14,bg);
            cv_text_on(4,y+CAP_IN(X,14),&AF_X,b,ink,bg);
            cv_clip_text(32,y+CAP_IN(X,14),&AF_X,ud_ui_kit_used[i]?ud_ui_kit_names[i]:"EMPTY",ink,bg,143);
            cv_text_r(236,y+CAP_IN(X,14),&AF_X,i<UD_KIT_USER?"USER":"LIBRARY",pick?T_INK:T_MID,bg);
        }ud_cv_bands(0,70,14,&ud_save_cache[5],full);
    }else if(p==UDSV_SECTIONS||p==UDSV_PROJECTS){
        b[0]='A'+sel;b[1]=0;
        if(p==UDSV_SECTIONS){ud_sv_card(0,"SECT",b,1,full);ud_sv_card(1,"NAME",ud_ui_proj_used[idx]?ud_ui_proj_names[idx]:"--",0,full);}
        else {fmt_int(v,pr+1);ud_sv_card(0,"PROJECT",v,1,full);ud_sv_card(1,"SECT",b,1,full);}
        ud_sv_card(2,"LOAD",ud_ui_save_action==3?"OCT+":"",ud_ui_save_action==3,full);
        ud_sv_card(3,"SAVE",ud_ui_save_action==4?"OCT+":"",ud_ui_save_action==4,full);
        cv_begin(240,140,T_BG);
        if(p==UDSV_SECTIONS){
            for(uint32_t s=0;s<4;++s){
                uint32_t x=4+s*117/2,i=pr*4+s;int used=ud_ui_proj_used[i];uint16_t c=used?T_VALUE:T_RAISE;
                b[0]='A'+s;b[1]=0;cv_rect(x,2,56,49,c);
                cv_text_on(x+6,4,&AF_M,b,used?T_INK:T_MID,c);
                cv_clip_text(x+6,25,&AF_X,used?ud_ui_proj_names[i]:"EMPTY",used?T_INK:T_MID,c,47);
                if(s==sel){cv_frame(x-2,0,60,53,T_TEXT);cv_frame(x-1,1,58,51,T_TEXT);}
            }
            /* Preview the selected section, not the live kit assignments.
             * Browsing never recalls sounds or alters current track state. */
            cv_text_on(6,59,&AF_X,ud_ui_proj_used[idx]?"SECTION KITS":"SECTION KITS (EMPTY)",T_MID,T_BG);
            for(uint32_t t=0;t<UD_TRACKS;++t){
                uint32_t y=74+t*15,ref=ud_sv_preview_ref(t);
                b[0]='T';b[1]='1'+t;b[2]=0;
                cv_text_on(6,y,&AF_X,b,T_VALUE,T_BG);
                if(ref){ud_sv_num(b,ref);cv_text_on(28,y,&AF_X,b,T_MID,T_BG);}
                cv_clip_text(62,y,&AF_X,ud_sv_preview_name(t),ref?T_TEXT:T_DIM,T_BG,172);
            }
        }else for(uint32_t i=0;i<8;++i){
            uint32_t x=4+(i%4)*117/2,y=(i/4)*70;int used=0;for(uint32_t s=0;s<4;++s)used|=ud_ui_proj_used[i*4+s];
            uint16_t bg=i==pr?RGB(35,35,35):(i&1?RGB(23,23,23):RGB(36,36,36));
            cv_rect(x,y,56,66,bg);cv_frame(x,y,56,66,i==pr?T_TEXT:used?T_VALUE:T_MID);
            fmt_int(b,i+1);cv_text_on(x+4,y+3,&AF_X,b,used?T_VALUE:T_DIM,bg);
            cv_clip_text(x+4,y+14,&AF_X,ud_ui_proj_used[i*4]?ud_ui_proj_names[i*4]:"--",used?T_TEXT:T_DIM,bg,50);
            for(uint32_t s=0;s<4;++s){uint32_t sx=x+4+(s%2)*25,sy=y+28+(s/2)*18;int u=ud_ui_proj_used[i*4+s];uint16_t c=u?T_VALUE:T_RAISE;
                b[0]='A'+s;b[1]=0;cv_rect(sx,sy,23,15,c);cv_text_in(sx,sy+CAP_IN(X,15),23,&AF_X,b,u?T_INK:T_MID,c);
                if(i==pr&&s==sel)cv_frame(sx-1,sy-1,25,17,T_TEXT);}
        }ud_cv_bands(0,70,14,&ud_save_cache[5],full);
    }else {
        static const char *const tools[]={"SAVE ALL","LOAD ALL","",""};
        static const char *const hint[]={"PERFORMANCE","PERFORMANCE","",""};
        for(uint32_t k=0;k<4;++k){
            int active=ud_ui_save_action==k+1;
            if(!ud_changed(&ud_save_cache[5+k],active,full))continue;
            uint16_t bg=active?RGB(49,31,25):RGB(30,30,30);
            cv_begin(232,31,bg);b[0]='K';b[1]='1'+k;b[2]=0;cv_text(4,8,&AF_X,b,T_VALUE);
            cv_clip_text(26,6,&AF_M,tools[k],T_TEXT,bg,120);
            cv_text_r(228,8,&AF_X,hint[k],T_MID,bg);cv_blit(4,34+k*38);
        }
        if(full)draw_text_line(4,188,232,&AF_X,"K1-K4 SELECT / OCT+ CONFIRM",T_MID,T_BG,1);
    }
    if(!ud_ui_name_on){
        const char *msg=ud_ui_allow?"CONFIRM: OCT+ / OCT- CANCEL":ud_store_status?states[ud_store_status<18?ud_store_status:7]:ud_ui_meta_scan<UD_KIT_BANKS?"READING LIBRARY":"";
        if(ud_store_bad_track&&!ud_ui_allow){b[0]='T';b[1]='0'+ud_store_bad_track;b[2]=':';b[3]=' ';str_cpy(b+4,ud_store_status==17?"KIT DIFFERS FROM SLOT":ud_store_status==10?"ASSIGN KIT FIRST":"KIT ERROR",sizeof b-4);msg=b;}
        if(ud_changed(&ud_save_cache[15],ud_text_sig(msg,2166136261u),full))
            draw_text_line(2,210,236,&AF_X,msg,T_VALUE,T_BG,1);
    }
    if(full){
        cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);cv_text_in(5,1,39,&AF_S,"SAVE",T_INK,T_VALUE);
        cv_rect(48,1,65,16,RGB(58,58,58));cv_text_in(51,1,59,&AF_S,group[p],T_TEXT,RGB(58,58,58));
        cv_text(117,1,&AF_S,label[p],T_VALUE);b[0]='1'+p;b[1]='/';b[2]='0'+UDSV_COUNT;b[3]=0;cv_text_r(237,1,&AF_S,b,T_VALUE,T_BG);cv_blit(0,222);
    }
name_modal:
    if(ud_ui_name_on){
        if(full||open){
            ud_modal_begin(232,129);
            cv_text_in(4,9,224,&AF_M,"NAME",T_VALUE,0);
            cv_text_in(4,94,224,&AF_X,"SELECT: CURSOR / K1-4: CHAR",T_TEXT,0);
            cv_text_in(4,111,224,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,0);
            ud_modal_blit(4,73);
        }
        for(uint32_t k=0;k<16;++k){
            int selected=k==ud_ui_name_pos;
            if(!ud_changed(&ud_save_cache[16+k],(uint8_t)ud_ui_name[k]|((uint32_t)selected<<8),full||open))continue;
            uint32_t x=8+(k%8)*28,y=109+(k/8)*24;uint16_t c=selected?T_VALUE:RGB(45,45,45);
            b[0]=ud_ui_name[k];b[1]=0;cv_begin(26,22,c);
            cv_text_in(0,3,26,&AF_M,b,selected?T_INK:T_TEXT,c);cv_blit(x,y);
        }
    }else if(modal==2u&&(full||open)){
        const char *question=ud_ui_confirm_op==3?"OVERWRITE KIT?":
            ud_ui_confirm_op==5?"OVERWRITE SECTION?":
            ud_ui_confirm_op==7?"ERASE USER KIT?":
            ud_ui_confirm_op==8?"ERASE SECTION?":"ERASE PROJECT?";
        ud_modal_begin(212,90);
        cv_text_in(8,14,196,&AF_M,question,T_VALUE,0);
        cv_text_in(8,42,196,&AF_X,ud_ui_confirm_op==9?"ALL FOUR SECTIONS":"CONFIRM ACTION",T_TEXT,0);
        cv_text_in(8,65,196,&AF_X,"OCT+ OK / OCT- CANCEL",T_TEXT,0);
        ud_modal_blit(14,78);
    }
}
/* Reuse the original MASHINA 115x94 EDIT grid renderer, not a new UI.
 * Track/pad/layer and sound occupy the existing header; page breadcrumb is
 * in the existing 18-pixel footer. Invalidate only on navigation. */
/* Shared pad header and 16x2 selector matrix. Use actual palette colours for
 * selection; disabled pads/layers retain black borders and grey lettering
 * but the selected cell always receives the red-orange cursor background. */
static void ud_ui_pad_header(int full){
    char b[24],n[4];
    str_cpy(b,"PAD ",5);fmt_int(b+str_len(b),ud_ui_pad+1);
    str_cpy(b+str_len(b),ud_ui_layer?" / B":" / A",5);
    cv_begin(240,64,T_BG);
    cv_text_in(0,2-AF_M_CAP_Y,240,&AF_M,b,T_TEXT,T_BG);
    const ud_kit_t *kit=ud_track_kit(&ud_device,udg_track);
    for(uint32_t p=0;p<16;++p){
        int32_t x=8+14*(int32_t)p;
        fmt_int(n,p+1);cv_text_in(x,21-AF_X_CAP_Y,13,&AF_X,n,T_TEXT,T_BG);
        for(uint32_t l=0;l<2;++l){
            int32_t y=31+16*(int32_t)l;
            int enabled=kit->pad[p].enabled&&kit->pad[p].layer[l].enabled;
            uint16_t bg=l==ud_ui_layer?(p==ud_ui_pad?T_VALUE:enabled?RGB(82,82,82):T_BG):T_BG;
            cv_rect(x,y,13,14,enabled?T_TEXT:T_BG);cv_rect(x+1,y+1,11,12,bg);
            cv_text_in(x+1,y+3-AF_X_CAP_Y,11,&AF_X,l?"B":"A",enabled&&l==ud_ui_layer?T_TEXT:RGB(112,112,112),bg);
        }
    }
    /* Header title, number row and A/B rows are independently cached. */
    ud_cv_bands(0,0,24,ud_pad_cache,full);
}
static void ud_ui_edit_draw(void){
    uint32_t model=ud_ui_model(),count;
    const ud_layer_t *l=&ud_track_kit(&ud_device,udg_track)->pad[ud_ui_pad].layer[ud_ui_layer];
    const ud_ui_control_t *fields=ud_ui_fields(&count);
    uint32_t env=ud_ui_env();
    uint32_t arp=ud_ui_arp();
    uint32_t pages=env?4:(arp||ud_ui_page==UDUI_BANK)?3:ud_ui_page==UDUI_FX?UD_FX_PAGES:(count+3)/4;
    if(!pages)pages=1;
    if(ud_ui_page==UDUI_EDIT&&ud_ui_sub>=pages)ud_ui_sub=pages-1;
    uint32_t map=ud_ui_page==UDUI_MAP,fxpage=ud_ui_page==UDUI_FX;
    uint32_t edit=ud_ui_page==UDUI_EDIT;
    uint32_t lfo=ud_ui_page==UDUI_LFO,bank=ud_ui_page==UDUI_BANK;
    uint32_t compact=env||map||edit||lfo||bank||arp||(fxpage&&!ud_fx_page);
    /* Structural changes alone require a new screen. Pad, layer, engine,
     * sound and edited values are region/cell changes. */
    uint32_t sig=ud_ui_page|((edit||lfo)&&!count?(1u<<24):0)|(edit?((uint32_t)ud_ui_sub<<8):0)|(fxpage?((uint32_t)ud_fx_page<<16):0);
    char b[48],v[24];
    int full=ui.force||ud_ui_edit_signature!=sig;
    if(full){
        ud_ui_edit_signature=sig;ud_ui_hot=255;
        lcd_fill(0,0,240,240,T_BG);
        if(!compact&&fxpage&&ud_fx_page){
            draw_text_line(3,4,234,&AF_M,"GLOBAL FX",T_VALUE,T_BG,1);
        }else if(!compact){
        b[0]='T';b[1]='1'+udg_track;b[2]=' ';b[3]='P';fmt_int(b+4,ud_ui_pad+1);
        str_cpy(b+str_len(b),ud_ui_layer?" B":" A",4);
        draw_text_line(3,4,59,&AF_S,b,T_MID,T_BG,0);
        str_cpy(b,ud_ui_model_names[model],sizeof b);
        str_cpy(b+str_len(b)," / ",4);
        str_cpy(b+str_len(b),ud_ui_sound_name(model,ud_sound_kind(l->model,l->kind)),sizeof b-str_len(b));
        draw_text_line(66,4,171,&AF_S,b,T_VALUE,T_BG,0);
        }
    }
    if(compact)ud_ui_pad_header(full);
    {
        cv_begin(240,18,T_BG);cv_rect(3,1,43,16,T_VALUE);
        cv_text_in(5,1,39,&AF_S,env?"ENV":fxpage?"FX":map?"SEL":lfo?"LFO":bank?"ARP":arp?"ARP":"EDIT",T_INK,T_VALUE);
        cv_rect(48,1,(ud_ui_page==UDUI_PERF||lfo||bank||arp)?110:65,16,RGB(58,58,58));
        cv_text_in(51,1,(ud_ui_page==UDUI_PERF||lfo||bank||arp)?104:59,&AF_S,env?(map?"PAD MAP":ud_ui_page==UDUI_PERF?"PERFORMANCE":ud_ui_page==UDUI_VEL?"VELOCITY":"MIX"):fxpage?ud_fx_groups[ud_fx_page]:map?"PAD MAP":lfo?"MODULATION":bank?"BANK MODE":arp?(ud_ui_page==UDUI_ALT?"ALTERNATE":"HUMANIZE"):edit?ud_ui_model_names[model]:"SOUND",T_TEXT,RGB(58,58,58));
        if(fxpage&&ud_fx_page)cv_text(118,1,&AF_S,ud_fx_titles[ud_fx_page],T_VALUE);
        if(edit)cv_text_fit(117,1,&AF_S,ud_ui_sound_name(model,ud_sound_kind(l->model,l->kind)),T_VALUE,T_BG,94);
        fmt_int(b,env?(ud_ui_env_index()+1):(arp||bank)?(ud_ui_page==UDUI_BANK?3:ud_ui_page==UDUI_ALT?2:1):fxpage?ud_fx_page+1:edit?ud_ui_sub+1:1);str_cpy(b+str_len(b),"/",2);fmt_int(b+str_len(b),pages);
        cv_text_r(237,1,&AF_S,b,T_VALUE,T_BG);
        if(cm_wait==2){cv_rect(0,0,240,18,T_BG);cv_text_in(0,1,240,&AF_S,"CC CAPTURED - TURN KNOB",T_VALUE,T_BG);}
        ud_cv_region(0,222,&ud_foot_cache,full);
    }
    if(!count){if(full)draw_text_line(3,123,234,&AF_S,edit?"NO EDITABLE PARAMETERS":"NOT AVAILABLE",T_MID,T_BG,1);ui.force=0;return;}
    ui.force=full;
    for(uint32_t k=0;k<4;++k){
        if(fxpage&&ud_fx_page){
            int16_t *vp;const param_desc_t *pd=ud_fx_desc(ud_fx_page,k,&vp);
            if(!pd||!vp){if(full)lcd_fill(3+(k&1)*119,27+(k>>1)*96,115,94,T_BG);continue;}
            const char *unit;param_format(pd,*vp,v,&unit);str_cpy(v+str_len(v),unit,sizeof v-str_len(v));
            int32_t ratio=pd->max>pd->min?(enum_rank(pd,*vp)-pd->min)*1000/(pd->max-pd->min):-1;
            draw_engine_grid_cell(k,pd->label,v,T_VALUE,ratio,k==ud_ui_hot);continue;
        }
        uint32_t i=k+(edit?4u*ud_ui_sub:0);
        if(i>=count){if(full||grid_cell_sig[k]!=~0u){lcd_fill(3+(k&1)*119,(compact?64:27)+(k>>1)*(compact?79:96),115,compact?77:94,T_BG);grid_cell_sig[k]=~0u;}continue;}
        int32_t val=ud_get_track(&ud_device,udg_track,ud_ui_pad,ud_ui_layer,fields[i].field);
        const char *s=ud_ui_value(v,fields[i].field,val);
        int32_t max=127;
        if((env&&!map)||lfo||bank||arp){
            uint32_t f=fields[i].field;int32_t min=0;
            if(f==1||(f>=53&&f<=56))max=1;
            else if(f==57){min=1;max=100;}else if(f==58)max=4;else if(f>=59&&f<=62)max=100;else if(f==5){min=-64;max=64;}else if(f==6){min=-24;max=24;}
            else if(f==7){max=100;str_cpy(v+str_len(v)," ms",4);}else if(f==8)max=3;else if(f==9||f==10)min=1;
            else if(f==45)max=16;else if(f==46)max=7;else if(f==47)max=1;
            else if(f==49)max=7;else if(f==50)max=9;else if(f==51)max=63;
            draw_engine_grid_cell_sized(k,fields[i].name,s,T_VALUE,(clamp(val,min,max)-min)*1000/(max-min),k==ud_ui_hot,1);continue;
        }
        if(fxpage)max=100;
        else if(map){uint32_t f=fields[i].field;if(f==11)max=1;else if(f==2){max=1;val=1;}else if(f==3)max=ud_kind_count(l->model)-1;}
        else if(model==0){uint32_t f=fields[i].field;if(f==25||f>=41)max=15;else if(f==26||f==29)max=3;else if(f==27)max=2;else if(f==28||f==30)max=1;}
        draw_engine_grid_cell_sized(k,fields[i].name,s,T_VALUE,clamp(val,0,max)*1000/max,k==ud_ui_hot,compact);
    }
    ui.force=0;
}
static void ud_ui_draw(void)
{
    if(ud_ui_page!=UDUI_SAVE){ud_save_drawn=255;ud_name_drawn=0;}
    if(sq_panel_draw())return;
    if(ud_ui_page==UDUI_GLO){ud_ui_edit_signature=~0u;udg_draw();return;}
    ud_glo_drawn=255;
    if(ud_ui_page!=UDUI_EDIT&&ud_ui_page!=UDUI_MAP&&ud_ui_page!=UDUI_FX&&ud_ui_page!=UDUI_LFO&&ud_ui_page!=UDUI_BANK&&!ud_ui_env()&&!ud_ui_arp())ud_ui_edit_signature=~0u;
    else{if(ud_ui_dirty||ui.force){ud_ui_dirty=0;ud_ui_edit_draw();}return;}
    static uint8_t status=255;
    if(status!=ud_store_status){status=ud_store_status;ud_ui_dirty=1;}
    if(!ud_ui_dirty&&!ui.force)return;
    int force=ui.force;ud_ui_dirty=0;ui.force=0;
    if(ud_ui_page==UDUI_SAVE)ud_ui_save_draw(force);
}
#endif
