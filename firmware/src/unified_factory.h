/* SPDX-License-Identifier: GPL-3.0-only
 * Sample-only factory templates. Audio is always supplied by the user bank.
 * Retain the existing record geometry and editable kit parameters.
 */
#if UD_CLASSIC
static void udf_record(uint32_t slot,uint8_t *out)
{
    uint32_t i=slot-UDL_USER;
    if(i>=UDL_LIBRARY){memset(out,0,UDL_REC);return;}
    memset(&ud_store_stage,0,sizeof ud_store_stage);
    ud_init_kit(&ud_store_stage,UD_SMP_MODEL);
    for(uint32_t p=0;p<UD_PADS;++p){
        ud_pad_t *d=&ud_store_stage.pad[p];
        d->layer[0].kind=(p+i)%16u;
    }
    memset(out,0,UDL_REC);out[0]=1;
    memcpy(out+4,"SAMPLE KIT 00",13);
    out[15]='0'+(i+1)/10;out[16]='0'+(i+1)%10;
    ud_kit_pack(&ud_store_stage,out+20);ud_kit_finish(out+20);
}
#endif
