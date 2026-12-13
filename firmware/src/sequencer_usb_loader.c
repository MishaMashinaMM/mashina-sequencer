/* SPDX-License-Identifier: GPL-3.0-only
 * Read-only USB host at startup or as an exclusive main-loop modal.
 * Runtime host ownership persists independently of the audio/input lock.
 * Never write the USB stick or change any sequence/kit record.
 */
/* Foreground only, between I/O operations with IRQs restored. Keep the
 * established peers' supervision and GATT probes alive during the modal.
 * Do not start the radio, scan/reconnect, or write settings here. */
static void usb_bank_ble_tick(void){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    static uint32_t last;
    if(!usb_bank_active||!mb.started||!mb.on)return;
    uint32_t now=fm1_ms;
    if(now-last<20u)return;
    last=now;
    mb_lock();mb_peer_poll(0);mb_peer_poll(1);mashina_proto_select(0);mb_unlock();
#endif
}
#include "sequencer_usb_host.h"
#include "sequencer_usb_bank.h"
_Static_assert(sizeof udw_data>=sizeof(sqfat_named_t),"USB catalog scratch");
static uint8_t usb_bank_mounted;
static int usb_bank_read(void *ctx,uint32_t lba){
    (void)ctx;
    int rc=us_read(lba);
    if(rc)usb_bank_mounted=0;
    usb_bank_ble_tick();
    return rc;
}
static uint32_t usb_bank_keys(void){
    /* TIMER5 already scans the panel during normal operation. */
    if(!usb_bank_active)fm1_input_scan();
    usb_bank_ble_tick();
    fm1_wdt_feed();fm1_delay_ms(10);return fm1_in.buttons;
}
static void usb_bank_release(void){while(usb_bank_keys()){}}
/* Runtime: release the modal/input lock on return, not host ownership.
 * Startup: detach before ordinary boot enables USB device mode. */
