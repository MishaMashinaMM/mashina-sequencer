/* SPDX-License-Identifier: GPL-3.0-only
 * MASHINA DRUMS complete-kit library, independent of legacy MPS2/LIB1.
 * Shared backend. Physical writes require a verified layout marker and a
 * quiet main-loop operation; no physical installer is generated.
 * No legacy project/preset conversion, and no changes to panel UI.
 *
 * A0000..B5FFF: 11 A/B banks, 3 complete kit records per bank, 32 addressable
 * slots (16 USER, 16 LIBRARY), one unused record in final bank.
 * CC000..CFFFF: current performance; D0000..D1FFF: second project A/B bank.
 * D6000..D7FFF: redundant layout ownership markers.
 * D8000..D9FFF: first A/B bank of 16 project sections.
 * DA000..DBFFF: existing current-kit store; untouched.
 */
#if FELUCCA_UNIFIED_DRUMS && FELUCCA_FLASH
#define UDL_BASE UD_KIT_BASE
#define UDL_BANKS UD_KIT_BANKS
#define UDL_PROJECT_BANK_ID 27u /* stable project-bank ID, independent of kit count */
#define UDL_USER UD_KIT_USER
#define UDL_LIBRARY UD_KIT_LIBRARY
#define UDL_SLOTS (UDL_USER+UDL_LIBRARY)
#define UDL_PER_BANK 3u
#define UDL_REC 1184u
#define UDL_BANK_BYTES (UDL_PER_BANK*UDL_REC)
#define UDL_PROJ_BASE 0xD8000u
#define UDL_PROJ_COUNT 32u
#define UDL_PROJ_REC (152u+UDS_CM_BYTES)
#define UDL_PROJ_HALF 8u
#define UDL_PROJ_BANK_COUNT 4u
#define UDL_PROJ_BANK2 28u
#define UDL_PROJ_BASE2 0xD0000u
#define UDL_PROJ_BYTES (UDL_PROJ_HALF*UDL_PROJ_REC)
#define UDL_NAME 16u
#define UDL_MAGIC 0x314C4455u /* UDL1 */
#define UDP_MAGIC 0x31504455u /* UDP1 */
#define UDL_VERSION 1u
_Static_assert(UDL_BASE+UDL_BANKS*2u*ST_SECTOR==UD_KIT_END,"kit reservation");
_Static_assert(UDL_PROJ_BASE+2u*ST_SECTOR==0xDA000u,"project reservation");
_Static_assert(UDL_SLOTS<=UDL_PER_BANK*UDL_BANKS,"kit count");
_Static_assert(UDL_BANK_BYTES<=ST_PAYLOAD_MAX&&UDL_PROJ_BYTES<=ST_PAYLOAD_MAX,"bank payload size");
_Static_assert(20u+UD_KIT_WIRE==UDL_REC,"kit record size");
enum { UDL_OK, UDL_INVALID, UDL_IO, UDL_EMPTY, UDL_REFERENCED, UDL_FOREIGN, UDL_LOCKED };
typedef struct {uint32_t magic,version,bank,seq,len,crc,header_crc;} udl_head_t;
_Static_assert(sizeof(udl_head_t)==28u,"commit header size");
/* One operation at a time, on main loop. Reuse existing flash scratch.
 * Never use st_buf as source to st_save_to (which rereads a sector). */
static uint8_t udl_entry[UDL_REC] __attribute__((section(".pool"),aligned(4)));
static uint8_t udl_project[UDL_PROJ_REC];

