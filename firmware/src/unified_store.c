/* SPDX-License-Identifier: GPL-3.0-only
 * Complete current performance: two redundant 8 KiB banks at CC000/D0000
 * (A=CC000..CDFFF, B=CE000..CFFFF). Header committed last.
 * The portable individual kit format is unchanged.
 */
#if FELUCCA_UNIFIED_DRUMS
static uint8_t ud_store_req,ud_store_status;
static uint8_t ud_store_track,ud_store_slot,ud_store_project,ud_store_section,ud_store_allow;
#if FELUCCA_FLASH
static int udl_panel_op(uint32_t op);
static int udl_recall(uint32_t slot);
static void udl_ui_meta_poll(void);
static int udw_auto_busy(void);
static int sq_store_poll(void);
static void udw_expire(uint32_t now);
static int sq_store_busy(void);
#endif
enum { UDS_IDLE,UDS_WAIT,UDS_SAVED,UDS_LOADED,UDS_EMPTY,UDS_ERROR,UDS_FOREIGN };
static uint8_t ud_store_bad_track;
static int ud_store_pending(void){return ud_store_req!=0;}
static void ud_store_request(uint32_t op)
{
#if FELUCCA_FLASH
    /* The pending operation owns its captured UI arguments until completed. */
    if(ud_store_req)return;
    if(sq_store_busy()||udw_auto_busy()||ud_smp_flash_busy||udl_io){
        ud_store_status=13u;ud_ui_dirty=1;return;
    }
#endif
    uint32_t f=irq_save();
    ud_store_bad_track=0;ud_store_req=(uint8_t)op;ud_store_status=UDS_WAIT;
    /* Confirmed SAVE, LOAD or ERASE: silence on the audio owner before I/O. */
    if(op>=1u&&op<=9u){ud_save_quiet=1;panic_all_req=1;}
    irq_restore(f);
}
#if FELUCCA_FLASH
/* Main-loop transactions: mask new audio ISR dispatch, drain the already
 * dispatched worker, and restore the prior IRQ state. Never hold over NOR
 * I/O or LCD work. Host emulation has no physical worker to park. */
enum {DBG_UD_SAVE=0x50,DBG_UD_LOAD=0x51,DBG_UD_CAPTURE=0x52,
      DBG_UD_APPLY=0x53,DBG_SQ_STORE=0x54,DBG_UD_KIT=0x55};
static uint32_t ud_store_debug(uint32_t stage){
#if defined(FM1_IRQ_TARGET)
    uint32_t old=felucca_dbg.stage;felucca_dbg.stage=stage;return old;
#else
    (void)stage;return 0;
#endif
}
static uint32_t ud_store_audio_guard(void){
    uint32_t f=irq_save();
#ifdef FL_PARK
    FL_PARK();
#endif
#ifdef FL_LED_QUIET
    FL_LED_QUIET();
#endif
    return f;
}
#define UDS_BASE 0xCC000u
#define UDS_BANK 0x2000u
#define UDS_META 32u
#define UDS_RECORD_SLOTS 4u /* legacy wire padding; only slot 0 is active */
#define UDS_BASE_BYTES (UDS_RECORD_SLOTS*(UD_KIT_WIRE+UDS_META)+8u)
#define UDS_CM_BYTES 228u
#define UDS_BYTES (UDS_BASE_BYTES+UDS_CM_BYTES)
#define UDS_MAGIC 0x31504655u
/* SEQUENCER has one active kit. Use a previously zero byte of the
 * second (inactive) record, outside all FX/macro and kit reference fields.
 * Zero is the legacy default. Nondefault data carry a format marker. */
