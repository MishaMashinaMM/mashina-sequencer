/* SPDX-License-Identifier: GPL-3.0-only
 * Small read-only FAT32 reader for named .SMP files in MASHINA-SEQUENCER.
 * One cached sector, no filesystem writes. Caller supplies the block reader.
 */
#ifndef SQ_USB_FAT_H
#define SQ_USB_FAT_H
#include <stdint.h>
#if !defined(FELUCCA_UNIFIED_DRUMS)
#include <string.h>
#endif
typedef struct {uint32_t blocks,fat,data,spc,root,max,fatsz;uint8_t *sec;int (*read)(void *,uint32_t);void *ctx;} sqfat_t;
typedef struct {uint32_t cluster,size;char name[24];} sqfat_entry_t;
static uint32_t sf_le(const uint8_t *p,uint32_t n){uint32_t v=0;while(n)v=(v<<8)|p[--n];return v;}
static int sf_read(sqfat_t *f,uint32_t lba){return lba>=f->blocks||f->read(f->ctx,lba);}
static int sf_cluster(sqfat_t *f,uint32_t c){return c>=2&&c<=f->max;}
static int sf_boot(sqfat_t *f,uint32_t part){
    if(sf_read(f,part))return -1;
    uint8_t *b=f->sec;
    if(b[510]!=0x55||b[511]!=0xaa||sf_le(b+11,2)!=512||sf_le(b+17,2)||sf_le(b+22,2))return -1;
    uint32_t spc=b[13],reserved=sf_le(b+14,2),nf=b[16],fat=sf_le(b+36,4),total=sf_le(b+32,4);
    if(!spc||spc>128||(spc&(spc-1))||!reserved||!nf||nf>2||!fat||!total||total>f->blocks-part||reserved>=total||fat>(total-reserved)/nf)return -1;
    uint32_t rel=reserved+nf*fat,clusters=(total-rel)/spc;
    if(clusters<65525||clusters>0x0fffffed||fat<=((clusters+1)/128))return -1;
    uint32_t flags=sf_le(b+40,2),active=(flags&128)?flags&15:0;if(active>=nf)return -1;
    f->spc=spc;f->fat=part+reserved+active*fat;f->data=part+rel;f->fatsz=fat;f->max=clusters+1;f->root=sf_le(b+44,4)&0x0fffffff;
    return sf_cluster(f,f->root)?0:-1;
}
static int sf_mount(sqfat_t *f){
    if(!sf_boot(f,0))return 0;
    if(sf_read(f,0))return -1;
    uint8_t *b=f->sec;if(b[510]!=0x55||b[511]!=0xaa||(b[450]!=0x0b&&b[450]!=0x0c))return -1;
    uint32_t p=sf_le(b+454,4),n=sf_le(b+458,4);
    if(!p||!n||p>=f->blocks||n>f->blocks-p)return -1;
    uint32_t all=f->blocks;f->blocks=p+n;int rc=sf_boot(f,p);if(rc)f->blocks=all;return rc;
}
static uint32_t sf_next(sqfat_t *f,uint32_t c){
    if(!sf_cluster(f,c)||c/128>=f->fatsz||sf_read(f,f->fat+c/128))return 0;
    return sf_le(f->sec+(c%128)*4,4)&0x0fffffff;
}
static uint32_t sf_lba(sqfat_t *f,uint32_t c){return f->data+(c-2)*f->spc;}
static uint32_t sf_checksum(const uint8_t *e){uint8_t s=0;for(unsigned i=0;i<11;i++)s=(uint8_t)(((s&1)?128:0)+(s>>1)+e[i]);return s;}
/* Scan the root for the dedicated folder, or that folder for regular
 * .SMP files. Keep a bounded display name, not an unbounded path. Full
 * VFAT names are checked through their final extension; valid 8.3 names
 * work independently. Long display labels include their unique alias. */