static uint32_t udl_address(uint32_t bank,uint32_t copy)
{
    if(bank>=UDL_PROJECT_BANK_ID&&bank<UDL_PROJECT_BANK_ID+UDL_PROJ_BANK_COUNT){static const uint32_t bases[]={0xD8000u,0xD0000u,0xD2000u,0xD4000u};return bases[bank-UDL_PROJECT_BANK_ID]+copy*ST_SECTOR;}
    return UDL_BASE+(bank*2u+copy)*ST_SECTOR;
}
static uint32_t udl_size(uint32_t bank){return (bank>=UDL_PROJECT_BANK_ID&&bank<UDL_PROJECT_BANK_ID+UDL_PROJ_BANK_COUNT)?UDL_PROJ_BYTES:UDL_BANK_BYTES;}
static uint32_t udl_magic(uint32_t bank){return (bank>=UDL_PROJECT_BANK_ID&&bank<UDL_PROJECT_BANK_ID+UDL_PROJ_BANK_COUNT)?UDP_MAGIC:UDL_MAGIC;}
static int udl_header(uint32_t bank,uint32_t copy,udl_head_t *h)
{
    if(st_read(udl_address(bank,copy),h,sizeof *h))return 0;
    return h->magic==udl_magic(bank)&&h->version==UDL_VERSION&&h->bank==bank&&
           h->len==udl_size(bank)&&h->header_crc==st_crc32(h,sizeof *h-4u);
}
static int udl_valid(uint32_t bank,uint32_t copy,udl_head_t *h)
{
    return udl_header(bank,copy,h)&&
           !st_read(udl_address(bank,copy)+ST_PAYLOAD_OFF,st_buf,h->len)&&st_crc32(st_buf,h->len)==h->crc;
}
static int udl_blank(uint32_t bank,uint32_t copy)
{
    uint8_t b[256];
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof b){
        if(st_read(udl_address(bank,copy)+off,b,sizeof b))return 0;
        for(uint32_t k=0;k<sizeof b;++k)if(b[k]!=255)return 0;
    }
    return 1;
}
/* First-use intent occupies otherwise unused header-page bytes. It is
 * not part of the committed header or any portable record. Old banks
 * remain readable. It distinguishes interrupted first writes from
 * unknown occupied sectors without accepting unknown data as empty. */
#define UDL_INTENT_OFF 32u
typedef struct {uint32_t magic,bank,len,crc;} udl_intent_t;
static udl_intent_t udl_intent(uint32_t bank)
{
    udl_intent_t m={0x31494455u,bank,udl_size(bank),0}; /* UDI1 */
    m.crc=st_crc32(&m,sizeof m-4u);return m;
}
static int udl_erased_bytes(const void *p,uint32_t n)
{
    const uint8_t *b=p;for(uint32_t i=0;i<n;++i)if(b[i]!=255u)return 0;
    return 1;
}
/* NOR program can only clear bits. A torn write is a superset of the
 * intended bits, not arbitrary corruption. */
static int udl_partial(const void *actual,const void *expected,uint32_t n)
{
    const uint8_t *a=actual,*e=expected;
    for(uint32_t i=0;i<n;++i)if((a[i]&e[i])!=e[i])return 0;
    return 1;
}
/* The intent lives in the OTHER copy while A is being written.
 * A retry can erase A again without losing the recovery evidence.
 * B must contain only this marker (or a torn program of it). */
static int udl_first_torn(uint32_t bank)
{
    uint32_t addr=udl_address(bank,1);
    uint8_t page[ST_PAYLOAD_OFF];udl_intent_t want=udl_intent(bank);
    if(!ud_layout_ready||st_read(addr,page,sizeof page))return 0;
    const uint8_t *marker=page+UDL_INTENT_OFF;
    if(udl_erased_bytes(marker,sizeof want)||!udl_partial(marker,&want,sizeof want))return 0;
    if(!udl_erased_bytes(page,UDL_INTENT_OFF)||
       !udl_erased_bytes(marker+sizeof want,sizeof page-UDL_INTENT_OFF-sizeof want))return 0;
    int complete=!memcmp(marker,&want,sizeof want);
    for(uint32_t off=ST_PAYLOAD_OFF;off<ST_SECTOR;off+=sizeof page){
        if(st_read(addr+off,page,sizeof page)||!udl_erased_bytes(page,sizeof page))return 0;
    }
    if(!complete)return udl_blank(bank,0);
    /* A valid committed header with a bad payload is corruption, not
     * an interrupted first save. Never expose that bank as empty. */
    udl_head_t h;
    if(st_read(udl_address(bank,0),&h,sizeof h))return 0;
    return !(h.magic==udl_magic(bank)&&h.version==UDL_VERSION&&h.bank==bank&&
             h.len==udl_size(bank)&&h.header_crc==st_crc32(&h,sizeof h-4u));
}
/* 0 = bank loaded (or initialized in RAM as empty); negative error.
 * Re-read winning payload after checking both copies. A damaged latest
 * copy never masks an older complete CRC-valid one. */