#define UDS_LIVE_OFF (UD_KIT_WIRE+UDS_META)
static uint8_t uds_live_pack(void){
    uint32_t v=ud_device.live_rx[0]|(ud_device.bank_on<<2)|(ud_device.bank_pick<<3);
    return v?(uint8_t)(0x80u|v):0u;
}
static int uds_live_valid(uint8_t v){
    return !v||((v&0xe0u)==0x80u&&(v&3u)<=2u&&((v>>3)&3u)<=2u&&
        ((v&4u)||!(v&0x18u))&&(v&0x1fu));
}
static void uds_live_apply(uint8_t v){
    ud_device.live_rx[0]=v&3u;ud_device.bank_on=(v>>2)&1u;ud_device.bank_pick=(v>>3)&3u;
}
_Static_assert(UDS_BYTES+256u<=UDS_BANK,"performance fits two sectors");
typedef struct {uint32_t magic,seq,len,crc,hcrc;} uds_head_t;
static uint8_t ud_store_wire[UDS_BYTES] __attribute__((aligned(4),section(".lowbuf")));
static ud_kit_t ud_store_stage;
/* Capture a coherent raw copy in a short IRQ-off window; encode and CRC
 * outside it. Use the measured external pool, not the nearly full BSS. */
static ud_kit_t uds_snapshot_kits[UD_TRACKS] __attribute__((aligned(4),section(".pool")));
/* Use the existing redundant performance snapshot; no new flash areas. */
static struct {uint32_t saved,seen,quiet,poll,last;uint8_t initialized,enabled,wrote,err;} ud_as;
static void ud_auto_hold(void){ud_as.quiet=fm1_ms;}
static uint32_t uds_addr(uint32_t c){return UDS_BASE+c*UDS_BANK;}
static int uds_erased(uint32_t c)
{
    uint8_t b[128];
    for(uint32_t o=0;o<UDS_BANK;o+=sizeof b){
        if(st_read(uds_addr(c)+o,b,sizeof b))return 0;
        for(uint32_t k=0;k<sizeof b;++k)if(b[k]!=255)return 0;
    }
    return 1;
}
static int uds_validate(void);
static int uds_valid(uint32_t c,uds_head_t *h)
{
    if(st_read(uds_addr(c),h,sizeof *h)||h->magic!=UDS_MAGIC||h->len!=UDS_BYTES||
       h->hcrc!=st_crc32(h,sizeof *h-4u))return 0;
    return !st_read(uds_addr(c)+256u,ud_store_wire,UDS_BYTES)&&st_crc32(ud_store_wire,UDS_BYTES)==h->crc&&uds_validate();
}
static int uds_current(uds_head_t *h)
{
    uds_head_t a,b;int va=uds_valid(0,&a),vb=uds_valid(1,&b);
    if(!va&&!vb)return -1;
    int c=vb&&(!va||(b.seq!=a.seq&&b.seq-a.seq<0x80000000u))?1:0;
    return uds_valid(c,h)?c:-1;
}
static void uds_meta_pack(const udg_track_t *r,uint8_t *p)
{
    memset(p,0,UDS_META);
    p[0]=r->rx;p[1]=r->level;p[2]=r->delay;
    p[3]=(uint8_t)r->pan;p[4]=(uint8_t)r->trn;p[5]=(uint8_t)r->fine;
    memcpy(p+6,r->fx,4);memcpy(p+10,r->pad,16);
}
static int uds_meta_valid(const uint8_t *p)
{
    if(p[0]>16||p[1]>127||p[2]>50||(int8_t)p[3]<-64||(int8_t)p[3]>64||
       (int8_t)p[4]<-36||(int8_t)p[4]>36||(int8_t)p[5]<-50||(int8_t)p[5]>50)return 0;
    for(uint32_t i=6;i<26;++i)if(p[i]>100)return 0;
    for(uint32_t i=26;i<UDS_META;++i)if(p[i])return 0;
    return 1;
}
static void uds_meta_load(udg_track_t *r,const uint8_t *p)
{
    r->rx=p[0];r->level=p[1];r->delay=p[2];r->pan=(int8_t)p[3];r->trn=(int8_t)p[4];r->fine=(int8_t)p[5];
    memcpy(r->fx,p+6,4);memcpy(r->pad,p+10,16);
}
/* Versioned optional extension in previously reserved bytes. 24 values,
 * seven bits each = 21 bytes; two marker bytes. Zero is legacy/default.
 * Neither record sizes nor slot count nor wire protocol change. */