static char sf_upper(uint32_t x){return x>127?'?':x>='a'&&x<='z'?(char)(x-32):(char)x;}
static int sf_dir(sqfat_t *f,uint32_t c,sqfat_entry_t *entries,uint32_t cap,uint32_t *count,uint32_t *folder){
    static const uint8_t at[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
    char name[261];uint32_t ord=0,sum=256,steps=0;
    *count=0;if(folder)*folder=0;
    while(sf_cluster(f,c)&&steps++<65536u){
        for(uint32_t s=0;s<f->spc;s++){
            if(sf_read(f,sf_lba(f,c)+s))return -1;
            for(const uint8_t *e=f->sec;e<f->sec+512;e+=32){
                if(!e[0])return 0;
                if(e[0]==0xe5){ord=0;sum=256;continue;}
                if(e[11]==15){
                    uint32_t k=e[0]&31;
                    if(e[0]&64){memset(name,0,sizeof name);ord=k<=20?k:0;sum=e[13];}
                    if(!ord||ord!=k||sum!=e[13]||e[12]||sf_le(e+26,2)){ord=0;sum=256;continue;}
                    for(unsigned j=0;j<13;j++){uint32_t x=sf_le(e+at[j],2);name[(k-1)*13+j]=x==0xffff?0:sf_upper(x);}
                    ord--;continue;
                }
                uint32_t clu=((sf_le(e+20,2)<<16)|sf_le(e+26,2))&0x0fffffff;
                int lfn=!ord&&sum==sf_checksum(e);
                if(!(e[11]&0x0e)&&sf_cluster(f,clu)){
                    if(folder&&(e[11]&16)&&lfn&&!memcmp(name,"MASHINA-SEQUENCER",sizeof "MASHINA-SEQUENCER")){
                        if(*folder)return -2;
                        *folder=clu;
                    }else if(entries&&!(e[11]&16)){
                        unsigned n=0;
                        if(lfn){
                            while(n<255&&name[n])n++;
                            if(name[n]||n<=4||memcmp(name+n-4,".SMP",4))goto next_entry;
                            n-=4;
                        }else{
                            if(memcmp(e+8,"SMP",3))goto next_entry;
                            while(n<8&&e[n]!=' '){name[n]=sf_upper(e[n]);n++;}
                        }
                        if(!n)goto next_entry;
                        if(*count==cap)return -3;
                        sqfat_entry_t item;memset(&item,0,sizeof item);
                        item.cluster=clu;item.size=sf_le(e+28,4);
                        if(n<=23)memcpy(item.name,name,n);
                        else{
                            memcpy(item.name,name,14);item.name[14]='~';
                            for(unsigned j=0;j<8&&e[j]!=' ';j++)item.name[15+j]=sf_upper(e[j]);
                        }
                        uint32_t k=*count;
                        while(k&&memcmp(entries[k-1].name,item.name,sizeof item.name)>0){entries[k]=entries[k-1];k--;}
                        entries[k]=item;(*count)++;
                    }
                }
next_entry:     ord=0;sum=256;
            }
        }
        c=sf_next(f,c);if(c>=0x0ffffff8u)return 0;
    }return -1;
}
typedef struct {sqfat_t *fat;uint32_t first,cluster,pos,size;} sqfat_file_t;
/* Replayable bounded forward reader. A call at offset 0 rewinds. */
static int sf_file(sqfat_file_t *v,uint32_t off,uint8_t *out,uint32_t n){
    if(!off){v->pos=0;v->cluster=v->first;}
    if(off!=v->pos||off>v->size||n>v->size-off)return -1;
    sqfat_t *f=v->fat;uint32_t cs=f->spc*512u;
    while(n){
        if(v->pos&&!(v->pos%cs))v->cluster=sf_next(f,v->cluster);
        if(!sf_cluster(f,v->cluster)||sf_read(f,sf_lba(f,v->cluster)+(v->pos%cs)/512u))return -1;
        uint32_t at=v->pos%512u,z=512u-at;if(z>n)z=n;
        memcpy(out,f->sec+at,z);out+=z;v->pos+=z;n-=z;
    }return 0;
}
#endif
