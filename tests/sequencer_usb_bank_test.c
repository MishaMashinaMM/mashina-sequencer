/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#define SMP_EXPANDED_HOST_TEST 1
#include "../firmware/src/sequencer_usb_bank.h"
#define BLOCKS 70000u
#define FAT 32u
#define DATA 632u
static uint8_t *disk;
static uint8_t sector[512],nor[0x100000],bank[SMP_HEADER+1024],h[SMP_HEADER];
static unsigned erases,programs,fail_read=UINT32_MAX;
static uint8_t *at(uint32_t lba){assert(lba<BLOCKS);return disk+lba*512u;}
static int read_disk(void *ctx,uint32_t lba){(void)ctx;if(lba>=BLOCKS||lba==fail_read)return -1;memcpy(sector,at(lba),512);return 0;}
static uint8_t *clu(uint32_t c){return at(DATA+c-2);}
static void le16(uint8_t *p,unsigned x){p[0]=x;p[1]=x>>8;}
static void fatlink(uint32_t c,uint32_t v){smp_put32(at(FAT+c/128)+(c%128)*4,v);}
static void shortentry(uint8_t *p,const char *name,unsigned attr,unsigned c,unsigned size){memset(p,0,32);memcpy(p,name,11);p[11]=attr;le16(p+20,c>>16);le16(p+26,c);smp_put32(p+28,size);}
static unsigned longdir(uint8_t *p,const char *name,const char *shortname,unsigned c){
 static const unsigned a[13]={1,3,5,7,9,14,16,18,20,22,24,28,30};
 unsigned len=strlen(name),n=(len+12)/13;assert(n<=3);
 shortentry(p+n*32,shortname,16,c,0);unsigned sum=sf_checksum(p+n*32);
 for(unsigned i=0;i<n;i++){unsigned k=n-i;uint8_t *e=p+i*32;memset(e,0,32);e[0]=k|(i?0:64);e[11]=15;e[13]=sum;for(unsigned j=0;j<13;j++){unsigned x=(k-1)*13+j;le16(e+a[j],x<len?(unsigned char)name[x]:x==len?0:0xffff);}}
 return (n+1)*32;
}
static int nr(void *c,uint32_t a,void *p,uint32_t n){(void)c;assert(a+n<=sizeof nor);memcpy(p,nor+a,n);return 0;}
static int ne(void *c,uint32_t a){(void)c;assert(a%4096==0&&a+4096<=sizeof nor);memset(nor+a,255,4096);erases++;return 0;}
static int np(void *c,uint32_t a,const void *p,uint32_t n){(void)c;assert(a+n<=sizeof nor);for(unsigned i=0;i<n;i++){assert((nor[a+i]&((const uint8_t*)p)[i])==((const uint8_t*)p)[i]);nor[a+i]&=((const uint8_t*)p)[i];}programs++;return 0;}
int main(void){
 disk=calloc(BLOCKS,512u);assert(disk);
 uint8_t *b=at(0);le16(b+11,512);b[13]=1;le16(b+14,FAT);b[16]=1;smp_put32(b+32,BLOCKS);smp_put32(b+36,600);smp_put32(b+44,2);b[510]=0x55;b[511]=0xaa;
 fatlink(2,0x0fffffff);fatlink(3,0x0fffffff);fatlink(4,0x0fffffff);fatlink(5,0x0fffffff);fatlink(6,9);fatlink(9,7);fatlink(7,8);fatlink(8,0x0fffffff);
 unsigned o=longdir(clu(2),"mashina-sequencer-125","MASHIN~1   ",3);
 o+=longdir(clu(2)+o,"mashina-sequencer-2","MASHIN~2   ",4);
 o+=longdir(clu(2)+o,"mashina-sequencer-10","MASHIN~3   ",5);
 o+=longdir(clu(2)+o,"mashina-sequencer-no","MASHIN~4   ",3);
 longdir(clu(2)+o,"mashina-sequencer","MASHIN~5   ",10);
 fatlink(10,0x0fffffff);
 unsigned z=longdir(clu(10),"Industrial percussion.SmP","INDUST~1SMP",6);
 clu(10)[z-32+11]=32;smp_put32(clu(10)+z-32+28,sizeof bank);
 shortentry(clu(10)+z,"808     SMP",32,6,sizeof bank);z+=32;
 shortentry(clu(10)+z,"IGNORE  WAV",32,6,sizeof bank);z+=32;
 shortentry(clu(10)+z,"HIDDEN  SMP",34,6,sizeof bank);
 shortentry(clu(4),"BANK    SMP",32,6,sizeof bank);
 memcpy(bank,SMP_MAGIC,4);smp_put32(bank+4,SMP_VERSION);smp_put32(bank+12,1024);
 smp_put32(bank+24,1024);smp_put32(bank+28,11025);memcpy(bank+32,"KICK",4);
 for(unsigned i=SMP_HEADER;i<sizeof bank;i++)bank[i]=(uint8_t)(i*19);
 smp_put32(bank+16,~smp_crc_add(~0u,bank+SMP_HEADER,1024));smp_put32(bank+SMP_HEADER_CRC,~smp_crc_add(~0u,bank,SMP_HEADER_CRC));
 memcpy(clu(6),bank,512);memcpy(clu(9),bank+512,512);memcpy(clu(7),bank+1024,512);memcpy(clu(8),bank+1536,512);
 sqfat_t f={BLOCKS,0,0,0,0,0,0,sector,read_disk,0};assert(!sf_mount(&f));assert(f.root==2);
 uint32_t count,folder;
 sqfat_named_t names[2];
 assert(!sf_named_folder(&f,&folder)&&folder==10);
 assert(!sf_named_dir(&f,folder,names,2,&count)&&count==2);
 assert(!strcmp(names[0].name,"808")&&!strcmp(names[1].name,"INDUSTRIAL PERCUSSION"));
 assert(names[1].cluster==6&&names[1].size==sizeof bank);
 assert(sf_named_dir(&f,folder,names,1,&count)==-3);
 assert(!sf_named_dir(&f,folder,names,2,&count)&&count==2);
 uint32_t file=names[1].cluster,size=names[1].size;
 sqfat_file_t v={&f,file,file,0,size};assert(!sq_usb_header(&v,h));assert(!memcmp(h,bank,SMP_HEADER));
 memset(nor,255,sizeof nor);const smp_io_t io={nr,ne,np,0};
 /* Invalid payload must not erase or program anything. */
 clu(7)[12]^=1;assert(smp_commit(&io,h,sq_usb_source,&v,smp_get32(h+16),1)==SMP_INVALID);assert(!erases&&!programs);clu(7)[12]^=1;
 fail_read=DATA+7-2;assert(smp_commit(&io,h,sq_usb_source,&v,smp_get32(h+16),1)==SMP_IO);assert(!erases&&!programs);fail_read=UINT32_MAX;
 assert(smp_commit(&io,h,sq_usb_source,&v,smp_get32(h+16),1)==SMP_OK);assert(erases==SMP_BANK_SECTORS);
 uint8_t actual[SMP_HEADER],audio[1024];assert(smp_valid(&io,0,actual));assert(!smp_read(&io,0,SMP_HEADER,audio,1024));assert(!memcmp(audio,bank+SMP_HEADER,1024));
 /* Check each byte outside the sample partition remains erased. */
 for(unsigned i=0;i<sizeof nor;i++){int inside=0;for(unsigned j=0;j<SMP_BANK_SECTORS;j++)if(i>=smp_sectors[0][j]&&i<smp_sectors[0][j]+4096)inside=1;if(!inside)assert(nor[i]==255);}
 free(disk);puts("PASS: FAT32 named folder, short and long bank filenames, alphabetical ordering, fragmented bank, capacity, CRC preflight, read failure, sample-only write and verified readback");
}
