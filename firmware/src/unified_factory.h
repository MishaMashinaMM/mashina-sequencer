/* SPDX-License-Identifier: GPL-3.0-only
 * Sample-only factory templates. Audio is always supplied by the user bank.
 * Retain the existing record geometry and editable kit parameters.
 */
#if UD_CLASSIC
static const char udf_names[16][17]={"SAMPLE KIT 01","SAMPLE KIT 02","SAMPLE KIT 03","SAMPLE KIT 04","SAMPLE KIT 05","SAMPLE KIT 06","SAMPLE KIT 07","SAMPLE KIT 08","SAMPLE KIT 09","SAMPLE KIT 10","SAMPLE KIT 11","SAMPLE KIT 12","SAMPLE KIT 13","SAMPLE KIT 14","SAMPLE KIT 15","SAMPLE KIT 16"};
static void udf_record(uint32_t slot,uint8_t *out)
{
    uint32_t i=slot-UDL_USER;
    if(i>=UDL_LIBRARY){memset(out,0,UDL_REC);return;}
    memset(&ud_store_stage,0,sizeof ud_store_stage);
    for(uint32_t t=0;t<UD_TRACKS;++t){ud_init_group(&ud_store_stage[t],t);for(uint32_t p=0;p<UD_PADS;++p)ud_store_stage[t].pad[p].layer[0].kind=(t*UD_PADS+p+i)%32u;}
    memset(out,0,UDL_REC);out[0]=1;
    memcpy(out+4,udf_names[i],16);
    ud_kit_pack(ud_store_stage,out+20);ud_kit_finish(out+20);
}
#endif