static void usb_bank_finish(const char *msg){
    udw_close();
    if(usb_bank_active){
        if(!usb_bank_mounted)fm1_usb_host_off();
        str_cpy(sq_notice,msg,sizeof sq_notice);
        usb_bank_release();
        return;
    }
    panic_all_req=0;
    usb_bank_mounted=0;fm1_usb_host_off();
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);us_line(3,msg,T_TEXT);
    us_line(7,"UNPLUG USB ADAPTER",T_TEXT);
    us_line(9,"OCT- CONTINUE",T_TEXT);
    uint32_t down=1u<<panel.btn[B_OCTDN];
    usb_bank_release();
    while(usb_bank_keys()!=down){}
    usb_bank_release();
    bootguard.pending=1;
    draw_splash();
}
static void usb_bank_browse(void){
    uint32_t up=1u<<panel.btn[B_OCTUP],down=1u<<panel.btn[B_OCTDN];
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);
    if(!flash_ok||!ud_layout_ready){usb_bank_finish("STORAGE LOCKED");return;}
    usb_bank_release();
    /* Retry only enumeration, never a destructive bank write. */
    int mounted=-1;
    if(usb_bank_mounted){
        static const uint8_t tur[6]={0};
        /* Verify the still-enumerated device before reusing it; never retain
         * cached sectors across browser sessions or an unplug/replug. */
        us_lba=~0u;
        if((sie_rd(US_DEVCTL)&0x40u)&&!us_scsi(tur,6,0,0))mounted=0;
        else usb_bank_mounted=0;
    }
    for(unsigned attempt=0;mounted&&attempt<3;attempt++){
        mounted=us_mount();
        if(!mounted)break;
        fm1_usb_host_off();us_wait_ms(250);
    }
    if(mounted){usb_bank_finish(us_err);return;}
    usb_bank_mounted=1;
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,usb_bank_read,0};
    if(sf_mount(&fat)){usb_bank_finish("FAT32 REQUIRED");return;}
    uint32_t count=0,sel=0,old=~0u,prior=0,folder=0;
    sqfat_named_t *named=(sqfat_named_t *)udw_data;
    int rc=sf_named_folder(&fat,&folder);
    if(rc){usb_bank_finish("DIRECTORY ERROR");return;}
    if(!folder){usb_bank_finish("NO BANK FOLDER");return;}
    rc=sf_named_dir(&fat,folder,named,sizeof udw_data/sizeof *named,&count);
    if(rc||!count){usb_bank_finish(rc==-3?"TOO MANY COLLECTIONS":rc?"DIRECTORY ERROR":"NO COLLECTIONS");return;}
    for(;;){
        if(old!=sel){
            char b[24];lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);
            fmt_int(b,(int32_t)count);us_line(1,b,T_TEXT);
            uint32_t first=(sel/7)*7;
            for(uint32_t i=first;i<count&&i<first+7;i++){
                us_line(2+i-first,named[i].name,i==sel?T_VALUE:T_TEXT);
            }
            us_line(9,"PRESET / OCT+ LOAD",T_TEXT);us_line(10,"OCT- EXIT",T_TEXT);old=sel;
        }
        uint32_t k=usb_bank_keys(),press=k&~prior;prior=k;
        int32_t d=panel_enc(EN_PRESET);if(d)sel=clamp((int32_t)sel+d,0,(int32_t)count-1);
        if(press&down){usb_bank_finish("CANCELLED");return;}
        if(press&up)break;
    }
    uint32_t file=named[sel].cluster,size=named[sel].size;
    sqfat_file_t v={&fat,file,file,0,size};uint8_t *h=udw_verify;
    if(sq_usb_header(&v,h)){usb_bank_finish("INVALID BANK.SMP");return;}
    /* OCT+ on the selected bank is the authorization. Validate the header
     * before erase, then read the payload only once. The existing commit
     * validates its CRC and NOR readback before publishing it. A failed
     * transfer after erase can leave the sample bank empty. */
    uint8_t header[SMP_HEADER],chunk[UDW_CHUNK],req[UDW_REPLY],out[UDW_REPLY];
    memcpy(header,h,SMP_HEADER);
    usb_bank_release();
    lcd_fill(0,0,240,240,T_BG);us_line(0,"LOADING BANK",T_VALUE);us_line(4,"DO NOT UNPLUG",T_TEXT);
    if(udw_smp_select(udw_data,&rc)){usb_bank_finish("STORAGE ERROR");return;}
    req[0]=UDW_SMP_PREPARE;udw_p32(req+1,smp_get32(udw_data+SMP_HEADER_CRC));req[6]=0x59;
    out[1]=UDL_INVALID;
    if(udw_sample_reply(req,7,out,0,1)!=4||out[1]){usb_bank_finish("STORAGE LOCKED");return;}
    if(usb_bank_active){
        /* Let the audio ISR complete the panic; never clear it on its behalf. */
        uint32_t at=fm1_ticks();
        while(panic_all_req||!udl_write_enabled()){
            if(fm1_ticks()-at>1000u*1000u*FM1_TICKS_PER_US){
                usb_bank_finish("RELEASE KEYS / RETRY");return;
            }
            usb_bank_ble_tick();fm1_wdt_feed();fm1_delay_ms(2);
        }
    }else panic_all_req=0;
    uint32_t token=udw_u14(out+2);
    for(uint32_t off=0;off<size;){
        uint32_t z=(off<SMP_HEADER?SMP_HEADER:size)-off;if(z>sizeof chunk)z=sizeof chunk;
        if(off<SMP_HEADER)memcpy(chunk,header+off,z);
        else if(sf_file(&v,off,chunk,z)){usb_bank_finish("LOAD FAILED / RETRY");return;}
        req[0]=UDW_SMP_PUT;udw_p14(req+1,token);udw_p32(req+3,off);req[8]=z;
        uint32_t n=9+udw_pack(chunk,z,req+9);out[1]=UDL_INVALID;
        if(udw_sample_reply(req,n,out,0,1)!=9||out[1]){usb_bank_finish("LOAD FAILED / RETRY");return;}
        off+=z;
        usb_bank_ble_tick();
    }
    req[0]=UDW_SMP_COMMIT;udw_p14(req+1,token);req[3]=0x59;out[1]=UDL_INVALID;
    rc=udw_sample_reply(req,4,out,0,1)!=7||out[1];
    usb_bank_finish(rc?"LOAD FAILED / RETRY":"BANK VERIFIED");
}