static int udl_read_bank(uint32_t bank,int *current,uint32_t *seq)
{
    udl_head_t a,b;
    int va=udl_valid(bank,0,&a),vb=udl_valid(bank,1,&b);
    if(!va&&!vb){
        if(!(udl_blank(bank,0)&&udl_blank(bank,1))&&!udl_first_torn(bank))return -UDL_FOREIGN;
        memset(st_buf,0,udl_size(bank));*current=-1;*seq=0;return 0;
    }
    *current=vb&&(!va||(b.seq!=a.seq&&b.seq-a.seq<0x80000000u))?1:0;
    udl_head_t h;
    if(!udl_valid(bank,(uint32_t)*current,&h))return -UDL_IO;
    *seq=h.seq;return 0;
}
/* Layout ownership is intentionally NOT inferred from blank sectors on
 * hardware. Enable only after a future explicit format/upgrade path.
 * The emulator exercises exactly the same transaction code. */
static int udl_write_enabled(void)
{
    return flash_ok&&ud_layout_ready&&!ud_awake(&ud_device)&&!fm1_in.notes&&!fm1_in.buttons&&mi_r==mi_w;
}
static int udl_write_bank(uint32_t bank,int current,uint32_t seq)
{
    if(!udl_write_enabled())return UDL_LOCKED;
    uint32_t next=current==0?1u:0u,addr=udl_address(bank,next),len=udl_size(bank);
    /* On first use udl_read_bank requires blank copies or a verified first-use intent.
     * After a valid commit reject unrelated inactive headers; a partially
     * erased/programmed known magic is recoverable. */
    uint32_t first;
    if(st_read(addr,&first,sizeof first))return UDL_IO;
    uint32_t magic=udl_magic(bank);
    if(current>=0&&((first&magic)!=magic))return UDL_FOREIGN;
    udl_head_t h={udl_magic(bank),UDL_VERSION,bank,seq+1u,len,st_crc32(st_buf,len),0};
    h.header_crc=st_crc32(&h,sizeof h-4u);
    udl_io=1;
    int rc=0;
    uint32_t witness=udl_address(bank,1)+UDL_INTENT_OFF;
    if(current<0){
        udl_intent_t intent=udl_intent(bank),check;
        rc=st_prog(witness,&intent,sizeof intent);
        if(!rc&&(st_read(witness,&check,sizeof check)||memcmp(&intent,&check,sizeof intent)))rc=1;
    }
    if(!rc)rc=st_erase(addr);
    if(!rc)for(uint32_t off=0;off<len;off+=256u){
        uint32_t n=len-off>256u?256u:len-off;
        if((rc=st_prog(addr+ST_PAYLOAD_OFF+off,st_buf+off,n)))break;
    }
    if(!rc)rc=st_prog(addr,&h,sizeof h);
    udl_io=0;
    ud_ui_meta_invalidate();
    if(rc)return UDL_IO;
    udl_head_t verify;
    if(!udl_valid(bank,next,&verify)||memcmp(&h,&verify,sizeof h))return UDL_IO;
    /* Retire first-use intent only after the committed header/payload
     * have verified. A failed retirement does not undo a valid commit. */
    if(current<0){uint32_t retired=0;udl_io=1;(void)st_prog(witness,&retired,sizeof retired);udl_io=0;}
    return UDL_OK;
}
static int udl_name_valid(const uint8_t *s)
{
    int nonempty=0,ended=0;
    for(uint32_t i=0;i<UDL_NAME;++i){
        uint8_t c=s[i];if(!c){ended=1;continue;}
        if(ended||c<32||c>126)return 0;
        nonempty|=c!=' ';
    }
    return nonempty;
}
static int udl_record_valid(const uint8_t *r)
{
    if(!r[0]){for(uint32_t i=1;i<UDL_REC;++i)if(r[i])return 0;return 1;}
    if(r[0]!=1||r[1]||r[2]||r[3]||!udl_name_valid(r+4))return 0;
    return !ud_kit_decode(&ud_store_stage,r+20,UD_KIT_WIRE);
}
#include "unified_factory.h"
static int udl_slot_read(uint32_t slot,uint8_t *out)
{
    if(slot>=UDL_SLOTS)return UDL_INVALID;
    int copy;uint32_t seq;
    int rc=udl_read_bank(slot/UDL_PER_BANK,&copy,&seq);
    if(rc)return -rc;
    const uint8_t *r=st_buf+(slot%UDL_PER_BANK)*UDL_REC;
    if(!udl_record_valid(r))return UDL_INVALID;
#if UD_CLASSIC
    /* Factory fallback only for a genuinely empty, validated record.
     * No writes, no boot-time migration, no loss of custom overrides. */
    if(!r[0]&&slot>=UDL_USER){udf_record(slot,out);return UDL_OK;}
#endif
    memcpy(out,r,UDL_REC);
    return r[0]?UDL_OK:UDL_EMPTY;
}
/* Project record: used, four zero-based kit slots (255 = unassigned), three reserved bytes,
 * 16-byte name, four independent 32-byte track metadata records. */