#define UDS_FX_BYTES 23u
static const uint8_t uds_fx_ids[]={G_DTIME,G_DFDBK,G_DCOLOR,G_DMIX,G_WIDTH,G_DPIT,G_DSPRY,G_DMOD,G_DTYPE,G_DPING,
    G_RTYPE,G_RSIZE,G_RDAMP,G_RPRE,G_RMOD,G_RRATE,G_RFILT,G_RWIDE,G_CRATE,G_CDEPTH,G_CSTER};
static const param_desc_t *uds_fx_param(uint32_t i){return i<21?&GP[uds_fx_ids[i]]:&TP[i==21?P_DIST:i==22?P_DTYPE:P_DTONE];}
static int16_t *uds_fx_value(uint32_t i){return i<21?&song.g[uds_fx_ids[i]]:&ud_fx_dist[i-21];}
static void uds_fx_encode(uint8_t *b){
    memset(b,0,UDS_FX_BYTES);uint32_t changed=0;
    for(uint32_t i=0;i<24;++i){const param_desc_t *p=uds_fx_param(i);if(*uds_fx_value(i)!=p->def)changed=1;}
    if(!changed)return;
    b[0]=0xA7;b[1]=1;
    for(uint32_t i=0;i<24;++i){
        const param_desc_t *p=uds_fx_param(i);
        uint32_t v=clamp(*uds_fx_value(i),p->min,p->max)-p->min;
        for(uint32_t k=0;k<7;++k)if(v&(1u<<k)){uint32_t bit=i*7+k;b[2+bit/8]|=1u<<(bit%8);}
    }
}
static int uds_fx_decode(const uint8_t *b,int apply){
    uint32_t nonzero=0;for(uint32_t i=0;i<UDS_FX_BYTES;++i)nonzero|=b[i];
    if(nonzero&&(b[0]!=0xA7||b[1]!=1))return 0;
    int16_t val[24];
    for(uint32_t i=0;i<24;++i){
        const param_desc_t *p=uds_fx_param(i);uint32_t v=0;
        if(nonzero){for(uint32_t k=0;k<7;++k){uint32_t bit=i*7+k;if(b[2+bit/8]&(1u<<(bit%8)))v|=1u<<k;}if(v>(uint32_t)(p->max-p->min))return 0;}
        val[i]=nonzero?(int16_t)(p->min+v):p->def;
    }
    if(val[10]==3&&(val[12]>4||val[13]<0||val[13]>14))return 0;
    if((val[10]==2||val[10]==4)&&(val[13]<-24||val[13]>24))return 0;
    if(val[10]<2&&val[13]<0)return 0;
    if(apply)for(uint32_t i=0;i<24;++i)*uds_fx_value(i)=val[i];
    return 1;
}
/* Song v2 stores the same compact mixer/FX encoding, but not system
 * policy, CC macros, shared LIVE controls or sample audio. */
