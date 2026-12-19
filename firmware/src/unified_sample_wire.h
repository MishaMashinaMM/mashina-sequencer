/* SPDX-License-Identifier: GPL-3.0-only
 * Included by unified_wire.c. Stream a complete SMP4 bank via the existing
 * bounded USB session. No full-bank RAM allocation or raw flash commands.
 * Header and page buffers reuse the existing kit transfer buffers.
 * Single-bank writes mute and detach playback before the first erase;
 * publish only a fully verified collection.
 */
static const uint8_t udw_smp_target=0;
static uint32_t udw_smp_seq,udw_smp_crc;
_Static_assert(UDS_BYTES>=SMP_HEADER+SMP_PAGE+UDW_CHUNK,"sample transfer scratch");
static int udw_smp_select(uint8_t *h,int *bank)
{
    if(!flash_ok||!ud_layout_ready)return UDL_LOCKED;
    int error=0;const smp_io_t io={ud_smp_boot_read,0,0,&error};
    *bank=smp_current(&io,h);
    if(error)return UDL_IO;
    if(*bank<0)memcpy(h,ud_smp_empty_header,SMP_HEADER);
    return UDL_OK;
}
static int udw_smp_flash(uint32_t logical,const uint8_t *src,uint32_t n)
{
    /* Recheck quiet state under the same IRQ/core parking used by storage.
     * New MIDI hits are blocked during each flash operation. */
    uint32_t f=irq_save();
    if(udl_io||ud_store_req||ud_save_quiet||!ud_smp_flash_busy||panic_all_req||!udl_write_enabled()){
        irq_restore(f);return UDL_LOCKED;
    }
    ud_smp_write_target=0;udl_io=4;
    irq_restore(f);
    uint32_t addr=smp_address(udw_smp_target,logical);
    int rc=src?st_prog(addr,src,n):st_erase(addr);
    f=irq_save();udl_io=0;ud_smp_write_target=255u;irq_restore(f);
    fm1_wdt_feed();
    if(rc)return UDL_IO;
    if(src&&(st_read(addr,udw_verify,n)||memcmp(src,udw_verify,n)))return UDL_IO;
    return UDL_OK;
}
static int udw_smp_page(uint32_t logical,uint32_t n)
{
    int rc=0;
    if(!(logical%SMP_SECTOR))rc=udw_smp_flash(logical,0,SMP_SECTOR);
    if(!rc)rc=udw_smp_flash(logical,udw_data+SMP_HEADER,n);
    return rc;
}
static __attribute__((noinline)) uint32_t udw_sample_reply(const uint8_t *a,uint32_t n,uint8_t *out,uint32_t now,uint32_t link)
{
    const uint32_t op=a[0];
    if(op==UDW_SMP_READ&&n==1){
        udw_close();int bank,rc=udw_smp_select(udw_data,&bank);
        out[1]=(uint8_t)rc;if(rc)return 2;
        uint32_t token=udw_open(3,0,0,now,link);
        udw.id=bank<0?255u:(uint8_t)bank;
        udw.len=SMP_HEADER+smp_get32(udw_data+12);
        udw_p14(out+2,token);udw_p32(out+4,udw.len);
        udw_p32(out+9,smp_get32(udw_data+SMP_HEADER_CRC));
        out[14]=0;return 15;
    }
    if(op==UDW_SMP_PREPARE){
        udw_close();
        /* Explicit confirmation also authorizes reclaim of retired sectors
         * on first use. No erase until complete metadata validates. */
        if(n!=7||a[5]>15||a[6]!=0x59)return 2;
        if(!flash_ok||!ud_layout_ready||ud_store_req||ud_save_quiet||udl_io){out[1]=UDL_LOCKED;return 2;}
        int bank,rc=udw_smp_select(udw_data,&bank);
        out[1]=(uint8_t)rc;if(rc)return 2;
        if(udw_u32(a+1)!=smp_get32(udw_data+SMP_HEADER_CRC)){out[1]=UDW_STALE;return 2;}
        udw_smp_seq=bank<0?1u:smp_get32(udw_data+8)+1u;
        uint32_t token=udw_open(4,0,0,now,link);
        udw.len=SMP_HEADER;udw_smp_crc=~0u;
        uint32_t f=irq_save();ud_smp_flash_busy=1;panic_all_req=1;memset(abuf,0,sizeof abuf);irq_restore(f);ui.force=1;
        udw_p14(out+2,token);return 4;
    }
    if(n<3||!udw.mode||udw_u14(a+1)!=udw.token){out[1]=UDW_SESSION;return 2;}
    udw.deadline=now+UDW_TTL;
    if(op==UDW_SMP_READY&&udw.mode==4&&n==3){
        out[1]=UDL_OK;out[2]=!panic_all_req&&!ud_awake(&ud_device)&&udl_write_enabled();return 3;
    }
    if(op==UDW_SMP_GET&&udw.mode==3&&n==9){
        uint32_t off=udw_u32(a+3),count=a[8];
        if(a[7]>15||!count||count>UDW_CHUNK||off!=udw.pos||off>=udw.len||count>udw.len-off)return 2;
        if(udw.id==255u)memcpy(udw_verify,ud_smp_empty_header+off,count);
        else{
            const smp_io_t io={ud_smp_boot_read,0,0,0};
            if(smp_read(&io,udw.id,off,udw_verify,count)){udw_close();out[1]=UDL_IO;return 2;}
        }
        udw.pos+=count;out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p32(out+4,off);out[9]=count;
        return 10+udw_pack(udw_verify,count,out+10);
    }
    if(op==UDW_SMP_PUT&&udw.mode==4&&n>=9){
        uint32_t off=udw_u32(a+3),count=a[8];
        uint8_t *chunk=udw_data+SMP_HEADER+SMP_PAGE;
        /* Sender splits at header boundary, and never sends beyond length. */
        if(a[7]>15||!count||count>UDW_CHUNK||off!=udw.pos||off>=udw.len||count>udw.len-off||
           !udw_unpack(a+9,n-9,chunk,count)){udw_close();return 2;}
        int rc=0;
        if(off<SMP_HEADER){
            memcpy(udw_data+off,chunk,count);udw.pos+=count;
            if(udw.pos==SMP_HEADER){
                if(memcmp(udw_data,SMP_MAGIC,4)||smp_get32(udw_data+4)!=SMP_VERSION||
                   smp_get32(udw_data+8)!=0u||!smp_metadata_valid(udw_data)||
                   smp_get32(udw_data+SMP_HEADER_CRC)!=~smp_crc_add(~0u,udw_data,SMP_HEADER_CRC)){
                    udw_close();return 2;
                }
                udw.len=SMP_HEADER+smp_get32(udw_data+12);
                /* Detach before erasing ANY byte. No sample voice can
                 * retain a pointer to overwritten data, even on abort. */
                uint32_t f=irq_save();
                if(panic_all_req||ud_awake(&ud_device)){irq_restore(f);udw_close();out[1]=UDL_LOCKED;return 2;}
                memset(&ud_smp_bank,0,sizeof ud_smp_bank);irq_restore(f);
                rc=udw_smp_flash(0,0,SMP_SECTOR);
            }
        }else{
            udw_smp_crc=smp_crc_add(udw_smp_crc,chunk,count);
            for(uint32_t i=0;i<count&&!rc;){
                uint32_t pos=udw.pos%SMP_PAGE,k=SMP_PAGE-pos;
                if(k>count-i)k=count-i;
                memcpy(udw_data+SMP_HEADER+pos,chunk+i,k);udw.pos+=k;i+=k;
                if(!(udw.pos%SMP_PAGE)||udw.pos==udw.len)
                    rc=udw_smp_page(udw.pos-1u-(udw.pos-1u)%SMP_PAGE,pos+k);
            }
        }
        if(rc){udw_close();out[1]=(uint8_t)rc;return 2;}
        out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p32(out+4,udw.pos);return 9;
    }
    if(op==UDW_SMP_COMMIT&&udw.mode==4&&n==4&&a[3]==0x59){
        /* Consume session even on failure. Header must be complete. */
        uint32_t len=udw.len,pos=udw.pos;
        if(pos<SMP_HEADER||pos!=len||~udw_smp_crc!=smp_get32(udw_data+16)){
            udw_close();out[1]=UDW_CRC;return 2;
        }
        /* Read every programmed byte from NOR before publishing the header. */
        const smp_io_t io={ud_smp_boot_read,0,0,0};
        uint32_t crc=~0u;
        for(uint32_t at=SMP_HEADER;at<len;){
            uint32_t k=len-at;if(k>SMP_PAGE)k=SMP_PAGE;
            if(smp_read(&io,udw_smp_target,at,udw_verify,k)){udw_close();out[1]=UDL_IO;return 2;}
            crc=smp_crc_add(crc,udw_verify,k);at+=k;
        }
        if(~crc!=smp_get32(udw_data+16)){udw_close();out[1]=UDW_CRC;return 2;}
        smp_put32(udw_data+8,udw_smp_seq);
        smp_put32(udw_data+SMP_HEADER_CRC,~smp_crc_add(~0u,udw_data,SMP_HEADER_CRC));
        int rc=0;
        for(uint32_t at=SMP_PAGE;at<SMP_HEADER&&!rc;at+=SMP_PAGE)rc=udw_smp_flash(at,udw_data+at,SMP_PAGE);
        if(!rc)rc=udw_smp_flash(0,udw_data,SMP_PAGE);
        if(!rc&&(!smp_valid(&io,0,udw_verify)||memcmp(udw_verify,udw_data,SMP_HEADER)))rc=UDL_IO;
        if(!rc)ud_smp_bind(udw_data);
        udw_close();out[1]=(uint8_t)rc;if(rc)return 2;
        udw_p32(out+2,smp_get32(udw_data+SMP_HEADER_CRC));return 7;
    }
    return 2;
}
