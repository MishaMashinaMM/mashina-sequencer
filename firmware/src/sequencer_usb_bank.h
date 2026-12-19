/* SPDX-License-Identifier: GPL-3.0-only
 * Prepared SMP4 bank reader. The existing guarded sample-bank commit verifies
 * the entire source before erase, verifies flash, and publishes header last.
 */
#ifndef SQ_USB_BANK_H
#define SQ_USB_BANK_H
#include "sequencer_usb_fat.h"
#include "drum_smp_bank.h"
static int sq_usb_header(sqfat_file_t *v,uint8_t *h){
    if(v->size<SMP_HEADER||v->size>SMP_BANK_BYTES||sf_file(v,0,h,SMP_HEADER))return SMP_INVALID;
    if(memcmp(h,SMP_MAGIC,4)||smp_get32(h+4)!=SMP_VERSION||smp_get32(h+8)||
       smp_get32(h+SMP_HEADER_CRC)!=~smp_crc_add(~0u,h,SMP_HEADER_CRC)||
       !smp_metadata_valid(h)||v->size!=SMP_HEADER+smp_get32(h+12))return SMP_INVALID;
    return SMP_OK;
}
static int sq_usb_source(void *ctx,uint32_t off,uint8_t *dst,uint32_t n){
    sqfat_file_t *v=ctx;
    if(!off){uint8_t h[SMP_HEADER];if(sq_usb_header(v,h))return -1;}
    return sf_file(v,SMP_HEADER+off,dst,n);
}
#endif