static int sq_perf_valid(const sqob_song_t *v){
    if(!v->perf_present)return 1;
    const uint8_t *p=v->perf;
    if(!uds_meta_valid(p)||p[SQOB_PERF_EQ]>1||!uds_live_valid(p[SQOB_PERF_LIVE]))return 0;
    for(uint32_t i=1;i<=3;i++)if((int8_t)p[SQOB_PERF_EQ+i]<-15||(int8_t)p[SQOB_PERF_EQ+i]>15)return 0;
    return uds_fx_decode(p+SQOB_PERF_FX,0);
}
static void sq_perf_capture(sqob_song_t *v){
    uint32_t f=ud_store_audio_guard();
    v->perf_present=1;uint8_t *p=v->perf;
    uds_meta_pack(&ud_device.tracks[0],p);
    p[SQOB_PERF_EQ]=global_eq_on;
    for(uint32_t i=0;i<3;i++)p[SQOB_PERF_EQ+1+i]=(uint8_t)global_eq_gain[i];
    uds_fx_encode(p+SQOB_PERF_FX);p[SQOB_PERF_LIVE]=uds_live_pack();
    irq_restore(f);
}
/* Caller has validated the record and parked the audio worker. */
static void sq_perf_apply(const sqob_song_t *v){
    const uint8_t *p=v->perf;
    uds_meta_load(&ud_device.tracks[0],p);
    global_eq_on=p[SQOB_PERF_EQ];
    for(uint32_t i=0;i<3;i++)global_eq_gain[i]=(int8_t)p[SQOB_PERF_EQ+1+i];
    uds_fx_decode(p+SQOB_PERF_FX,1);uds_live_apply(p[SQOB_PERF_LIVE]);
}
static void uds_fx_current(uint8_t *wire,uint8_t *b,int write){
    uint32_t pos=0;
    for(uint32_t t=0;t<UDS_RECORD_SLOTS;++t){uint8_t *p=wire+t*(UD_KIT_WIRE+UDS_META)+UD_KIT_WIRE+27;
        for(uint32_t k=0;k<5;++k){if(write)p[k]=b[pos];else b[pos]=p[k];++pos;}}
    uint8_t *p=wire+UDS_BASE_BYTES-3;
    for(uint32_t k=0;k<3;++k){if(write)p[k]=b[pos];else b[pos]=p[k];++pos;}
}
static void uds_cm_pack(uint8_t *p){memset(p,0,UDS_CM_BYTES);p[0]=cm_count;memcpy(p+1,cm_rows,cm_count*CM_ROW_SIZE);}
static int uds_cm_valid(const uint8_t *p){
    if(p[0]>CM_N)return 0;
    for(uint32_t i=0;i<CM_N;++i){const uint8_t *r=p+1+i*CM_ROW_SIZE;
        if(i>=p[0]){for(uint32_t j=0;j<CM_ROW_SIZE;++j)if(r[j])return 0;continue;}
        if(r[0]>127||!ml_free_cc(r[0])||(r[1]>>4)>=UD_TRACKS||r[4]>7||r[5]>127||r[6]>127)return 0;
        uint32_t m=r[2]&7;if(UD_SMP&&m==6&&(r[3]&128u)){int32_t lo,hi;if(!ud_cm_range(6,r[3]&127u,&lo,&hi))return 0;}
        else if(m==6){int16_t *v;if(r[2]!=6||!ud_fx_desc(r[3]/4,r[3]%4,&v))return 0;}
        else if(m==7){int32_t lo,hi;if(r[2]!=7||!ud_cm_glo_range(r[3],&lo,&hi))return 0;}
        else{int32_t lo,hi;if(!ud_cm_range(m,r[3],&lo,&hi))return 0;}
    }
    for(uint32_t i=1+CM_N*CM_ROW_SIZE;i<UDS_CM_BYTES;++i)if(p[i])return 0;
    return 1;
}
static void uds_cm_load(const uint8_t *p){cm_count=p[0];memcpy(cm_rows,p+1,sizeof cm_rows);cm_pick=cm_count?clamp(cm_pick,0,cm_count-1):0;cm_wait=cm_delete=0;}
/* Main-loop only; the MIDI ISR may edit live settings, but never this
 * scratch or wire buffer. Capture all tracks, globals and macros atomically.
 * Do not run UDK7 bit packing or four CRCs with the panel scan stopped. */
