/* SPDX-License-Identifier: GPL-3.0-only
 * MASHINA DRUMS protocol, SysEx F0 7D 46 4C 6E <args> F7.
 * One bounded session, sequential upload, CRC32 and compare-before-write.
 * Current performance writes affect RAM only; persistent slot/project writes are
 * quiet-only. No raw flash, settings or pairing access.
 */
#if FELUCCA_UNIFIED_DRUMS && FELUCCA_FLASH
#define UDW_CMD 110u
#define UDW_CHUNK 112u /* 128 encoded bytes; under existing USB ring */
#define UDW_REPLY 144u
#define UDW_TTL 15000u
enum { UDW_CAP,UDW_READ,UDW_GET,UDW_PREPARE,UDW_PUT,UDW_COMMIT,UDW_ABORT,UDW_SMP_CAP,UDW_SMP_READ,UDW_SMP_GET,UDW_SMP_PREPARE,UDW_SMP_PUT,UDW_SMP_COMMIT,UDW_SMP_READY };
enum { UDW_CURRENT,UDW_KIT,UDW_PROJECT };
enum { UDW_STALE=7,UDW_SESSION=8,UDW_CRC=9 };
static uint8_t udw_data[UDS_BYTES] __attribute__((section(".pool"),aligned(4)));
static uint8_t udw_verify[UDS_BYTES] __attribute__((section(".pool"),aligned(4)));
static struct {
    uint32_t deadline,expected,desired,link;
    uint16_t token,seq;
    uint32_t len,pos;
    uint8_t mode,kind,id,allow;
} udw;
static uint32_t udw_u14(const uint8_t *p){return p[0]|(uint32_t)p[1]<<7;}
static uint32_t udw_u32(const uint8_t *p)
{return p[0]|(uint32_t)p[1]<<7|(uint32_t)p[2]<<14|(uint32_t)p[3]<<21|(uint32_t)p[4]<<28;}
static void udw_p14(uint8_t *p,uint32_t n){p[0]=n&127u;p[1]=(n>>7)&127u;}
static void udw_p32(uint8_t *p,uint32_t n){for(uint32_t i=0;i<5;i++){p[i]=n&127u;n>>=7;}}
static uint32_t udw_size(uint32_t kind,uint32_t id)
{
    if(kind==UDW_CURRENT&&!id)return UDS_BYTES;
    if(kind==UDW_KIT&&id<UDL_SLOTS)return UDL_REC;
    if(kind==UDW_PROJECT&&id<UDL_PROJ_COUNT)return UDL_PROJ_REC;
    return 0;
}
static uint32_t udw_pack(const uint8_t *p,uint32_t n,uint8_t *out)
{
    uint32_t k=0;
    while(n){uint32_t m=n>7?7:n,h=k++;out[h]=0;
        for(uint32_t j=0;j<m;++j){out[h]|=(*p>>7)<<j;out[k++]=*p++&127u;}
        n-=m;
    }
    return k;
}
static int udw_unpack(const uint8_t *p,uint32_t n,uint8_t *out,uint32_t count)
{
    if(n!=count+(count+6u)/7u)return 0;
    while(count){uint32_t m=count>7?7:count,mask=*p++;
        if(mask>>m)return 0;
        for(uint32_t j=0;j<m;++j)*out++=*p++|(((mask>>j)&1u)<<7);
        count-=m;
    }
    return 1;
}
/* Read logical records, including exact zero bytes for genuinely empty
 * slots. Errors are NOT converted to empty backup records. */
