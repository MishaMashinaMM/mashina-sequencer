/* SPDX-License-Identifier: GPL-3.0-only
 * Logical sequencer objects, never raw flash. A song's wire representation
 * is its normalized versioned manifest followed by packed rows. Stream writes
 * into the inactive bank and publish only after CRC/reference validation.
 * Reuse the existing Web Library transfer buffers; no full-song RAM copy.
 */
enum {SQW_CAP=14,SQW_LIST,SQW_READ,SQW_GET,SQW_PREP,SQW_PUT,SQW_COMMIT,SQW_SAVE_CURRENT};
enum {SQW_READ_MODE=5,SQW_WRITE_MODE=6,SQW_FULL=10,SQW_DIRTY=11};
static struct {
    uint32_t key,generation,crc,chunk_pos;
    sqob_song_t song;
    uint8_t song_header;
} sqw;
static int sqw_status(int rc){
    return rc==SQST_OK?UDL_OK:rc==SQST_FULL?SQW_FULL:rc==SQOB_REFERENCED?UDL_REFERENCED:rc==SQST_INVALID?UDL_INVALID:UDL_IO;
}
static int sqw_key_valid(uint32_t key){
    uint32_t kind=key&SQOB_KIND,id=key&65535u;
    if(!id||(key&0x00ff0000u))return 0;
    return kind==SQOB_PAT||kind==SQOB_SONG||(kind==SQOB_LIVE&&id<=17)||key==SQ_SYNC_KEY;
}
static void sqw_close(void){
    if(udw.mode==SQW_WRITE_MODE&&ud_save_quiet==1u)ud_save_quiet=2;
    sq_web_busy=0;ui.force=ud_ui_dirty=1;
}
static int sqw_guard(void){
    return sq_store.ready&&!sq_running&&!sq_live_on&&!sq_store_req&&!ud_store_req&&!ud_smp_flash_busy&&!udl_io;
}
static int sqw_dirty(void){
    if(sq_editor.dirty||sq_live_dirty)return 1;
    for(uint32_t k=0;k<SQ_CACHE_N;k++)if(sq_cache_flags[k]&SQ_CACHE_DIRTY){
        /* The initial untouched empty placeholder is not user work. */
        const sq_pat_t *p=sq_cache_ptr(k);
        if(p->len!=16||!str_eq(p->name,"PATTERN")||sqob_pattern_exists(&sq_store,sq_cache_id[k]+1u)!=0)return 1;
        for(uint32_t i=0;i<16;i++)for(uint32_t j=0;j<32;j++)if(p->hit[i][j].vel)return 1;
    }return 0;
}
/* Resolve logical size; a missing object is a zero-byte value, not an error. */
static int sqw_size(uint32_t key,uint32_t *len,sqob_song_t *songmeta){
    sqst_record_t r;int rc=sqst_find(&sq_store,key,&r);*len=0;
    if(rc==SQST_MISSING||(!rc&&!r.len))return SQST_OK;
    if(rc)return rc;
    if((key&SQOB_KIND)==SQOB_SONG){
        rc=sqob_song_load(&sq_store,(uint16_t)key,songmeta);
        if(!rc){if(!sq_perf_valid(songmeta))return SQST_INVALID;*len=sqob_song_size(songmeta)+4u*songmeta->rows;}
        return rc;
    }
    if(r.len>UDS_BYTES)return SQST_INVALID;
    *len=r.len;return SQST_OK;
}
static int sqw_range(uint32_t key,const sqob_song_t *meta,uint32_t off,uint8_t *dst,uint32_t n){
    if((key&SQOB_KIND)!=SQOB_SONG){
        sqst_record_t r;int rc=sqst_find(&sq_store,key,&r);if(rc)return rc;
        if(off>r.len||n>r.len-off)return SQST_INVALID;
        return sqst_read(&sq_store,r.off+SQST_HEADER+off,dst,n);
    }
    uint32_t header=sqob_song_size(meta);
    if(off<header){
        sqob_song_t v=*meta;v.bank=0;uint8_t b[SQOB_MANIFEST_MAX];sqob_song_encode(&v,b);
        uint32_t z=header-off;if(z>n)z=n;
        memcpy(dst,b+off,z);off+=z;dst+=z;n-=z;
    }
    while(n){
        uint32_t pos=off-header,chunk=pos/1024u,at=pos%1024u;sqst_record_t r;
        int rc=sqob_chunk_find(&sq_store,(uint16_t)key,meta,chunk,&r);if(rc)return rc;
        if(at>=r.len)return SQST_INVALID;
        uint32_t z=r.len-at;if(z>n)z=n;
        rc=sqst_read(&sq_store,r.off+SQST_HEADER+at,dst,z);if(rc)return rc;
        dst+=z;off+=z;n-=z;
    }return 0;
}
static int sqw_info(uint32_t key,uint32_t *len,uint32_t *crc,sqob_song_t *v){
    int rc=sqw_size(key,len,v);if(rc)return rc;
    uint32_t c=~0u;
    for(uint32_t off=0;off<*len;){
        uint32_t z=*len-off;if(z>UDS_BYTES)z=UDS_BYTES;
        rc=sqw_range(key,v,off,udw_verify,z);if(rc)return rc;
        c=sqst_crc(c,udw_verify,z);off+=z;
    }*crc=~c;return 0;
}
static int sqw_put(uint32_t key,const uint8_t *b,uint32_t n){
    if(!sqw_guard()||!udl_write_enabled()||ud_save_quiet!=1)return SQST_IO;
    udl_io=5;int rc=sqst_put(&sq_store,key,b,n);udl_io=0;
    if(!sq_store.ready)(void)sq_store_mount();
    return rc;
}
static int sqw_sweep(void){
    if(!sqw_guard()||!udl_write_enabled()||ud_save_quiet!=1)return SQST_IO;
    udl_io=5;int rc=sqob_sweep(&sq_store);udl_io=0;
    if(!sq_store.ready)(void)sq_store_mount();return rc;
}
static int sqw_refs_ok(uint16_t id){return !id||sqob_pattern_exists(&sq_store,id)==1;}
static int sqw_song_bytes(const uint8_t *b,uint32_t n){
    uint32_t off=udw.pos;
    if(!off){
        if(*b!=1&&*b!=2)return SQST_INVALID;
        sqw.song_header=*b==2?SQOB_MANIFEST_MAX:SQOB_MANIFEST;
        if(udw.len<sqw.song_header)return SQST_INVALID;
    }
    uint32_t header=sqw.song_header;
    while(n){
        if(off<header){
            uint32_t z=header-off;if(z>n)z=n;
            memcpy(udw_data+off,b,z);off+=z;b+=z;n-=z;
            if(off==header){
                int rc=sqob_song_decode(&sqw.song,udw_data,header);
                if(rc||sqw.song.bank||udw.len!=header+4u*sqw.song.rows||!sqw_refs_ok(sqw.song.countpat)||!sq_perf_valid(&sqw.song))return SQST_INVALID;
                sqob_song_t old;rc=sqob_song_load(&sq_store,(uint16_t)sqw.key,&old);
                if(rc&&rc!=SQST_MISSING)return rc;
                sqw.song.bank=rc==SQST_MISSING?0:old.bank^1u;
                rc=sqw_sweep();if(rc)return rc;
            }
        }else{
            uint32_t z=1024u-sqw.chunk_pos;if(z>n)z=n;
            memcpy(udw_data+sqw.chunk_pos,b,z);sqw.chunk_pos+=z;off+=z;b+=z;n-=z;
            if(sqw.chunk_pos==1024u||off==udw.len){
                for(uint32_t i=0;i<sqw.chunk_pos;i+=4){sqob_row_t r;
                    if(sqob_row_decode(&r,udw_data+i)||!sqw_refs_ok(r.pattern))return SQST_INVALID;}
                uint32_t chunk=(off-header-1u)/1024u;
                int rc=sqw_put(sqob_chunk_key((uint16_t)sqw.key,sqw.song.bank,chunk),udw_data,sqw.chunk_pos);
                if(rc)return rc;sqw.chunk_pos=0;
            }
        }
    }return 0;
}
static int sqw_publish(void){
    uint32_t kind=sqw.key&SQOB_KIND,id=(uint16_t)sqw.key,n=udw.len;int rc=SQST_INVALID;
    if(!n){
        if(kind==SQOB_PAT){
            if(sq_refs(id-1u))return SQOB_REFERENCED;
            udl_io=5;rc=sqob_pattern_delete(&sq_store,id);udl_io=0;
        }else rc=sqw_put(sqw.key,0,0);
    }else if(kind==SQOB_PAT){
        /* Inactive existing transfer scratch, aligned for the decoded type. */
        if(!sq_code_decode((sq_pat_t *)udw_verify,udw_data,n))return SQST_INVALID;
        rc=sqw_put(sqw.key,udw_data,n);
    }else if(kind==SQOB_SONG){
        uint32_t size=sqob_song_encode(&sqw.song,udw_data);rc=sqw_put(sqw.key,udw_data,size);
    }else if(kind==SQOB_LIVE){
        const uint8_t *b=udw_data;sqob_live_t v;
        if(n!=SQOB_LIVE_BYTES||b[0]!=1||b[1]||b[5]>72||b[6]>127||b[7])return SQST_INVALID;
        memset(&v,0,sizeof v);v.bpm=sqst_u16(b+2);v.level=b[4];v.trn=(int)b[5]-36;v.filter=(int)b[6]-64;
        for(uint32_t k=0;k<16;k++){v.pattern[k]=sqst_u16(b+8+k*4u);v.channel[k]=b[10+k*4u];v.note[k]=b[11+k*4u];
            if(!sqw_refs_ok(v.pattern[k])||(id==17&&v.pattern[k]))return SQST_INVALID;}
        if(!sqob_live_valid(&v))return SQST_INVALID;
        rc=sqw_put(sqw.key,b,n);
    }else if(sqw.key==SQ_SYNC_KEY){
        if(n!=9||udw_data[0]!=1||!sq_midi_valid((const sq_midi_cfg_t *)(udw_data+1)))return SQST_INVALID;
        rc=sqw_put(sqw.key,udw_data,n);
    }
    if(!sq_store.ready)(void)sq_store_mount();
    if(rc)return rc;
    if(kind==SQOB_SONG)(void)sqw_sweep(); /* old manifest is no longer published */
    if(kind==SQOB_PAT){
        if(!n)sq_store_remove_pattern(id-1u);
        else{uint32_t current=sq_cache_find(sq_p);
            if(current<SQ_CACHE_N&&(sq_cache_flags[current]&SQ_CACHE_PLACEHOLDER)){sq_cache_flags[current]=0;sq_p=id-1u;sq_step=0;}
            uint32_t k=sq_cache_find(id-1u);if(k<SQ_CACHE_N)sq_cache_flags[k]=0;
            if(sq_p==id-1u&&!sq_cache_get(sq_p,0))return SQST_IO;
            sqb_refresh_pending=1;}
    }else if(kind==SQOB_SONG&&sq_s==id-1u){
        sq_perf_owner=SQ_NO_PAT;
        if(!n)sq_store_remove_song(id-1u);
        else if(sqse_open(&sq_editor,&sq_store,id))return SQST_IO;
    }else if(kind==SQOB_LIVE){
        sqob_live_t v;if(id==sq_live_bank+1u){rc=sqob_live_bank_load(&sq_store,sq_live_bank,&v);if(!rc)sq_store_live_map(&v);}
        if(id==17){rc=sqob_live_global_load(&sq_store,&v);if(!rc)sq_store_live_settings(&v);}
    }else if(sqw.key==SQ_SYNC_KEY){
        sq_midi_cfg_t defaults={0,0,1,0,0,10,1,20};
        uint32_t f=irq_save();if(n)memcpy(&sq_midi,udw_data+1,sizeof sq_midi);else sq_midi=defaults;
        sq_sync_config_source=sq_midi.source;sq_sync_reset_grid();sq_sync_bpm=0;sq_sync_period_q8=0;irq_restore(f);
    }
    ui.force=ud_ui_dirty=1;return rc;
}
static uint32_t sqw_reply(const uint8_t *a,uint32_t n,uint8_t *out,uint32_t now,uint32_t link){
    uint32_t op=a[0];int rc=0;
    if(op==SQW_SAVE_CURRENT&&n==7&&a[5]<=15&&a[6]==0x59){
        udw_close();
        uint32_t f=irq_save();
        if(!sqw_guard()||!udl_write_enabled()||ud_save_quiet){irq_restore(f);out[1]=UDL_LOCKED;return 2;}
        sq_web_busy=ud_save_quiet=1;irq_restore(f);
        uds_pack();uint32_t crc=ud_crc(ud_store_wire,UDS_BYTES);
        if(crc!=udw_u32(a+1)){out[1]=UDW_STALE;goto save_done;}
        ud_store_save();
        if(ud_store_status!=UDS_SAVED){out[1]=UDL_IO;goto save_done;}
        out[1]=UDL_OK;udw_p32(out+2,crc);
save_done:
        sq_web_busy=0;ud_save_quiet=2;ui.force=ud_ui_dirty=1;
        return out[1]?2:7;
    }
    if(op==SQW_CAP&&n==1){
        sq_init();out[1]=UDL_OK;out[2]=1;out[3]=sq_store.ready;
        out[4]=sqw_dirty();out[5]=sq_running||sq_live_on;
        udw_p32(out+6,sq_store.generation);return 11;
    }
    if(op==SQW_LIST&&n==8){
        uint32_t cur=udw_u14(a+1);
        if(!sq_store.ready||a[7]>15||udw_u32(a+3)!=sq_store.generation){out[1]=UDW_STALE;return 2;}
        while(cur<sq_store.index_count){
            sqst_record_t r;rc=sqst_record(&sq_store,(uint32_t)sq_store.index[cur++]*4u,&r);
            if(rc){out[1]=UDL_IO;return 2;}
            if(!r.len||!sqw_key_valid(r.key))continue;
            out[1]=UDL_OK;udw_p14(out+2,cur);udw_p32(out+4,r.key);return 9;
        }
        out[1]=UDL_OK;udw_p14(out+2,cur);udw_p32(out+4,0);return 9;
    }
    if(op==SQW_READ||op==SQW_PREP){
        udw_close();
        if((op==SQW_READ&&n!=6)||(op==SQW_PREP&&n!=22)||a[5]>15)return 2;
        uint32_t key=udw_u32(a+1),len=0,crc=0;if(!sqw_key_valid(key))return 2;
        if(!sqw_guard()){out[1]=UDL_LOCKED;return 2;}
        if(op==SQW_PREP){
#if !defined(__EMSCRIPTEN__) && !FELUCCA_SQ_WRITE
            out[1]=UDL_LOCKED;return 2;
#endif
            if(sqw_dirty()){out[1]=SQW_DIRTY;return 2;}
            if(!udl_write_enabled()||ud_save_quiet||a[10]>15||a[15]>15||a[20]>15||a[21]!=0x59){out[1]=UDL_LOCKED;return 2;}
        }
        rc=sqw_info(key,&len,&crc,&sqw.song);if(rc){out[1]=sqw_status(rc);return 2;}
        uint32_t desired=op==SQW_PREP?udw_u32(a+6):len,kind=key&SQOB_KIND;
        if(op==SQW_PREP){
            if(crc!=udw_u32(a+11)){out[1]=UDW_STALE;return 2;}
            if(desired&&(kind==SQOB_SONG?(desired<SQOB_MANIFEST||desired>SQOB_MANIFEST_MAX+4u*SQOB_MAX_ROWS||(desired-SQOB_MANIFEST)%4u):
                kind==SQOB_PAT?desired>SQ_CODE_MAX:kind==SQOB_LIVE?desired!=72u:desired!=9u))return 2;
        }
        uint32_t f=irq_save();
        if(!sqw_guard()||(op==SQW_PREP&&(!udl_write_enabled()||ud_save_quiet))){irq_restore(f);out[1]=UDL_LOCKED;return 2;}
        sq_web_busy=1;if(op==SQW_PREP)ud_save_quiet=1;irq_restore(f);
        sqw.key=key;sqw.generation=sq_store.generation;sqw.chunk_pos=0;sqw.crc=~0u;
        uint32_t token=udw_open(op==SQW_READ?SQW_READ_MODE:SQW_WRITE_MODE,0,0,now,link);
        udw.len=desired;udw.expected=crc;udw.desired=op==SQW_PREP?udw_u32(a+16):crc;
        out[1]=UDL_OK;udw_p14(out+2,token);udw_p32(out+4,desired);udw_p32(out+9,crc);return 14;
    }
    if(n<3||udw_u14(a+1)!=udw.token||(udw.mode!=SQW_READ_MODE&&udw.mode!=SQW_WRITE_MODE)){out[1]=UDW_SESSION;return 2;}
    udw.deadline=now+UDW_TTL;
    if(op==SQW_GET&&udw.mode==SQW_READ_MODE&&n==9){
        uint32_t off=udw_u32(a+3),z=a[8];
        if(sqw.generation!=sq_store.generation){udw_close();out[1]=UDW_STALE;return 2;}
        if(a[7]>15||!z||z>UDW_CHUNK||off>udw.len||z>udw.len-off)return 2;
        rc=sqw_range(sqw.key,&sqw.song,off,udw_verify,z);if(rc){udw_close();out[1]=sqw_status(rc);return 2;}
        out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p32(out+4,off);out[9]=z;return 10+udw_pack(udw_verify,z,out+10);
    }
    if(op==SQW_PUT&&udw.mode==SQW_WRITE_MODE&&n>=9){
        uint32_t off=udw_u32(a+3),z=a[8];
        if(a[7]>15||!z||z>UDW_CHUNK||off!=udw.pos||z>udw.len-off||!udw_unpack(a+9,n-9,udw_verify,z)){udw_close();return 2;}
        sqw.crc=sqst_crc(sqw.crc,udw_verify,z);
        if((sqw.key&SQOB_KIND)==SQOB_SONG)rc=sqw_song_bytes(udw_verify,z);
        else memcpy(udw_data+off,udw_verify,z);
        if(rc){udw_close();out[1]=sqw_status(rc);return 2;}
        udw.pos+=z;out[1]=UDL_OK;udw_p14(out+2,udw.token);udw_p32(out+4,udw.pos);return 9;
    }
    if(op==SQW_COMMIT&&udw.mode==SQW_WRITE_MODE&&n==4&&a[3]==0x59){
        if(udw.pos!=udw.len||~sqw.crc!=udw.desired){udw_close();out[1]=UDW_CRC;return 2;}
        if(!sqw_guard()||!udl_write_enabled()||ud_save_quiet!=1){udw_close();out[1]=UDL_LOCKED;return 2;}
        rc=sqw_publish();uint32_t len=0,crc=0;
        if(!rc)rc=sqw_info(sqw.key,&len,&crc,&sqw.song);
        if(!rc&&(len!=udw.len||crc!=udw.desired))rc=SQST_IO;
        udw_close();out[1]=sqw_status(rc);if(rc)return 2;
        udw_p32(out+2,crc);return 7;
    }
    return 2;
}