static void uds_pack(void)
{
    uint32_t old=ud_store_debug(DBG_UD_CAPTURE),f=ud_store_audio_guard();
    memset(ud_store_wire,0,UDS_BYTES);
    for(uint32_t t=0;t<UD_TRACKS;++t){
        uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        uds_snapshot_kits[t]=*ud_track_kit(&ud_device,t);
        ud_random_original(&ud_device,t,&uds_snapshot_kits[t]);
        uds_meta_pack(&ud_device.tracks[t],p+UD_KIT_WIRE);
        p[UD_KIT_WIRE+26]=ud_device.kit_ref[t];
    }
    ud_store_wire[UDS_LIVE_OFF]=uds_live_pack();
    uint8_t *p=ud_store_wire+UDS_BASE_BYTES-8;
    memset(p,0,8);p[0]=sys_load;p[1]=global_eq_on;
    for(uint32_t i=0;i<3;++i)p[2+i]=(uint8_t)global_eq_gain[i];
    uint8_t fx[UDS_FX_BYTES];uds_fx_encode(fx);uds_fx_current(ud_store_wire,fx,1);uds_cm_pack(ud_store_wire+UDS_BASE_BYTES);
    irq_restore(f);
    for(uint32_t t=0;t<UD_TRACKS;++t){
        uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        ud_kit_pack(&uds_snapshot_kits[t],p);ud_kit_finish(p);
    }
    ud_store_debug(old);
}
static int uds_validate(void)
{
    for(uint32_t t=0;t<UD_TRACKS;++t){
        const uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        if(ud_kit_decode(&ud_store_stage,p,UD_KIT_WIRE)||p[UD_KIT_WIRE+26]>UD_KIT_COUNT)return 0;
        uint8_t meta[UDS_META];memcpy(meta,p+UD_KIT_WIRE,UDS_META);memset(meta+26,0,6);
        if(!uds_meta_valid(meta))return 0;
    }
    const uint8_t *p=ud_store_wire+UDS_BASE_BYTES-8;
    if(p[0]>LOAD_ECO||p[1]>1||!uds_live_valid(ud_store_wire[UDS_LIVE_OFF]))return 0;
    for(uint32_t i=2;i<5;++i)if((int8_t)p[i]<-15||(int8_t)p[i]>15)return 0;
    uint8_t fx[UDS_FX_BYTES];uds_fx_current(ud_store_wire,fx,0);return uds_fx_decode(fx,0)&&uds_cm_valid(ud_store_wire+UDS_BASE_BYTES);
}
static int uds_apply(void)
{
    uint32_t old=ud_store_debug(DBG_UD_APPLY);
    /* Validate/decode before touching live state. The same snapshot buffer
     * is main-loop owned; no codec or flash work while the worker is parked. */
    for(uint32_t t=0;t<UD_TRACKS;++t){
        const uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        if(ud_kit_decode(&uds_snapshot_kits[t],p,UD_KIT_WIRE)){ud_store_debug(old);return 0;}
    }
    uint32_t f=ud_store_audio_guard();ud_panic(&ud_device);
    uds_live_apply(ud_store_wire[UDS_LIVE_OFF]);
    for(uint32_t t=0;t<UD_TRACKS;++t){
        const uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        ud_random_forget(&ud_device,t);
        *ud_track_kit(&ud_device,t)=uds_snapshot_kits[t];ud_device.alt_phase[t]=0;
        uds_meta_load(&ud_device.tracks[t],p+UD_KIT_WIRE);
        ud_device.kit_ref[t]=p[UD_KIT_WIRE+26];
    }
    const uint8_t *p=ud_store_wire+UDS_BASE_BYTES-8;
    sys_load=p[0];global_eq_on=p[1];
    for(uint32_t i=0;i<3;++i)global_eq_gain[i]=(int8_t)p[2+i];
    uint8_t fx[UDS_FX_BYTES];uds_fx_current(ud_store_wire,fx,0);uds_fx_decode(fx,1);uds_cm_load(ud_store_wire+UDS_BASE_BYTES);ud_live_muted=0;
    irq_restore(f);ud_store_debug(old);return 1;
}
static void ud_store_load(void)
{
    uds_head_t h;
    if(!flash_ok||!ud_layout_ready){ud_store_status=UDS_ERROR;return;}
    if(uds_current(&h)<0){ud_store_status=uds_erased(0)&&uds_erased(1)?UDS_EMPTY:UDS_ERROR;return;}
    if(!uds_validate()){ud_store_status=UDS_ERROR;return;}
    ud_store_status=uds_apply()?UDS_LOADED:UDS_ERROR;
}
static uint32_t ud_auto_signature(void)
{
    uds_pack();
    return st_crc32(ud_store_wire,UDS_BYTES);
}
static void ud_store_save(void)
{
    if(!flash_ok||!ud_layout_ready){ud_store_status=UDS_ERROR;return;}
    uds_head_t h;int cur=uds_current(&h);uint32_t to=cur==0?1u:0u;
    if(cur<0&&!uds_erased(0)&&uds_erased(1))to=1;
    /* With a verified layout marker, a torn first save can be retried.
     * Reject foreign headers below; never overwrite a valid older bank. */
    uint32_t first;
    if(st_read(uds_addr(to),&first,4)||((first&UDS_MAGIC)!=UDS_MAGIC)){ud_store_status=UDS_FOREIGN;return;}
    uds_pack();
    if(!uds_validate()){ud_store_status=UDS_ERROR;return;}
    uds_head_t next={UDS_MAGIC,cur<0?1u:h.seq+1u,UDS_BYTES,st_crc32(ud_store_wire,UDS_BYTES),0};
    next.hcrc=st_crc32(&next,sizeof next-4u);
    uint32_t base=uds_addr(to);udl_io=3;
    int rc=st_erase(base);if(!rc)rc=st_erase(base+ST_SECTOR);
    for(uint32_t o=0;!rc&&o<UDS_BYTES;o+=256u){
        uint32_t n=UDS_BYTES-o>256u?256u:UDS_BYTES-o;
        rc=st_prog(base+256u+o,ud_store_wire+o,n);
    }
    if(!rc)rc=st_prog(base,&next,sizeof next);
    udl_io=0;
    uds_head_t verify;
    ud_store_status=!rc&&uds_valid(to,&verify)&&!memcmp(&next,&verify,sizeof next)?UDS_SAVED:UDS_ERROR;
    ud_as.last=fm1_ms;ud_as.wrote=1;ud_as.err=ud_store_status!=UDS_SAVED;
    if(!ud_as.err){ud_as.saved=ud_as.seen=next.crc;ud_as.initialized=1;}
}
#if UD_SMP
/* Only a fully CRC-validated bank is visible to the playback engine. */
#if defined(SQ_USB_BANK_RUNTIME) && SQ_USB_BANK_RUNTIME
static void usb_bank_ble_tick(void);
#endif
static int ud_smp_boot_read(void *ctx,uint32_t off,void *p,uint32_t n){
    int rc=st_read(off,p,n);if(rc&&ctx)*(int *)ctx=1;fm1_wdt_feed();
#if defined(SQ_USB_BANK_RUNTIME) && SQ_USB_BANK_RUNTIME
    /* The flash read has returned and restored interrupts. Also service
     * the old-bank and final readback CRC scans, not just the USB stream. */
    if(usb_bank_active)usb_bank_ble_tick();
#endif
    return rc;
}
/* Valid empty SMP3 header; no embedded audio, no first-boot sample erase. */
static const uint8_t ud_smp_empty_header[SMP_HEADER]={[0]=83,[1]=77,[2]=80,[3]=51,[4]=3,[508]=245,[509]=132,[510]=147,[511]=112};
/* Call only at boot or with sample panic held. No active sample voices.
 * Refresh raw XIP mapping/cache before publishing pointers under IRQ/core park. */