static void usb_bank_start(void){
    uint32_t up=1u<<panel.btn[B_OCTUP];
    for(unsigned i=0;i<8;i++)usb_bank_keys();
    if(fm1_in.buttons!=up||bootguard.failed)return;
    bootguard.pending=0;usb_bank_browse();
}
/* Main-loop exclusive modal. Keep the audio interrupt and core machinery
 * running so existing flash guards/panic work. Never touch device-mode
 * SIE while TIMER5 USB polling is enabled. */
static void usb_bank_service(void){
    uint32_t request=usb_bank_request;
    if(!request)return;
    usb_bank_request=0;
    if(request==2){
        if(!usb_bank_host)return;
        usb_bank_mounted=0;fm1_usb_host_off();
        lcd_fill(0,0,240,240,T_BG);
        us_line(0,"USB STORAGE",T_VALUE);
        us_line(3,"UNPLUG USB ADAPTER",T_TEXT);
        us_line(7,"OCT- CONTINUE",T_TEXT);
        usb_bank_active=1; /* use TIMER5 panel scan, block triggers */
        usb_bank_release();
        while(usb_bank_keys()!=(1u<<panel.btn[B_OCTDN])){}
        usb_bank_release();fm1_input_edges(0);enc_drop();
        uint32_t f=irq_save();
        usb_bank_host=0;usb.detached=0;usb.replug=1;usb_bank_active=0;
        irq_restore(f);
        sq_msg("USB DEVICE MODE");ui.force=1;return;
    }
    if(!flash_ok||!ud_layout_ready||ud_store_req||sq_store_busy()||ud_save_quiet||udw.mode||sq_web_busy||udl_io){
        sq_msg("STORAGE BUSY");return;
    }
    if(usb.config&&!usb.suspended){sq_msg("DISCONNECT USB COMPUTER");return;}
    uint32_t f=irq_save();
    usb_bank_active=1;sq_stop();sq_rec_armed=0;panic_all_req=1;
    irq_restore(f);
    uint32_t at=fm1_ticks();
    while(panic_all_req||ud_awake(&ud_device)||mi_r!=mi_w){
        if(fm1_ticks()-at>1000u*1000u*FM1_TICKS_PER_US){
            usb_bank_active=0;sq_msg("AUDIO NOT QUIET");return;
        }
        usb_bank_ble_tick();fm1_wdt_feed();fm1_delay_ms(2);
    }
    if(!usb_bank_host){
    f=irq_save();
    usb_bank_host=1;
    usb_detach();usb.config=0;usb.replug=0;
    mo_r=mo_w;usb.sx_on=usb.rx_pend=0;
#if FELUCCA_OTA
    so_r=so_w;sx_collect=sx_ready=0;
#endif
#if FELUCCA_UAC
    uac_stream(0);
#if defined(UAC_UIN)
    uin_stream(0);
#endif
#endif
    irq_restore(f);
    }
    usb_bank_browse();
    /* Keep the SIE in host mode between bank changes. Audio, TRS and BLE
     * are independent of host ownership; the modal input lock ends here. */
    fm1_input_edges(0);enc_drop();
    f=irq_save();
    usb_bank_active=0;
    irq_restore(f);
    ud_auto_hold();ud_ui_dirty=1;ui.force=1;
}