/* Use the project record's reserved bytes without changing its stride.
 * Header bytes 5..7 and each track's six spare bytes carry the extension.
 * Bytes 148..151 hold the optional EQ extension below. */
static void udl_fx_read(const uint8_t *r,uint8_t *b){
    uint32_t pos=0;for(uint32_t i=5;i<8;++i)b[pos++]=r[i];
    for(uint32_t t=0;t<UDS_RECORD_SLOTS;++t)for(uint32_t k=26;k<32&&pos<UDS_FX_BYTES;++k)b[pos++]=r[24+t*UDS_META+k];
}
static void udl_fx_write(uint8_t *r,const uint8_t *b){
    uint32_t pos=0;for(uint32_t i=5;i<8;++i)r[i]=b[pos++];
    for(uint32_t t=0;t<UDS_RECORD_SLOTS;++t)for(uint32_t k=26;k<32;++k)r[24+t*UDS_META+k]=pos<UDS_FX_BYTES?b[pos++]:0;
}
/* Optional section EQ: zero means the original flat/on defaults.
 * Marker A0/A1 records the enable bit; gains use signed dB + 15.
 * The record stride, slot map and layout compatibility marker stay intact.
 * Older builds cannot read nondefault EQ sections; do not downgrade
 * without restoring a pre-extension project backup. */
