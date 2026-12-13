/* SPDX-License-Identifier: GPL-3.0-only
 * Exclusive startup mode: normal USB device, BLE, audio and core 1 are not
 * started. Never write the USB stick or change any sequence/kit record.
 */
#include "sequencer_usb_host.h"
#include "sequencer_usb_bank.h"
#define USB_BANK_CATALOG 512u
_Static_assert(sizeof udw_data>=USB_BANK_CATALOG*sizeof(sqfat_entry_t),"USB catalog scratch");
static int usb_bank_read(void *ctx,uint32_t lba){(void)ctx;return us_read(lba);}
static uint32_t usb_bank_keys(void){fm1_input_scan();fm1_wdt_feed();fm1_delay_ms(10);return fm1_in.buttons;}
static void usb_bank_release(void){while(usb_bank_keys()){}}
/* Startup only: no audio ISR or secondary core has started yet. Close any
 * incomplete transaction before returning to the ordinary initialization.
 * Disconnect the powered host adapter BEFORE enabling USB device mode. */
static void usb_bank_finish(const char *msg){
    udw_close();panic_all_req=0;
    fm1_usb_host_off();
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
static void usb_bank_start(void){
    uint32_t up=1u<<panel.btn[B_OCTUP],down=1u<<panel.btn[B_OCTDN];
    /* OCT+ alone, sampled before audio/USB device interrupts start. */
    for(unsigned i=0;i<8;i++)usb_bank_keys();
    if(fm1_in.buttons!=up||bootguard.failed)return;
    bootguard.pending=0;
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);
    if(!flash_ok||!ud_layout_ready){usb_bank_finish("STORAGE LOCKED");return;}
    usb_bank_release();
    /* Retry only enumeration, never a destructive bank write. */
    int mounted=-1;
    for(unsigned attempt=0;attempt<3;attempt++){
        mounted=us_mount();
        if(!mounted)break;
        fm1_usb_host_off();us_wait_ms(250);
    }
    if(mounted){usb_bank_finish(us_err);return;}
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,usb_bank_read,0};
    if(sf_mount(&fat)){usb_bank_finish("FAT32 REQUIRED");return;}
    sqfat_entry_t *entries=(sqfat_entry_t *)udw_data;
    uint32_t count=0,sel=0,old=~0u,prior=0;
    int rc=sf_dir(&fat,fat.root,entries,USB_BANK_CATALOG,&count,0,0);
    if(rc||!count){usb_bank_finish(rc==-3?"TOO MANY COLLECTIONS":rc==-2?"DUPLICATE FOLDER ID":rc?"DIRECTORY ERROR":"NO COLLECTIONS");return;}
    for(;;){
        if(old!=sel){
            char b[24];lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);
            fmt_int(b,(int32_t)count);us_line(1,b,T_TEXT);
            uint32_t first=(sel/7)*7;
            for(uint32_t i=first;i<count&&i<first+7;i++){fmt_int(b,(int32_t)entries[i].id);us_line(2+i-first,b,i==sel?T_VALUE:T_TEXT);}
            us_line(9,"PRESET / OCT+ LOAD",T_TEXT);us_line(10,"OCT- EXIT",T_TEXT);old=sel;
        }
        uint32_t k=usb_bank_keys(),press=k&~prior;prior=k;
        int32_t d=panel_enc(EN_PRESET);if(d)sel=clamp((int32_t)sel+d,0,(int32_t)count-1);
        if(press&down){usb_bank_finish("CANCELLED");return;}
        if(press&up)break;
    }
    uint32_t file=0,size=0;
    if(sf_dir(&fat,entries[sel].cluster,0,0,&count,&file,&size)||!file){usb_bank_finish("BANK.SMP NOT FOUND");return;}
    sqfat_file_t v={&fat,file,file,0,size};uint8_t *h=udw_verify;
    if(sq_usb_header(&v,h)){usb_bank_finish("INVALID BANK.SMP");return;}
    lcd_fill(0,0,240,240,T_BG);us_line(0,"REPLACE ALL 16 SAMPLES?",T_VALUE);
    us_line(3,"KITS / SEQUENCES KEPT",T_TEXT);us_line(5,"OCT+ CONFIRM",T_TEXT);us_line(6,"OCT- CANCEL",T_TEXT);
    usb_bank_release();
    for(;;){uint32_t k=usb_bank_keys();if(k&down){usb_bank_finish("CANCELLED");return;}if(k==up)break;}
    usb_bank_release();
    lcd_fill(0,0,240,240,T_BG);us_line(0,"CHECKING / WRITING",T_VALUE);us_line(4,"DO NOT UNPLUG",T_TEXT);
    /* Fully verify the external file before invoking the same bounded
     * sample transfer used by the Web Library. No duplicate flash writer. */
    uint8_t header[SMP_HEADER],chunk[UDW_CHUNK],req[UDW_REPLY],out[UDW_REPLY];
    memcpy(header,h,SMP_HEADER);
    uint32_t crc=~0u;
    for(uint32_t off=SMP_HEADER;off<size;){
        uint32_t z=size-off;if(z>sizeof chunk)z=sizeof chunk;
        if(sf_file(&v,off,chunk,z)){usb_bank_finish("BANK READ ERROR");return;}
        crc=smp_crc_add(crc,chunk,z);off+=z;
    }
    if(~crc!=smp_get32(header+16)){usb_bank_finish("BANK CRC ERROR");return;}
    /* Verify the header again immediately before writing and stream
     * the exact preflighted header. Payload CRC is rechecked by COMMIT. */
    if(sq_usb_header(&v,h)||memcmp(h,header,SMP_HEADER)){usb_bank_finish("BANK CHANGED");return;}
    if(udw_smp_select(udw_data,&rc)){usb_bank_finish("STORAGE ERROR");return;}
    req[0]=UDW_SMP_PREPARE;udw_p32(req+1,smp_get32(udw_data+SMP_HEADER_CRC));req[6]=0x59;
    out[1]=UDL_INVALID;
    if(udw_sample_reply(req,7,out,0,1)!=4||out[1]){usb_bank_finish("STORAGE LOCKED");return;}
    /* Startup has no ISR/voices, hence there is nothing to panic. */
    panic_all_req=0;
    uint32_t token=udw_u14(out+2);
    for(uint32_t off=0;off<size;){
        uint32_t z=(off<SMP_HEADER?SMP_HEADER:size)-off;if(z>sizeof chunk)z=sizeof chunk;
        if(off<SMP_HEADER)memcpy(chunk,header+off,z);
        else if(sf_file(&v,off,chunk,z)){usb_bank_finish("LOAD FAILED / RETRY");return;}
        req[0]=UDW_SMP_PUT;udw_p14(req+1,token);udw_p32(req+3,off);req[8]=z;
        uint32_t n=9+udw_pack(chunk,z,req+9);out[1]=UDL_INVALID;
        if(udw_sample_reply(req,n,out,0,1)!=9||out[1]){usb_bank_finish("LOAD FAILED / RETRY");return;}
        off+=z;
    }
    req[0]=UDW_SMP_COMMIT;udw_p14(req+1,token);req[3]=0x59;out[1]=UDL_INVALID;
    rc=udw_sample_reply(req,4,out,0,1)!=7||out[1];
    usb_bank_finish(rc?"LOAD FAILED / RETRY":"BANK VERIFIED");
}