static void ud_smp_bind(const uint8_t *h){
    const uint8_t *ptr[SMP_BANK_SECTORS];
#if !defined(FELUCCA_WEB)
    fl_plain_window_init();
#endif
    for(unsigned i=0;i<SMP_BANK_SECTORS;i++)
#if defined(FELUCCA_WEB)
        ptr[i]=nor+smp_sectors[0][i];
#else
        ptr[i]=(const uint8_t *)FL_XIP(smp_sectors[0][i]);
#endif
    uint32_t f=irq_save();smp_play_bind(&ud_smp_bank,h,ptr);irq_restore(f);
}
static void ud_smp_boot(void){
    memset(&ud_smp_bank,0,sizeof ud_smp_bank);
    if(!flash_ok||!ud_layout_ready)return;
    const smp_io_t io={ud_smp_boot_read,0,0,0};
    uint8_t h[SMP_HEADER];if(smp_current(&io,h)>=0)ud_smp_bind(h);
}
#endif
static void ud_store_boot(void)
{
#if UD_SMP
    ud_smp_boot();
#endif
    if(ud_restore_off!=0xD1u){ud_store_load();if(ud_store_status==UDS_EMPTY)(void)udl_recall(0);}
    if(flash_ok&&ud_layout_ready){
        ud_as.saved=ud_as.seen=ud_auto_signature();
        ud_as.initialized=1;ud_as.enabled=ud_restore_off!=0xD1u;
        ud_auto_hold();
    }
}
/* Silent, unchanged for 10 seconds; at most one automatic commit per
 * minute (30 s after failure). Never panic or stop a playing voice here.
 * The panel's explicit SAVE ALL remains immediate. */