static int udl_eq_valid(const uint8_t *p)
{
    if(!(p[0]|p[1]|p[2]|p[3]))return 1;
    return (p[0]==0xA0u||p[0]==0xA1u)&&p[1]<=30u&&p[2]<=30u&&p[3]<=30u;
}
static void udl_eq_pack(uint8_t *p)
{
    memset(p,0,4);
    if(global_eq_on&&!global_eq_gain[0]&&!global_eq_gain[1]&&!global_eq_gain[2])return;
    p[0]=0xA0u|(uint8_t)!!global_eq_on;
    for(uint32_t k=0;k<3;++k)p[k+1]=(uint8_t)(clamp(global_eq_gain[k],-15,15)+15);
}
static void udl_eq_apply(const uint8_t *p)
{
    global_eq_on=p[0]?p[0]&1u:1u;
    for(uint32_t k=0;k<3;++k)global_eq_gain[k]=p[0]?(int32_t)p[k+1]-15:0;
}
static int udl_project_valid(const uint8_t *r)
{
    if(!r[0]){for(uint32_t i=1;i<UDL_PROJ_REC;++i)if(r[i])return 0;return 1;}
    if(r[0]!=1||!udl_name_valid(r+8)||r[2]!=255u||r[3]!=255u||r[4]!=255u)return 0;
    uint32_t assigned=0;
    for(uint32_t t=0;t<UD_TRACKS;++t){
        uint8_t m[UDS_META];memcpy(m,r+24+t*UDS_META,UDS_META);memset(m+26,0,6);
        if(!uds_meta_valid(m))return 0;
        if(r[1+t]==255u)continue;
        if(r[1+t]>=UDL_SLOTS)return 0;
        assigned++;
    }
    if(!assigned)return 0;
    if(!udl_eq_valid(r+148))return 0;
    uint8_t fx[UDS_FX_BYTES];udl_fx_read(r,fx);return uds_fx_decode(fx,0)&&uds_cm_valid(r+152);
}
static int udl_referenced(uint32_t slot,uint32_t *mask)
{
    *mask=0;if(slot>=UDL_SLOTS)return UDL_INVALID;
    for(uint32_t h=0;h<UDL_PROJ_BANK_COUNT;++h){
        int copy;uint32_t seq;int rc=udl_read_bank(UDL_PROJECT_BANK_ID+h,&copy,&seq);
        if(rc)return -rc;
        for(uint32_t i=0;i<UDL_PROJ_HALF;++i){
            const uint8_t *r=st_buf+i*UDL_PROJ_REC;
            if(!udl_project_valid(r))return UDL_INVALID;
            if(r[0])for(uint32_t t=0;t<UD_TRACKS;++t)
                if(r[1+t]==slot)*mask|=1u<<(h*UDL_PROJ_HALF+i);
        }
    }return UDL_OK;
}
/* Write/replace or clear a kit. All references are protected by default.
 * Caller must explicitly authorize replacement of a referenced kit; never
 * permit deleting one while a project still references it. */
