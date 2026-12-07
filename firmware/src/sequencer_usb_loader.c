/* SPDX-License-Identifier: GPL-3.0-only
 * Exclusive startup mode: normal USB device, BLE, audio and core 1 are not
 * started. Never write the USB stick or change any sequence/kit record.
 */
#include "sequencer_usb_host.h"
#include "sequencer_usb_bank.h"
#define USB_BANK_CATALOG 512u
_Static_assert(sizeof udw_data>=USB_BANK_CATALOG*sizeof(sqfat_entry_t),"USB catalog scratch");
static int usb_bank_read(void *ctx,uint32_t lba){(void)ctx;return us_read(lba);}
static int usb_bank_erase(void *ctx,uint32_t addr){(void)ctx;int rc=st_erase(addr);fm1_wdt_feed();return rc;}
static int usb_bank_prog(void *ctx,uint32_t addr,const void *p,uint32_t n){(void)ctx;int rc=st_prog(addr,p,n);fm1_wdt_feed();return rc;}
static void usb_bank_halt(const char *msg){
    fm1_usb_host_off();lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);us_line(3,msg,T_TEXT);
    us_line(8,"POWER OFF / ON TO EXIT",T_TEXT);bootguard.pending=0;
    for(;;){fm1_wdt_feed();fm1_delay_ms(20);}
}
static uint32_t usb_bank_keys(void){fm1_input_scan();fm1_wdt_feed();fm1_delay_ms(10);return fm1_in.buttons;}
static void usb_bank_release(void){while(usb_bank_keys()){}}
static void usb_bank_start(void){
    uint32_t up=1u<<panel.btn[B_OCTUP],down=1u<<panel.btn[B_OCTDN];
    /* OCT+ alone, sampled before audio/USB device interrupts start. */
    for(unsigned i=0;i<8;i++)usb_bank_keys();
    if(fm1_in.buttons!=up||bootguard.failed)return;
    bootguard.pending=0;
    lcd_fill(0,0,240,240,T_BG);us_line(0,"USB SAMPLE LOADER",T_VALUE);
    if(!flash_ok||!ud_layout_ready)usb_bank_halt("STORAGE LOCKED");
    usb_bank_release();
    if(us_mount())usb_bank_halt(us_err);
    sqfat_t fat={us_blocks,0,0,0,0,0,0,us_sec,usb_bank_read,0};
    if(sf_mount(&fat))usb_bank_halt("FAT32 REQUIRED");
    sqfat_entry_t *entries=(sqfat_entry_t *)udw_data;
    uint32_t count=0,sel=0,old=~0u,prior=0;
    int rc=sf_dir(&fat,fat.root,entries,USB_BANK_CATALOG,&count,0,0);
    if(rc||!count)usb_bank_halt(rc==-3?"TOO MANY COLLECTIONS":rc==-2?"DUPLICATE FOLDER ID":rc?"DIRECTORY ERROR":"NO COLLECTIONS");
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
        if(press&down)usb_bank_halt("CANCELLED");
        if(press&up)break;
    }
    uint32_t file=0,size=0;
    if(sf_dir(&fat,entries[sel].cluster,0,0,&count,&file,&size)||!file)usb_bank_halt("BANK.SMP NOT FOUND");
    sqfat_file_t v={&fat,file,file,0,size};uint8_t *h=udw_verify;
    if(sq_usb_header(&v,h))usb_bank_halt("INVALID BANK.SMP");
    lcd_fill(0,0,240,240,T_BG);us_line(0,"REPLACE ALL 16 SAMPLES?",T_VALUE);
    us_line(3,"KITS / SEQUENCES KEPT",T_TEXT);us_line(5,"OCT+ CONFIRM",T_TEXT);us_line(6,"OCT- CANCEL",T_TEXT);
    usb_bank_release();
    for(;;){uint32_t k=usb_bank_keys();if(k&down)usb_bank_halt("CANCELLED");if(k==up)break;}
    usb_bank_release();
    lcd_fill(0,0,240,240,T_BG);us_line(0,"CHECKING / WRITING",T_VALUE);us_line(4,"DO NOT UNPLUG",T_TEXT);
    /* No audio or MIDI has started; sample partition only. Existing storage
     * map checks remain active. Preflight CRC is in smp_commit. */
    ud_smp_flash_busy=1;ud_smp_write_target=0;udl_io=4;
    memset(&ud_smp_bank,0,sizeof ud_smp_bank);
    const smp_io_t io={ud_smp_boot_read,usb_bank_erase,usb_bank_prog,0};
    rc=smp_commit(&io,h,sq_usb_source,&v,smp_get32(h+16),1);
    udl_io=0;ud_smp_write_target=255;ud_smp_flash_busy=0;
    usb_bank_halt(rc?"LOAD FAILED / RETRY":"BANK VERIFIED");
}
