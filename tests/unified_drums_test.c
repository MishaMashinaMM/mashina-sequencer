/* SPDX-License-Identifier: GPL-3.0-only */
#define main hostsim_main
#include "hostsim.c"
#undef main
/* The standalone legacy host mixer does not instantiate the DRUMS UI mute. */
static uint8_t ud_live_muted;
#include "../firmware/src/unified_drums.c"

static ud_machine_t d;
static uint64_t energy(const int32_t *x){uint64_t e=0;for(uint32_t i=0;i<CTL;++i)e+=x[i]<0?-(int64_t)x[i]:x[i];return e;}
static int check(int ok,const char *s){printf("%s: %s\n",ok?"PASS":"FAIL",s);return !ok;}
static uint32_t old_split(const ud_machine_t *d,uint32_t fx_cost)
{
    uint32_t weights[UD_VOICES+UD_FADE_VOICES],mask=0,c0=0,c1=fx_cost;
    for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k){
        const ud_voice_t *v=k<UD_VOICES?&d->voice[k]:&d->tail[k-UD_VOICES];
        weights[k]=(!v->active||(!v->started&&(v->wait||ud_is_classic(v->cfg.model))))?0:
            (ud_is_classic(v->cfg.model)?5u:v->cfg.model==ENGI_DRUMAC?4u:v->cfg.model==ENGI_DRUMIND?3u:2u)
            +(v->cfg.fx[3]!=0||(d->multi&&d->tracks[v->track].fx[0]!=0));
    }
    for(uint32_t w=6;w;--w)for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k)if(weights[k]==w){
        if(c1<c0){mask|=1u<<k;c1+=w;}else c0+=w;
    }
    return mask;
}
static uint32_t test_rng(uint32_t *s){*s^=*s<<13;*s^=*s>>17;*s^=*s<<5;return *s;}
int main(void){
    uint32_t rng=0x71829546u;
    for(uint32_t g=0;g<=UD_GAIN_DEN;++g){
        int32_t x=(int32_t)test_rng(&rng);
        uint32_t scale=ud_gain_scale(g);
        if(ud_gain_sample(x,(int32_t)g,scale)!=(int32_t)(((int64_t)x*g)/UD_GAIN_DEN))return 101;
        if(ud_gain_sample(INT32_MIN,(int32_t)g,scale)!=(int32_t)(((int64_t)INT32_MIN*g)/UD_GAIN_DEN))return 102;
        if(ud_gain_sample(INT32_MAX,(int32_t)g,scale)!=(int32_t)(((int64_t)INT32_MAX*g)/UD_GAIN_DEN))return 103;
    }
    puts("PASS exact gain division: all legal gains, random and extreme signed samples");
    ud_init(&d);
    for(uint32_t trial=0;trial<10000;++trial){
        for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k){
            ud_voice_t *v=k<UD_VOICES?&d.voice[k]:&d.tail[k-UD_VOICES];
            uint32_t a=test_rng(&rng);
            v->active=a&1u;v->started=(a>>1)&1u;v->wait=(a>>2)&1u;
            v->cfg.model=(uint8_t)(a>>3)%24u;v->cfg.fx[3]=(a>>8)&1u;
        }
        uint32_t fx=trial%17;
        if(ud_split_mask(&d,fx)!=old_split(&d,fx))return 104;
    }
    puts("PASS bit-identical workload assignment: 10000 randomized masks");
    for(uint32_t send=0;send<=100;++send){
        static const int32_t edges[]={INT32_MIN,INT32_MAX,-21474837,-21474836,-101,-1,0,1,101,21474836,21474837};
        for(uint32_t i=0;i<sizeof edges/sizeof *edges;++i)
            if(ud_send_sample(edges[i],send)!=(int32_t)(((int64_t)edges[i]*send)/100))return 105;
        for(uint32_t i=0;i<10000;++i){
            int32_t x=(int32_t)test_rng(&rng);
            if(ud_send_sample(x,send)!=(int32_t)(((int64_t)x*send)/100))return 106;
        }
    }
    puts("PASS exact FX sends: all percentages, signed limits and 1M random inputs");
    if(ud_fx_weight(1000,100,0)!=0||ud_fx_weight(0,0,1)!=4||
       ud_fx_weight(1001,100,1)!=11||ud_fx_weight(90000,100,1)!=64)return 107;
    ud_init(&d);ud_weighted_budget(&d,28,UD_VOICES,0);
    for(uint32_t i=0;i<16u;++i)ud_hit(&d,36+i,100);
    uint32_t c0=0,low=ud_split_mask_ex(&d,4,&c0),high=ud_split_mask_ex(&d,32,&c0);
    uint32_t lc=0,hc=0;for(uint32_t i=0;i<32;++i){lc+=(low>>i)&1u;hc+=(high>>i)&1u;}
    if(!lc||hc>=lc||!c0)return 108;
    puts("PASS measured FX reserve reduces assigned core-1 voice work");
    const uint8_t models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
    int32_t l[CTL],r[CTL];int bad=0;
    /* Every legacy alias keeps its original wire bytes and customized
     * patch, but displays and renders its canonical sound. Compare the
     * two actual rendered voices with identical seeds and modulation. */
    const uint8_t aliases[]={DV_KICK,DV_SNARE,DV_HATO,DV_TOM};
    for(uint32_t aidx=0;aidx<4;++aidx)for(uint32_t extended=0;extended<2;++extended){
        static ud_machine_t canonical;
        uint8_t oldwire[UD_KIT_WIRE],roundtrip[UD_KIT_WIRE];
        ud_init(&d);
        if(ud_kind_count(ENGI_DRUM)!=8||ud_set(&d,0,0,3,8)==0)return 110;
        ud_set(&d,0,0,3,aliases[aidx]);ud_set(&d,0,0,19,23);ud_set(&d,0,0,43,9);
        if(extended){ud_set(&d,0,0,52,19);ud_set(&d,0,0,56,1);}
        d.kit.pad[0].layer[0].kind=8+aidx;
        ud_kit_save(&d,oldwire);
        ud_init(&d);
        if(ud_kit_load(&d,oldwire,sizeof oldwire)||ud_get(&d,0,0,3)!=aliases[aidx]||ud_get(&d,0,0,19)!=23)return 111;
        if(ud_set(&d,0,0,3,aliases[aidx]))return 112;
        ud_kit_save(&d,roundtrip);
        if(memcmp(oldwire,roundtrip,sizeof oldwire))return 113;
        canonical=d;canonical.kit.pad[0].layer[0].kind=aliases[aidx];
        if(ud_hit(&d,36,110)!=1||ud_hit(&canonical,36,110)!=1)return 114;
        for(uint32_t block=0;block<256;++block){
            int32_t ll[CTL],rr[CTL];
            ud_render(&d,l,r);ud_render(&canonical,ll,rr);
            if(memcmp(l,ll,sizeof l)||memcmp(r,rr,sizeof r))return 115;
        }
    }
    puts("PASS four legacy DRUM-X aliases: hidden selectors, unchanged UDK2/UDK7 bytes, customized patch and bit-exact audio");
    /* Exercise the actual shared renderer with a quiet envelope above the
     * retirement threshold. The previous implementation froze here. */
    for(uint32_t model=2;model<4;++model)for(uint32_t kind=0;kind<12;++kind){
        ud_init(&d);
        ud_layer_init(&d.kit.pad[0].layer[0],models[model],kind);
        if(ud_hit(&d,36,110)!=1)return 105;
        ud_voice_t *v=&d.voice[0];
        if(model==2)v->state.legacy.ac.voice.body=v->state.legacy.ac.voice.transient=200;
        else v->state.legacy.ind.amp=v->state.legacy.ind.hit=200;
        for(uint32_t i=0;i<2000&&ud_awake(&d);++i)ud_render(&d,l,r);
        if(ud_awake(&d)){fprintf(stderr,"FAIL quiet voice stuck model=%u kind=%u\n",models[model],kind);return 106;}
        if(ud_busy(&d))return 107;
    }
    puts("PASS all 24 AC/IND quiet envelopes retire; storage silence gate opens");
    /* Default and shortened decays must also finish naturally, not just
     * manually seeded tail states. Check the complete real hit lifecycle. */
    for(uint32_t model=2;model<4;++model)for(uint32_t kind=0;kind<12;++kind){
        ud_init(&d);
        ud_layer_t *layer=&d.kit.pad[0].layer[0];
        ud_layer_init(layer,models[model],kind);
        layer->patch.noise.patch[1]=127;
        if(ud_hit(&d,36,110)!=1)return 108;
        for(uint32_t i=0;i<FS*30u/CTL&&ud_awake(&d);++i)ud_render(&d,l,r);
        if(ud_awake(&d)){fprintf(stderr,"FAIL shortened hit stuck model=%u kind=%u\n",models[model],kind);return 109;}
    }
    puts("PASS all 24 AC/IND shortened hits retire naturally");
    for(uint32_t a=0;a<4;++a)for(uint32_t b=0;b<4;++b){
        ud_init(&d);
        ud_pad_t *p=&d.kit.pad[0];
        ud_layer_init(&p->layer[0],models[a],0);
        ud_layer_init(&p->layer[1],models[b],0);
        p->layer[0].pan=-64;p->layer[1].pan=64;p->layer[1].delay=10;
        if(ud_hit(&d,36,110)!=2)return 2;
        uint64_t el=0,er=0;
        uint32_t delay=(FS*10u/1000u+CTL-1)/CTL;
        for(uint32_t i=0;i<delay;++i){ud_render(&d,l,r);el+=energy(l);er+=energy(r);}
        bad+=check(el>0&&!er,"A sounds left before independent B delay");
        er=0;for(uint32_t i=0;i<40;++i){ud_render(&d,l,r);er+=energy(r);}
        bad+=check(er>0,"B sounds right after delay");
        ud_panic(&d);bad+=check(!ud_render(&d,l,r)&&!energy(l)&&!energy(r),"panic clears both");
    }
    ud_init(&d);ud_layer_t *a=&d.kit.pad[0].layer[0],*b=&d.kit.pad[0].layer[1];
    ud_layer_init(a,ENGI_DRUMLAB,DLAB_KICK);ud_layer_init(b,ENGI_DRUMLAB,DLAB_KICK);
    a->patch.lab.pitch=12;b->patch.lab.pitch=85;a->vmax=63;b->vmin=64;
    bad+=check(ud_hit(&d,36,40)==1&&d.voice[0].cfg.patch.lab.pitch==12,"low-velocity A with independent patch");
    bad+=check(ud_hit(&d,36,100)==1&&d.voice[1].cfg.patch.lab.pitch==85,"high-velocity B with independent patch");
    a->patch.lab.pitch=50;bad+=check(d.voice[0].cfg.patch.lab.pitch==12,"edit cannot modify active voice snapshot");
    b->enabled=0;bad+=check(!ud_hit(&d,36,100),"disabled B");
    ud_init(&d);for(uint32_t p=0;p<UD_VOICES+4;++p)ud_hit(&d,d.kit.pad[p%UD_PADS].note,100);
    bad+=check(d.stolen==4&&ud_busy(&d)==UD_VOICES,"bounded voice pool");
    ud_init(&d);for(uint32_t p=0;p<UD_VOICES;++p)ud_hit(&d,d.kit.pad[p%UD_PADS].note,100);
    ud_render(&d,l,r);
    ud_hit(&d,d.kit.pad[12].note,100);
    bad+=check(d.tail[0].active&&d.tail[0].fade==UD_FADE_BLOCKS,"stolen hit retains bounded fade tail");
    for(uint32_t n=0;n<UD_FADE_BLOCKS;++n)ud_render(&d,l,r);
    bad+=check(!d.tail[0].active,"fade tail expires in six blocks");
    ud_panic(&d);bad+=check(!ud_render(&d,l,r),"panic also clears fade tails");
    ud_init(&d);
    ud_set(&d,0,1,2,ENGI_DRUMIND);ud_set(&d,0,1,5,32);ud_set(&d,0,1,16,91);
    ud_set(&d,15,0,2,ENGI_DRUMLAB);ud_set(&d,15,0,3,DLAB_CRASH);
    static uint8_t wire[UD_KIT_WIRE],original[UD_KIT_WIRE];
    ud_kit_save(&d,wire);memcpy(original,wire,sizeof wire);
    ud_init(&d);
    bad+=check(!ud_kit_load(&d,wire,sizeof wire),"portable kit imports");
    ud_kit_save(&d,wire);
    bad+=check(!memcmp(original,wire,sizeof wire),"kit roundtrip byte exact");
    wire[20]^=1;
    bad+=check(ud_kit_load(&d,wire,sizeof wire)==1,"corrupt checksum rejected");
    ud_kit_save(&d,wire);
    bad+=check(!memcmp(original,wire,sizeof wire),"failed import leaves kit intact");
    wire[12]=255;ud_put32(wire+8,ud_crc(wire+12,UD_KIT_PAYLOAD));
    bad+=check(ud_kit_load(&d,wire,sizeof wire)==2,"valid CRC but invalid MIDI note rejected");
    ud_init(&d);ud_set(&d,0,0,12,100);ud_set(&d,0,0,13,50);ud_set(&d,0,0,14,25);
    int32_t c[CTL],de[CTL],re[CTL];
    ud_hit(&d,36,100);ud_render_fx(&d,l,r,c,de,re);
    bad+=check(energy(c)>0&&energy(de)>0&&energy(re)>0,"one layer feeds all three sends simultaneously");
    for(uint32_t i=0;i<CTL;++i)if(c[i]){bad+=check(de[i]==c[i]/2&&re[i]==c[i]/4,"independent send amount ratios");break;}
    bad+=check(ud_get(&d,0,1,12)==0&&ud_get(&d,1,0,12)==0,"FX edits isolated from sibling and other pad");
    ud_init(&d);ud_hit(&d,36,100);ud_render(&d,l,r);uint64_t dry=energy(l);
    ud_init(&d);ud_set(&d,0,0,15,100);ud_hit(&d,36,100);ud_render(&d,l,r);
    bad+=check(energy(l)!=dry&&ud_distort(1234,0)==1234,"layer distortion changes audio, zero is transparent");
    ud_set(&d,0,0,12,99);ud_kit_save(&d,wire);ud_init(&d);
    bad+=check(!ud_kit_load(&d,wire,sizeof wire)&&ud_get(&d,0,0,12)==99&&ud_get(&d,0,0,15)==100,"FX values roundtrip");
    static uint8_t oldwire[1036];memcpy(oldwire,"UDK1",4);ud_put32(oldwire+4,1024);
    for(uint32_t i=0;i<16;++i){const ud_pad_t *p=&d.kit.pad[i];uint8_t *o=oldwire+12+i*64;o[0]=p->note;o[1]=p->enabled;memcpy(o+2,&p->layer[0],31);memcpy(o+33,&p->layer[1],31);}
    ud_put32(oldwire+8,ud_crc(oldwire+12,1024));
    bad+=check(!ud_kit_load(&d,oldwire,sizeof oldwire)&&ud_get(&d,0,0,12)==0&&ud_get(&d,0,0,15)==0,"UDK1 migration preserves kit and defaults FX off");
    /* Mixed models, two layers, delay and all FX. Partitioned rendering
     * must be bit-identical to rendering the entire pool in one call. */
    static ud_machine_t split;
    int32_t ll[CTL],rr[CTL],cc[CTL],dd[CTL],rv[CTL],l1[CTL],r1[CTL],c1[CTL],d1[CTL],r2[CTL];
    ud_init(&d);
    for(uint32_t p=0;p<6;++p)for(uint32_t j=0;j<2;++j){
        ud_layer_init(&d.kit.pad[p].layer[j],models[(p+j)%4],p);
        for(uint32_t f=12;f<=15;++f)ud_set(&d,p,j,f,(p*17+j*33+f)%101);
        ud_set(&d,p,j,7,j?3:0);ud_set(&d,p,j,5,(int32_t)p*20-50);
    }
    for(uint32_t p=0;p<6;++p)ud_hit(&d,36+p,105);
    split=d;int parity=1,shared=0;
    for(uint32_t block=0;block<150;++block){
        uint32_t mask=ud_split_mask(&split,4);if(mask&&mask!=UD_ALL_MASK)shared=1;
        ud_render_fx(&d,l,r,c,de,re);
        ud_render_range(&split,ll,rr,cc,dd,rv,UD_ALL_MASK&~mask);
        ud_render_range(&split,l1,r1,c1,d1,r2,mask);
        for(uint32_t i=0;i<CTL;++i)if(l[i]!=ll[i]+l1[i]||r[i]!=rr[i]+r1[i]||c[i]!=cc[i]+c1[i]||de[i]!=dd[i]+d1[i]||re[i]!=rv[i]+r2[i])parity=0;
    }
    bad+=check(shared&&parity&&!memcmp(&d,&split,sizeof d),"mixed dual-core partition is bit-exact for dry and all FX buses");
    /* Quiet-tail selection, attack protection and adaptive budget. */
    ud_init(&d);ud_limit(&d,4,0);
    for(uint32_t i=0;i<4;++i)ud_hit(&d,36+i,100);
    for(uint32_t i=0;i<4;++i){d.voice[i].rendered=UD_ATTACK_BLOCKS+1;d.voice[i].loudness=100+i*100;}
    d.voice[0].rendered=1;d.voice[0].loudness=1; /* quiet but fresh */
    d.voice[1].loudness=50;d.voice[2].loudness=5;
    d.voice[3].started=0;d.voice[3].wait=4;
    bad+=check(ud_victim(&d)==2,"quiet decaying hit selected ahead of fresh attack or pending hit");
    ud_hit(&d,40,100);
    bad+=check(d.voice[2].pad==4&&d.tail[0].pad==2&&d.tail[0].active,"quiet tail fades, new strike starts immediately");
    ud_budget(&d,8,1);
    bad+=check(d.limit==8&&d.tight,"CPU pressure does not shrink the governor cap to current occupancy");
    ud_hit(&d,41,100);
    bad+=check(ud_busy(&d)==5&&!d.tail[1].active,"tight CPU still permits hits within the governor cap");
    for(uint32_t i=0;i<4;i++)ud_hit(&d,42+i,100);
    bad+=check(ud_busy(&d)==8&&!d.tail[1].active,"tight CPU avoids extra fade synthesis at capacity");
    ud_limit(&d,2,1);
    bad+=check(ud_busy(&d)==2&&!d.tail[0].active,"emergency cap reduces real work and drops fade tails");
    ud_budget(&d,8,0);ud_hit(&d,42,100);
    bad+=check(ud_busy(&d)==3&&d.limit==8,"headroom restores growth");
    ud_init(&d);ud_weighted_budget(&d,12,UD_VOICES,0);
    for(uint32_t i=0;i<16u;++i){ud_set(&d,i,0,2,ENGI_DRUM);ud_set(&d,i,0,3,DV_KICK);ud_hit(&d,36+i,100);}
    bad+=check(ud_busy(&d)==16u&&ud_work(&d)==48u,"weighted cheap kicks: 16 voices in 12 reference units");
    ud_init(&d);ud_weighted_budget(&d,12,UD_VOICES,0);
    for(uint32_t i=0;i<16u;++i){ud_set(&d,i,0,2,ENGI_DRUMAC);ud_set(&d,i,0,3,AC_CRASH);ud_hit(&d,36+i,100);}
    bad+=check(ud_busy(&d)==8u&&ud_work(&d)==48u,"weighted expensive crashes: 8 voices in same budget");
    ud_weighted_budget(&d,6,UD_VOICES,1);
    bad+=check(ud_busy(&d)==4u&&ud_work(&d)<=24u,"weighted reduction removes real work");
    ud_init(&d);ud_weighted_budget(&d,28,8,0);
    for(uint32_t i=0;i<16u;++i)ud_hit(&d,36+i,100);
    bad+=check(ud_busy(&d)==8u,"physical one-core ceiling remains independent of budget");
    ud_init(&d);
    ud_set(&d,0,0,45,2);ud_set(&d,0,0,46,1);
    ud_set(&d,1,0,46,1);ud_set(&d,1,0,45,3);
    ud_set(&d,0,1,1,1);ud_set(&d,0,1,7,100);
    bad+=check(!ud_hit_from(&d,36,100,1,0),"MIDI channel mismatch ignored");
    bad+=check(ud_hit_from(&d,36,100,1,1)==2,"matching channel triggers both layers");
    ud_render(&d,l,r);
    ud_hit_from(&d,38,100,1,0);
    bad+=check(ud_busy(&d)==3,"unrelated pad does not choke");
    bad+=check(!ud_hit_from(&d,37,100,2,1)&&ud_busy(&d)==3,"filtered trigger does not choke");
    bad+=check(ud_hit_from(&d,37,100,2,2)==1&&ud_busy(&d)==2&&d.tail[0].active,"cross-channel/source choke fades prior hit and cancels pending layer");
    ud_panic(&d);
    ud_set(&d,1,0,0,36);ud_set(&d,1,0,45,2);
    bad+=check(ud_hit_from(&d,36,100,1,1)==3&&ud_busy(&d)==3,"duplicate mapped MIDI pads share one trigger event without mutual choke");
    ud_panic(&d);
    bad+=check(ud_hit_pad(&d,1,100)==1&&ud_busy(&d)==1,"local pad index bypasses duplicate map and channel filter");
    ud_kit_save(&d,wire);
    bad+=check(!memcmp(wire,"UDK3",4),"extended metadata uses UDK3");
    ud_init(&d);
    bad+=check(!ud_kit_load(&d,wire,sizeof wire)&&ud_get(&d,0,1,45)==2&&ud_get(&d,0,1,46)==1,"channel and choke survive wire roundtrip");
    ud_kit_save(&d,wire);wire[13]=(wire[13]&0xe1u)|30u;ud_put32(wire+8,ud_crc(wire+12,UD_KIT_PAYLOAD));
    bad+=check(ud_kit_load(&d,wire,sizeof wire)==2&&ud_get(&d,0,0,45)==2,"invalid packed channel rejected without changing kit");
    printf("Prototype: %u pads, %u layer configurations, %u bytes kit, %u bytes machine\n",UD_PADS,UD_PADS*2,(unsigned)sizeof(ud_kit_t),(unsigned)sizeof(ud_machine_t));
    return !!bad;
}