static int udl_slot_write(uint32_t slot,const uint8_t *in,uint32_t allow_replace)
{
    if(slot>=UDL_SLOTS||allow_replace>1u||!udl_record_valid(in))return UDL_INVALID;
#if UD_CLASSIC
    /* Factory slots are never logically empty; an explicit zero record
     * cannot satisfy wire readback. Existing populated overrides work. */
    if(slot>=UDL_USER&&!in[0])return UDL_INVALID;
#endif
    if(!udl_write_enabled())return UDL_LOCKED;
    uint32_t refs;int rc=udl_referenced(slot,&refs);if(rc)return rc;
    if(refs&&(!allow_replace||!in[0]))return UDL_REFERENCED;
    uint32_t bank=slot/UDL_PER_BANK,seq;int copy;
    rc=udl_read_bank(bank,&copy,&seq);if(rc)return -rc;
    uint8_t *r=st_buf+(slot%UDL_PER_BANK)*UDL_REC;
    if(!memcmp(r,in,UDL_REC))return UDL_OK;
    memcpy(r,in,UDL_REC);
    return udl_write_bank(bank,copy,seq);
}
static int udl_project_read(uint32_t project,uint32_t section,uint8_t *out)
{
    if(project>=8||section>=4)return UDL_INVALID;
    uint32_t index=project*4+section;
    int copy;uint32_t seq;int rc=udl_read_bank(UDL_PROJECT_BANK_ID+index/UDL_PROJ_HALF,&copy,&seq);
    if(rc)return -rc;
    const uint8_t *r=st_buf+(index%UDL_PROJ_HALF)*UDL_PROJ_REC;
    if(!udl_project_valid(r))return UDL_INVALID;
    memcpy(out,r,UDL_PROJ_REC);return r[0]?UDL_OK:UDL_EMPTY;
}
static int udl_project_write(uint32_t project,uint32_t section,const uint8_t *in)
{
    if(project>=8||section>=4||!udl_project_valid(in))return UDL_INVALID;
    if(!udl_write_enabled())return UDL_LOCKED;
    if(in[0])for(uint32_t t=0;t<UD_TRACKS;++t){if(in[1+t]==255u)continue;int rc=udl_slot_read(in[1+t],udl_entry);if(rc)return rc;}
    uint32_t index=project*4+section,bank=UDL_PROJECT_BANK_ID+index/UDL_PROJ_HALF;
    int copy;uint32_t seq;int rc=udl_read_bank(bank,&copy,&seq);if(rc)return -rc;
    for(uint32_t i=0;i<UDL_PROJ_HALF;++i)if(!udl_project_valid(st_buf+i*UDL_PROJ_REC))return UDL_INVALID;
    uint8_t *r=st_buf+(index%UDL_PROJ_HALF)*UDL_PROJ_REC;
    if(!memcmp(r,in,UDL_PROJ_REC))return UDL_OK;
    memcpy(r,in,UDL_PROJ_REC);return udl_write_bank(bank,copy,seq);
}
static int udl_recall_track(uint32_t track,uint32_t slot)
{
    if(track>=UD_TRACKS)return UDL_INVALID;
    int rc=udl_slot_read(slot,udl_entry);if(rc)return rc;
    /* Decode before locking the audio IRQ. Preserve sounding snapshots:
     * new hits use recalled settings; existing tails finish normally. */
    if(ud_kit_decode(&ud_store_stage,udl_entry+20,UD_KIT_WIRE))return UDL_INVALID;
    uint32_t f=irq_save();ud_random_forget(&ud_device,track);*ud_track_kit(&ud_device,track)=ud_store_stage;ud_device.alt_phase[track]=0;ud_device.kit_ref[track]=slot+1;irq_restore(f);
    return UDL_OK;
}
static int udl_recall(uint32_t slot){return udl_recall_track(0,slot);}
static int udl_project_recall(uint32_t project,uint32_t section)
{
    int rc=udl_project_read(project,section,udl_project);
    if(rc)return rc;
    /* Stage all four portable kits and metadata before touching live state. */
    for(uint32_t t=0;t<UD_TRACKS;++t){
        uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        if(udl_project[1+t]==255u){
            /* Omitted tracks recall silent, rather than keeping a stale kit. */
            ud_init_kit(&ud_store_stage,UD_SMP_MODEL);
            for(uint32_t j=0;j<UD_PADS;++j)ud_store_stage.pad[j].enabled=0;
            ud_kit_pack(&ud_store_stage,p);ud_kit_finish(p);
        }else{
            rc=udl_slot_read(udl_project[1+t],udl_entry);if(rc)return rc;
            memcpy(p,udl_entry+20,UD_KIT_WIRE);
        }
        memcpy(p+UD_KIT_WIRE,udl_project+24+t*UDS_META,UDS_META);
    }
    uint32_t f=irq_save();ud_panic(&ud_device);
    memset(ud_device.live_rx,0,sizeof ud_device.live_rx);
    for(uint32_t t=0;t<UD_TRACKS;++t){
        const uint8_t *p=ud_store_wire+t*(UD_KIT_WIRE+UDS_META);
        ud_random_forget(&ud_device,t);
        ud_kit_decode(ud_track_kit(&ud_device,t),p,UD_KIT_WIRE);ud_device.alt_phase[t]=0;
        uds_meta_load(&ud_device.tracks[t],p+UD_KIT_WIRE);
        ud_device.kit_ref[t]=udl_project[1+t]==255u?0:udl_project[1+t]+1;
    }
    uint8_t fx[UDS_FX_BYTES];udl_fx_read(udl_project,fx);uds_fx_decode(fx,1);udl_eq_apply(udl_project+148);uds_cm_load(udl_project+152);ud_live_muted=0;
    irq_restore(f);return UDL_OK;
}
/* Panel capture is a reference operation, never a hidden multi-kit write.
 * Unassigned tracks are omitted; assigned kits must match their slots. */
