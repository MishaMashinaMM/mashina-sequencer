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
#define UDLM_COMPAT 8u /* SEQUENCER fork: retired engine 19; sample-bank geometry unchanged */
typedef struct {uint32_t magic,version,kits,record,banks,project_base,crc;} udlm_t;
static int udlm_valid(uint32_t copy)
{
    udlm_t h;
    return !st_read(UDLM_BASE+copy*ST_SECTOR,&h,sizeof h)&&
        h.magic==UDLM_MAGIC&&h.version==UDLM_COMPAT&&h.kits==UDL_SLOTS&&h.record==UDL_REC&&
        h.banks==UDL_BANKS&&h.project_base==UDL_PROJ_BASE&&h.crc==st_crc32(&h,sizeof h-4u);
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
    udlm_t h={UDLM_MAGIC,UDLM_COMPAT,UDL_SLOTS,UDL_REC,UDL_BANKS,UDL_PROJ_BASE,0};
    h.crc=st_crc32(&h,sizeof h-4u);
    return udlm_clear(address)||st_prog(address,&h,sizeof h)||!udlm_valid(copy);
}
static uint32_t udlm_bank_id(uint32_t i){return i>=UDL_BANKS?UDL_PROJECT_BANK_ID+i-UDL_BANKS:i;}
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
    if(!rc)rc=udlm_commit(0);
    if(!rc)rc=udlm_commit(1);
    udl_io=0;
    if(rc)return 1;
    ud_layout_ready=1;return 0;
}
#endif
