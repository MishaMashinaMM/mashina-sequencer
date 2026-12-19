/* SPDX-License-Identifier: GPL-3.0-only
 * Compatibility determines preservation. Only a matching committed layout
 * marker establishes compatibility; all other installations start clean.
 * Reset exactly the active kit/project/current/settings/marker sectors.
 * Never touch OTA, loader, reserve or retired unowned sectors.
 */
#if FELUCCA_UNIFIED_DRUMS && FELUCCA_FLASH
#define UDLM_BASE 0xD6000u
#define UDLM_MAGIC 0x314D4455u /* UDM1 */
/* Bump on ANY incompatible persistent kit, project, current-kit or settings
 * ABI change, even if the sector addresses and sizes remain unchanged.
 * Do not bump for code-only or backward-compatible changes. */
#define UDLM_COMPAT 14u /* SMP4 and paired UDK8 groups; incompatible */
typedef struct {uint32_t magic,version,kits,record,banks,project_base,crc;} udlm_t;
static int udlm_valid(uint32_t copy)
{
    udlm_t h;
    return !st_read(UDLM_BASE+copy*ST_SECTOR,&h,sizeof h)&&
        h.magic==UDLM_MAGIC&&h.version==UDLM_COMPAT&&h.kits==UDL_SLOTS&&h.record==UDL_REC&&
        h.banks==UDL_BANKS&&h.project_base==0u&&h.crc==st_crc32(&h,sizeof h-4u);
}
/* 1 blank, 0 occupied, -1 read error. Read all pages even if occupied. */
static int udlm_blank(uint32_t address)
{
    uint8_t page[256];int blank=1;
    for(uint32_t off=0;off<ST_SECTOR;off+=sizeof page){
        if(st_read(address+off,page,sizeof page))return -1;
        for(uint32_t i=0;i<sizeof page;++i)if(page[i]!=255)blank=0;
    }
    return blank;
}
static int udlm_clear(uint32_t address)
{
    int b=udlm_blank(address);
    if(b<0)return 1;
    if(!b&&(st_erase(address)||udlm_blank(address)!=1))return 1;
    fm1_wdt_feed();return 0;
}
static int udlm_commit(uint32_t copy)
{
    uint32_t address=UDLM_BASE+copy*ST_SECTOR;
    udlm_t h={UDLM_MAGIC,UDLM_COMPAT,UDL_SLOTS,UDL_REC,UDL_BANKS,0u,0};
    h.crc=st_crc32(&h,sizeof h-4u);
    return udlm_clear(address)||st_prog(address,&h,sizeof h)||!udlm_valid(copy);
}
static uint32_t udlm_bank_id(uint32_t i){return i>=UDL_BANKS?UDL_PROJECT_BANK_ID+i-UDL_BANKS:i;}
/* Seed exactly one normal editable USER kit, only during clean layout
 * initialization with the packaged starter bank. Commit before ownership
 * markers so a power interruption simply retries clean initialization. */
static int udlm_starter_kit(void)
{
#if UD_SMP
    uint8_t h[SMP_HEADER];
    const smp_io_t io={ud_smp_boot_read,0,0,0};
    if(smp_read(&io,0,0,h,SMP_HEADER)||memcmp(h,SMP_MAGIC,4)||smp_get32(h+8)!=0||!smp_get32(h+12)||!smp_valid(&io,0,h))return 0;
    memset(ud_store_stage,0,sizeof ud_store_stage);for(uint32_t t=0;t<UD_TRACKS;++t){ud_init_group(&ud_store_stage[t],t);ud_store_stage[t].pad[6].choke=ud_store_stage[t].pad[7].choke=1;}
    memset(st_buf,0,UDL_BANK_BYTES);st_buf[0]=1;memcpy(st_buf+4,"STARTER KIT",11);
    ud_kit_pack(ud_store_stage,st_buf+20);ud_kit_finish(st_buf+20);
    if(!udl_record_valid(st_buf))return 1;
    udl_head_t kh={UDL_MAGIC,UDL_VERSION,0,1,UDL_BANK_BYTES,st_crc32(st_buf,UDL_BANK_BYTES),0};
    kh.header_crc=st_crc32(&kh,sizeof kh-4u);
    uint32_t addr=udl_address(0,0);
    for(uint32_t off=0;off<UDL_BANK_BYTES;off+=256u){
        uint32_t n=UDL_BANK_BYTES-off>256u?256u:UDL_BANK_BYTES-off;
        if(st_prog(addr+ST_PAYLOAD_OFF+off,st_buf+off,n))return 1;fm1_wdt_feed();
    }
    if(st_prog(addr,&kh,sizeof kh))return 1;
    udl_head_t check;return !udl_valid(0,0,&check)||memcmp(&kh,&check,sizeof kh);
#else
    return 0;
#endif
}
static int ud_layout_boot(void)
{
    ud_layout_ready=0;udl_io=0;
    if(udlm_valid(0)||udlm_valid(1)){ud_layout_ready=1;return 0;}
    /* No compatible marker: do not attempt to migrate recognizable
     * records from another layout. Preflight every owned sector for
     * readability before any erase. Retry clean initialization after a
     * power cut; the first new marker is written only after all erases. */
    static const uint32_t extra[]={0xCC000u,0xCD000u,0xCE000u,0xCF000u,0xD6000u,0xD7000u,0xDA000u,0xDB000u,0xFC000u,0xFD000u};
    for(uint32_t i=0;i<UDL_BANKS+UDL_PROJ_BANK_COUNT;++i)
        for(uint32_t c=0;c<2;++c){
            if(udlm_blank(udl_address(udlm_bank_id(i),c))<0)return 1;
            fm1_wdt_feed();
        }
    for(uint32_t i=0;i<sizeof extra/sizeof extra[0];++i){
        if(udlm_blank(extra[i])<0)return 1;
        fm1_wdt_feed();
    }
    udl_io=2;
    int rc=0;
    for(uint32_t i=0;i<UDL_BANKS+UDL_PROJ_BANK_COUNT&&!rc;++i)
        for(uint32_t c=0;c<2&&!rc;++c)rc=udlm_clear(udl_address(udlm_bank_id(i),c));
    for(uint32_t i=0;i<sizeof extra/sizeof extra[0]&&!rc;++i)rc=udlm_clear(extra[i]);
    if(!rc)rc=udlm_starter_kit();
    if(!rc)rc=udlm_commit(0);
    if(!rc)rc=udlm_commit(1);
    udl_io=0;
    if(rc)return 1;
    ud_layout_ready=1;return 0;
}
#endif