static int udl_capture_project(uint32_t project,uint32_t section)
{
    ud_store_bad_track=0;
    if(project>=8||section>=4)return UDL_INVALID;
    int rc=udl_project_read(project,section,udl_project);
    if(rc!=UDL_OK&&rc!=UDL_EMPTY)return rc;
    if(rc==UDL_EMPTY){
        memset(udl_project,0,UDL_PROJ_REC);
        udl_project[8]='P';udl_project[9]='1'+project;udl_project[10]=':';udl_project[11]='A'+section;
    }
    udl_project[0]=1;udl_project[2]=udl_project[3]=udl_project[4]=255u;
    if(ud_store_name[0]){memset(udl_project+8,0,16);memcpy(udl_project+8,ud_store_name,16);}
    uint32_t assigned=0;
    for(uint32_t t=0;t<UD_TRACKS;++t){
        uint32_t ref=ud_device.kit_ref[t];
        if(!ref){udl_project[1+t]=255u;uds_meta_pack(&ud_device.tracks[t],udl_project+24+t*UDS_META);continue;}
        if(ref>UDL_SLOTS){ud_store_bad_track=t+1;return UDL_INVALID;}
        assigned++;
        rc=udl_slot_read(ref-1,udl_entry);if(rc){ud_store_bad_track=t+1;return rc;}
        uint32_t f=irq_save();ud_store_stage=*ud_track_kit(&ud_device,t);ud_random_original(&ud_device,t,&ud_store_stage);irq_restore(f);
        ud_kit_pack(&ud_store_stage,ud_store_wire);ud_kit_finish(ud_store_wire);
        if(memcmp(ud_store_wire,udl_entry+20,UD_KIT_WIRE)){ud_store_bad_track=t+1;return 10;} /* edited or overwritten kit */
        udl_project[1+t]=ref-1;uds_meta_pack(&ud_device.tracks[t],udl_project+24+t*UDS_META);
    }
    if(!assigned)return UDL_EMPTY;
    uint8_t fx[UDS_FX_BYTES];uds_fx_encode(fx);udl_fx_write(udl_project,fx);udl_eq_pack(udl_project+148);uds_cm_pack(udl_project+152);
    return udl_project_write(project,section,udl_project);
}
static int udl_capture_track(uint32_t track,uint32_t slot,uint32_t allow)
{
    ud_store_bad_track=0;
    if(track>=UD_TRACKS||slot>=UDL_USER)return UDL_INVALID;
    int rc=udl_slot_read(slot,udl_entry);if(rc!=UDL_OK&&rc!=UDL_EMPTY)return rc;
    ud_kit_pack(ud_track_kit(&ud_device,track),ud_store_wire);ud_kit_finish(ud_store_wire);
    /* Two tracks may deliberately share an identical kit, but never silently
     * overwrite a different kit assigned to another live track. */
    if(!allow&&(rc==UDL_EMPTY||memcmp(ud_store_wire,udl_entry+20,UD_KIT_WIRE)))
        for(uint32_t t=0;t<UD_TRACKS;++t)if(t!=track&&ud_device.kit_ref[t]==slot+1){ud_store_bad_track=t+1;return UDL_REFERENCED;}
    if(rc==UDL_EMPTY){
        memset(udl_entry,0,UDL_REC);
        memcpy(udl_entry+4,"USER ",5);
        udl_entry[9]='0';udl_entry[10]='0'+(slot+1)/10;udl_entry[11]='0'+(slot+1)%10;
    }
    udl_entry[0]=1;
    if(ud_store_name[0]){memset(udl_entry+4,0,16);memcpy(udl_entry+4,ud_store_name,16);}
    memcpy(udl_entry+20,ud_store_wire,UD_KIT_WIRE);
    rc=udl_slot_write(slot,udl_entry,allow);
    if(!rc){uint32_t f=irq_save();ud_random_forget(&ud_device,track);ud_device.kit_ref[track]=slot+1;irq_restore(f);}
    return rc;
}
static void udl_ui_meta_poll(void){
#if defined(MASHINA_BLE_EXPERIMENT) && MASHINA_BLE_EXPERIMENT
    /* Automatic kit-name reads are not urgent: avoid the radio's first
     * second of operation, just as with deferred settings persistence. */
    if(mel_ble_startup_settling())return;
#endif
    if(ud_ui_meta_scan>=UDL_BANKS+UDL_PROJ_BANK_COUNT||!ud_layout_ready||ui.menu||ud_store_req)return;
    if(ud_ui_page!=UDUI_SAVE){
        if(ud_ui_page!=UDUI_GLO)return;
        uint32_t assigned=0;for(uint32_t t=0;t<UD_TRACKS;++t)assigned|=ud_device.kit_ref[t];
        if(!assigned)return;
    }
    uint32_t i=ud_ui_meta_scan++,bank=i<UDL_BANKS?i:UDL_PROJECT_BANK_ID+i-UDL_BANKS,seq;int copy;
    int rc=udl_read_bank(bank,&copy,&seq);
    if(i<UDL_BANKS)for(uint32_t j=0;j<UDL_PER_BANK&&i*UDL_PER_BANK+j<UDL_SLOTS;++j){
        uint32_t k=i*UDL_PER_BANK+j;const uint8_t *p=st_buf+j*UDL_REC;
        ud_ui_kit_used[k]=!rc&&p[0]==1&&udl_record_valid(p);
        memset(ud_ui_kit_names[k],0,17);if(ud_ui_kit_used[k])memcpy(ud_ui_kit_names[k],p+4,16);
#if UD_CLASSIC
        else if(!rc&&k>=UDL_USER&&!p[0]&&udl_record_valid(p)){
            ud_ui_kit_used[k]=1;memcpy(ud_ui_kit_names[k],udf_names[k-UDL_USER],16);
        }
#endif
    }else for(uint32_t j=0;j<UDL_PROJ_HALF;++j){
        uint32_t k=(i-UDL_BANKS)*UDL_PROJ_HALF+j;const uint8_t *p=st_buf+j*UDL_PROJ_REC;
        ud_ui_proj_used[k]=!rc&&p[0]==1&&udl_project_valid(p);
        memset(ud_ui_proj_names[k],0,17);memset(ud_ui_proj_refs[k],0,4);
        if(ud_ui_proj_used[k]){
            memcpy(ud_ui_proj_names[k],p+8,16);
            for(uint32_t t=0;t<4;++t)ud_ui_proj_refs[k][t]=p[1+t]==255u?0:p[1+t]+1;
        }
    }
    ud_ui_dirty=1;
}
static int udl_panel_op(uint32_t op)
{
    if(op==3)return udl_capture_track(ud_store_track,ud_store_slot,ud_store_allow);
    if(op==4)return udl_recall_track(ud_store_track,ud_store_slot);
    if(op==5)return udl_capture_project(ud_store_project,ud_store_section);
    if(op==6)return udl_project_recall(ud_store_project,ud_store_section);
    if(op==7){if(ud_store_slot>=UDL_USER)return UDL_INVALID;memset(udl_entry,0,UDL_REC);int rc=udl_slot_write(ud_store_slot,udl_entry,0);if(!rc)for(uint32_t t=0;t<UD_TRACKS;++t)if(ud_device.kit_ref[t]==ud_store_slot+1)ud_device.kit_ref[t]=0;return rc;}
    if(op==8){memset(udl_project,0,UDL_PROJ_REC);return udl_project_write(ud_store_project,ud_store_section,udl_project);}
    if(op==9){
        if(!udl_write_enabled())return UDL_LOCKED;
        /* Clear all four sections with one atomic bank transaction. */
        uint32_t index=ud_store_project*4,bank=UDL_PROJECT_BANK_ID+index/UDL_PROJ_HALF,seq;int copy;
        if(ud_store_project>=8)return UDL_INVALID;
        int rc=udl_read_bank(bank,&copy,&seq);if(rc)return -rc;
        memset(st_buf+(index%UDL_PROJ_HALF)*UDL_PROJ_REC,0,4*UDL_PROJ_REC);return udl_write_bank(bank,copy,seq);
    }
    return UDL_INVALID;
}
#endif