static int udw_read_record(uint32_t kind,uint32_t id,uint8_t *out)
{
    if(!udw_size(kind,id))return UDL_INVALID;
    if(kind==UDW_CURRENT){
        uds_pack();
        memcpy(out,ud_store_wire,UDS_BYTES);return UDL_OK;
    }
    if(!flash_ok||!ud_layout_ready)return UDL_LOCKED;
    int rc=kind==UDW_KIT?udl_slot_read(id,out):udl_project_read(id/4,id%4,out);
    return rc==UDL_EMPTY?UDL_OK:rc;
}
static void sqw_close(void);
static uint32_t sqw_reply(const uint8_t *,uint32_t,uint8_t *,uint32_t,uint32_t);
static void udw_close(void){
    if(udw.mode>=5)sqw_close();
    if(udw.mode==4){uint32_t f=irq_save();ud_smp_flash_busy=0;irq_restore(f);ui.force=1;}
    udw.mode=0;udw.pos=0;
}
static void udw_expire(uint32_t now){if(udw.mode&&(int32_t)(now-udw.deadline)>=0)udw_close();}
static int udw_auto_busy(void){return udw.mode&&(int32_t)(fm1_ms-udw.deadline)<0;}
static uint32_t udw_open(uint32_t mode,uint32_t kind,uint32_t id,uint32_t now,uint32_t link)
{
    udw.seq=(udw.seq+1u)&16383u;if(!udw.seq)udw.seq=1;
    udw.token=udw.seq;udw.mode=(uint8_t)mode;udw.kind=(uint8_t)kind;udw.id=(uint8_t)id;
    udw.len=udw_size(kind,id);udw.pos=0;udw.deadline=now+UDW_TTL;udw.link=link;
    return udw.token;
}
#if UD_SMP
#include "unified_sample_wire.h"
#endif
static uint32_t udw_reply(const uint8_t *a,uint32_t n,uint8_t *out,uint32_t now,uint32_t link)
{
    /* No automatic flash checkpoint during a Web Library transfer. */
    ud_auto_hold();
    uint32_t op=n?a[0]:127u;
    out[0]=(uint8_t)op;out[1]=UDL_INVALID;
    if(ud_store_pending()||sq_store_busy()){out[1]=UDL_LOCKED;return 2;}
    for(uint32_t i=0;i<n;++i)if(a[i]&128u){udw_close();return 2;}
    if(udw.mode&&((int32_t)(now-udw.deadline)>=0||udw.link!=link))udw_close();
    if(op>=14u&&op<=21u)return sqw_reply(a,n,out,now,link);
    if(op==UDW_CAP&&n==1){
        out[1]=UDL_OK;out[2]='D';out[3]='R';out[4]=6;
        out[5]=UDL_USER;out[6]=UDL_LIBRARY;out[7]=0;out[8]=0;
        out[9]=UDW_CHUNK;out[10]=flash_ok&&ud_layout_ready;
        udw_p14(out+11,UDL_REC);udw_p14(out+13,UDS_BYTES);udw_p14(out+15,0);
        return 17;
    }
#if UD_SMP
    if(op==UDW_SMP_CAP&&n==1){
        out[1]=UDL_OK;out[2]=3;out[3]=SMP_SLOTS;out[4]=flash_ok&&ud_layout_ready;
        udw_p32(out+5,SMP_DATA_BYTES);return 10;
    }
    if(op>=UDW_SMP_READ&&op<=UDW_SMP_READY)return udw_sample_reply(a,n,out,now,link);
#endif
    if(op==UDW_READ){
        udw_close();
        if(n!=3||!udw_size(a[1],a[2]))return 2;
        int rc=udw_read_record(a[1],a[2],udw_data);out[1]=(uint8_t)rc;
        if(rc)return 2;
        uint32_t token=udw_open(1,a[1],a[2],now,link);
        udw_p14(out+2,token);udw_p14(out+4,udw.len);udw_p32(out+6,ud_crc(udw_data,udw.len));
        return 11;
    }
    if(op==UDW_PREPARE){
        udw_close();
        /* [op,kind,id,allow-reference-replace,expected CRC5,new CRC5] */
        if(n!=14||!udw_size(a[1],a[2])||a[3]>1||a[8]>15||a[13]>15)return 2;
        if(a[1]!=UDW_CURRENT&&!udl_write_enabled()){out[1]=UDL_LOCKED;return 2;}
        int rc=udw_read_record(a[1],a[2],udw_verify);out[1]=(uint8_t)rc;
        if(rc)return 2;
        uint32_t len=udw_size(a[1],a[2]),expected=udw_u32(a+4);
        if(ud_crc(udw_verify,len)!=expected){out[1]=UDW_STALE;return 2;}
        uint32_t token=udw_open(2,a[1],a[2],now,link);
        udw.expected=expected;udw.desired=udw_u32(a+9);udw.allow=a[3];
        udw_p14(out+2,token);udw_p14(out+4,len);return 6;
    }
    if(n<3||!udw.mode||udw_u14(a+1)!=udw.token){out[1]=UDW_SESSION;return 2;}
    udw.deadline=now+UDW_TTL;
    if(op==UDW_ABORT&&n==3){udw_close();out[1]=UDL_OK;return 2;}
    if(op==UDW_GET&&udw.mode==1&&n==6){
        uint32_t off=udw_u14(a+3),count=a[5];
        if(!count||count>UDW_CHUNK||off>=udw.len||count>udw.len-off)return 2;
        out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p14(out+4,off);out[6]=count;
        return 7+udw_pack(udw_data+off,count,out+7);
    }
    if(op==UDW_PUT&&udw.mode==2&&n>=6){
        uint32_t off=udw_u14(a+3),count=a[5];
        if(!count||count>UDW_CHUNK||off!=udw.pos||count>udw.len-off||
           !udw_unpack(a+6,n-6,udw_data+off,count)){udw_close();return 2;}
        udw.pos+=count;out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p14(out+4,udw.pos);return 6;
    }
    if(op==UDW_COMMIT&&udw.mode==2&&n==4&&a[3]==0x59){
        uint32_t kind=udw.kind,id=udw.id,len=udw.len,allow=udw.allow;
        int rc=UDL_INVALID;
        /* Every commit attempt consumes the session. No blind retries. */
        udw.mode=0;
        if(udw.pos!=len||ud_crc(udw_data,len)!=udw.desired){out[1]=UDW_CRC;return 2;}
        rc=udw_read_record(kind,id,udw_verify);if(rc){out[1]=(uint8_t)rc;return 2;}
        if(ud_crc(udw_verify,len)!=udw.expected){out[1]=UDW_STALE;return 2;}
        if(kind==UDW_CURRENT){
            memcpy(ud_store_wire,udw_data,UDS_BYTES);
            if(!uds_validate())rc=UDL_INVALID;
            else if(sq_running||sq_live_on)rc=UDL_LOCKED;
            else rc=uds_apply()?UDL_OK:UDL_INVALID;
        }else if(kind==UDW_KIT){
            /* Panel ERASE detaches the live track itself. A remote delete
             * must not leave a stale live association if the device changed
             * since the browser's preflight. Restore/reassign RAM first. */
            rc=UDL_OK;
            if(!udw_data[0])for(uint32_t t=0;t<UD_TRACKS;++t)
                if(ud_device.kit_ref[t]==id+1u){rc=UDL_REFERENCED;break;}
            if(!rc)rc=udl_slot_write(id,udw_data,allow);
        }else rc=udl_project_write(id/4,id%4,udw_data);
        if(!rc){
            rc=udw_read_record(kind,id,udw_verify);
            if(!rc&&memcmp(udw_verify,udw_data,len))rc=UDL_IO;
        }
        out[1]=(uint8_t)rc;if(rc)return 2;
        udw_p32(out+2,ud_crc(udw_verify,len));return 7;
    }
    return 2;
}
#endif