static void ud_auto_poll(void)
{
    if(!flash_ok||!ud_layout_ready||!ud_as.initialized)return;
    if(ud_restore_off==0xD1u){ud_as.enabled=0;ud_auto_hold();return;}
    if(ui.menu||ud_ui_name_on||ud_save_quiet||udw_auto_busy()){ud_auto_hold();return;}
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    if(mel_ble_startup_settling()){ud_auto_hold();return;}
#endif
    if(fm1_ms-ud_as.poll<1000u)return;
    ud_as.poll=fm1_ms;
    uint32_t sig=ud_auto_signature();
    if(!ud_as.enabled){ud_as.enabled=1;ud_as.saved=~sig;ud_as.seen=sig;ud_auto_hold();return;}
    if(sig!=ud_as.seen){ud_as.seen=sig;ud_auto_hold();return;}
    if(sig==ud_as.saved||fm1_ms-ud_as.quiet<10000u||
       (ud_as.wrote&&fm1_ms-ud_as.last<(ud_as.err?30000u:60000u)))return;
    /* Recheck after packing. MIDI processing may have preempted the poll. */
    uint32_t f=irq_save();
    if(fm1_in.buttons||fm1_in.notes||ud_awake(&ud_device)||mi_r!=mi_w){irq_restore(f);ud_auto_hold();return;}
    /* Close the new-note race without ever cutting an existing voice. */
    ud_save_quiet=1;irq_restore(f);
    ud_as.last=fm1_ms;ud_as.wrote=ud_as.err=1;
    uint8_t status=ud_store_status;ud_store_save();ud_store_status=status;
    ud_save_quiet=2;
}
static void ud_store_poll(void)
{
    udw_expire(fm1_ms);
    if(ud_smp_flash_busy||udw_auto_busy())return; /* no competing Web Library transaction */
    /* Keep the hardware/queue safety gates after the audio panic. */
    if(panic_all_req||fm1_in.buttons||fm1_in.notes||ud_awake(&ud_device)||mi_r!=mi_w){ud_auto_hold();return;}
    if(sq_store_poll()){ud_auto_hold();return;}
    if(!ud_store_req){udl_ui_meta_poll();ud_auto_poll();return;}
    ud_auto_hold();
    uint32_t op=ud_store_req;
    uint32_t old=ud_store_debug(op==1?DBG_UD_SAVE:op==2?DBG_UD_LOAD:DBG_UD_KIT);
    if(op==1)ud_store_save();else if(op==2)ud_store_load();
    else {int rc=udl_panel_op(op);ud_store_status=rc?7u+(uint8_t)rc:((op==3||op==5||op>=7)?UDS_SAVED:UDS_LOADED);}
    memset(ud_store_name,0,sizeof ud_store_name);
    ud_store_req=0;ud_store_debug(old);ud_ui_dirty=1;
    if(ud_save_quiet==1u)ud_save_quiet=2u; /* resume after one audio block */
}
#else
static void ud_store_boot(void){}
static void ud_store_poll(void){if(ud_store_req){ud_store_req=0;ud_store_status=UDS_ERROR;if(ud_save_quiet==1u)ud_save_quiet=2u;}}
#endif
#endif
