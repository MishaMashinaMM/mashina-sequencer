#ifndef MASHINA_UNIFIED_DRUMS_C
#define MASHINA_UNIFIED_DRUMS_C
/* SPDX-License-Identifier: GPL-3.0-only
 * Experimental independent-pad synthesis core. No flash layout or MIDI/UI
 * integration yet. All synthesis kernels are the existing drum models.
 */
static volatile uint8_t ud_smp_flash_busy;
#if FELUCCA_UNIFIED_DRUMS
#include "unified_geometry.h"
static volatile uint8_t ud_preview_rx[16]; /* UI-only incoming channel activity */
static uint8_t ud_live_muted;
static uint8_t udl_io,ud_layout_ready; /* 1=bank commit, 2=layout initialization */
static int ud_layout_boot(void);
static int ud_range(uint32_t off,uint32_t n,uint32_t lo,uint32_t hi)
{return n&&off>=lo&&off<hi&&n<=hi-off;}
static int ud_smp_write_allowed(uint32_t off,uint32_t n);
static int ud_write_allowed(uint32_t off,uint32_t n)
{
    if(udl_io==4)return ud_layout_ready&&ud_smp_write_allowed(off,n);
    if(udl_io==3)return ud_layout_ready&&ud_range(off,n,0xCC000u,0xD0000u);
    if(udl_io){
        if(ud_range(off,n,UD_KIT_BASE,UD_KIT_END)||ud_range(off,n,0xD8000u,0xDA000u)||ud_range(off,n,0xD0000u,0xD6000u))return 1;
        return udl_io==2&&(ud_range(off,n,0xCC000u,0xD0000u)||ud_range(off,n,0xD6000u,0xD8000u)||
            ud_range(off,n,0xDA000u,0xDC000u)||ud_range(off,n,0xFC000u,0xFE000u));
    }
    return ud_layout_ready&&(ud_range(off,n,0xDA000u,0xDC000u)||ud_range(off,n,0xFC000u,0xFE000u));
}
#endif
#ifndef UD_CLASSIC
#define UD_CLASSIC 0
#endif
#if UD_CLASSIC
#include "classic/classic_api.h"
#endif
#define UD_SMP (FELUCCA_UNIFIED_DRUMS && UD_CLASSIC)
#define UD_SMP_MODEL 23u
#if UD_SMP
#define SMP_COMPACT_DRUMS 1
#include "drum_smp_play.h"
#undef SMP_COMPACT_DRUMS
static smp_play_bank_t ud_smp_bank;
static uint8_t ud_smp_write_target=255u;
static const char *ud_smp_name(uint32_t k){
    static const char empty[SMP_SLOTS][10]={"SAMPLE 01","SAMPLE 02","SAMPLE 03","SAMPLE 04","SAMPLE 05","SAMPLE 06","SAMPLE 07","SAMPLE 08","SAMPLE 09","SAMPLE 10","SAMPLE 11","SAMPLE 12","SAMPLE 13","SAMPLE 14","SAMPLE 15","SAMPLE 16"};
    return k<SMP_SLOTS&&ud_smp_bank.slot[k].len?ud_smp_bank.slot[k].name:empty[k&15u];
}
#endif
/* Storage permission is limited to a single sample bank,
 * and only while the sample transaction performs an individual operation. */
static int ud_smp_write_allowed(uint32_t off,uint32_t n)
{
#if UD_SMP
    if(ud_smp_flash_busy&&ud_smp_write_target==0u)
        for(unsigned s=0;s<SMP_BANK_SECTORS;++s){
            uint32_t lo=smp_sectors[ud_smp_write_target][s];
            if(ud_range(off,n,lo,lo+SMP_SECTOR))return 1;
        }
#else
    (void)off;(void)n;
#endif
    return 0;
}
static int ud_is_smp(uint32_t model){return UD_SMP&&model==UD_SMP_MODEL;}
static int ud_is_classic(uint32_t model){return UD_CLASSIC&&(model==21u||model==22u);}
/* Legacy DRUM-X kind IDs 8..11 were extra independently editable
 * MIDI lanes, not new instruments. Keep their wire IDs valid and intact
 * so old kits and project references round-trip byte for byte. Only the
 * selectable/rendered instrument is canonicalized. */
static uint32_t ud_sound_kind(uint32_t model,uint32_t kind)
{
    static const uint8_t aliases[]={DV_KICK,DV_SNARE,DV_HATO,DV_TOM};
    return model==ENGI_DRUM&&kind>=DV_NLANE&&kind<DV_NLANE12?aliases[kind-DV_NLANE]:kind;
}
static uint32_t ud_kind_count(uint32_t model){return ud_is_smp(model)?16u:ud_is_classic(model)?16u:model==ENGI_DRUM?DV_NLANE:model==ENGI_DRUMLAB?DLAB_KIND_COUNT:12u;}
#define UD_PADS 16u
#define UD_LAYERS 2u
#define UD_TRACKS 4u
#define UD_FADE_VOICES 4u
_Static_assert(UD_VOICES>=12u&&UD_VOICES+UD_FADE_VOICES<=32u,"voice partition mask capacity");
#define UD_ALL_MASK (0xffffffffu >> (32u-UD_VOICES-UD_FADE_VOICES))
#define UD_FADE_BLOCKS 6u
typedef union {
    struct { dx_lane_t patch; uint8_t morph,tune,tone,decay,noise,fm,fold,layer,colour,hands; } x;
    dlab_patch_t lab;
    uint8_t classic[8];
    struct { uint8_t patch[8],origin[8]; } noise;
} ud_patch_t;
typedef struct {
    uint8_t enabled,model,kind,level;
    int8_t pan,pitch; /* -64..64, -24..24 semitones */
    uint8_t delay,curve,vmin,vmax; /* ms, velocity curve, velocity range */
    ud_patch_t patch;
    uint8_t fx[4]; /* CHORUS, DELAY, REVERB, DISTORTION; each 0..100 */
    uint8_t vsound; /* velocity-to-timbre depth, 0..127 */
    uint8_t lfo_dest,lfo_shape,lfo_rate,lfo_depth;
    uint8_t banks; /* bit 0 MODE; bit 1 BANK A; bit 2 BANK B */
    uint8_t human_mode,human_depth,alt[2]; /* on bit, target bits; depth and hit gains */
} ud_layer_t;
typedef struct {
    uint8_t note,enabled,channel,choke; /* channel 0=omni, 1..16; choke 0=off, 1..7 */
    ud_layer_t layer[UD_LAYERS];
    uint8_t retrigger; /* 0 overlap, 1 restart both layers */
} ud_pad_t;
typedef struct {
    ud_pad_t pad[UD_PADS];
} ud_kit_t;
/* Shared distortion controls, but independent nonlinear/filter histories. */
static int16_t ud_fx_dist[3]; /* amount, type, tone */
static uint8_t ud_reso_note[UD_TRACKS];
typedef struct {int32_t hp,l1,l2,dc,cl,cb,hold;uint8_t hc,type;} ud_dist_state_t;
typedef struct {
    ud_dist_state_t dist;
    union {drum_voice_state_t legacy;
#if UD_CLASSIC
        ud_classic_state_t classic;
#endif
#if UD_SMP
        smp_voice_t smp;
#endif
    } state;
    ud_layer_t cfg; /* sounding notes retain their own settings on edit */
    uint32_t age,wait,lfo_phase;
    int32_t lfo_tone;
    uint16_t lfo_step;
    uint8_t active,started,pad,layer,velocity,fade,source,channel;
    uint8_t choke,track,hit_gain;
    int16_t pitch16;
    uint16_t loudness,rendered; /* recent post-level signal, rendered block age */
} ud_voice_t;
typedef struct {uint8_t rx,level,delay,fx[4],pad[16];int8_t pan,trn,fine;} udg_track_t;
typedef struct {
    ud_kit_t kit;
    ud_kit_t extra[UD_TRACKS-1];
    udg_track_t tracks[UD_TRACKS];
    uint8_t multi,selected,kit_ref[UD_TRACKS]; /* 0 unassigned; 1..32 = slot */
    ud_voice_t voice[UD_VOICES];
    ud_voice_t tail[UD_FADE_VOICES];
    uint32_t sequence,stolen,hard_steals,lfo_clock;
    uint32_t budget_steals; /* excludes intentional retriggers and chokes */
    uint8_t limit, tight; /* physical voice ceiling and fade policy */
    uint16_t cost_limit; /* zero = count-only standalone test mode */
    uint8_t bank_on,bank_pick; /* global live state: 0 neutral, 1 A, 2 B */
    uint8_t live_rx[3]; /* CC88–90: 0=saved RX, 1/2=temporary channel */
    uint16_t alt_phase[UD_TRACKS];
} ud_machine_t;

/* Preserve the configured receive channel for projects and snapshots. */
static uint32_t ud_effective_rx(const ud_machine_t *d,uint32_t t)
{return t<3u&&d->live_rx[t]?d->live_rx[t]:d->tracks[t].rx;}

#if FELUCCA_UNIFIED_DRUMS
#include "unified_randomization.h"
#endif

static void ud_layer_init(ud_layer_t *l,uint32_t model,uint32_t kind)
{
    memset(l,0,sizeof *l);
    l->enabled=1;l->model=(uint8_t)model;l->level=100;l->vmin=1;l->vmax=127;
    l->human_depth=25;l->alt[0]=l->alt[1]=100;
    if(model==ENGI_DRUM){
        uint32_t k=ud_sound_kind(model,kind%DV_NLANE12);
        l->kind=(uint8_t)k;
        l->patch.x.patch=DX_KIT_DEF[k];l->patch.x.layer=DX_LAY_DEF[k];
        l->patch.x.morph=64;l->patch.x.tune=l->patch.x.tone=l->patch.x.decay=l->patch.x.noise=64;
    }else if(model==ENGI_DRUMLAB){
        l->kind=(uint8_t)(kind%DLAB_KIND_COUNT);
        l->patch.lab=(dlab_patch_t){l->kind,34,24,96,115,95,55,118,74,110,20};
    }else if(model==ENGI_DRUMAC||model==ENGI_DRUMIND){
        l->kind=(uint8_t)(kind%12u);
        const preset_t *p=model==ENGI_DRUMAC?AC_PRESETS:IND_PRESETS;
        for(uint32_t i=0;i<8;++i)l->patch.noise.patch[i]=l->patch.noise.origin[i]=(uint8_t)p[0].e[i];
        if(model==ENGI_DRUMAC&&l->kind==AC_SNARE)l->patch.noise.patch[4]=l->patch.noise.origin[4]=43;
    }else if(ud_is_classic(model)){
        static const uint8_t defaults[8]={64,64,0,64,64,64,0,0};
        l->kind=(uint8_t)(kind%16u);memcpy(l->patch.classic,defaults,8);
    }else if(ud_is_smp(model)){l->kind=(uint8_t)(kind%16u);}
    else l->enabled=0;
}
static ud_kit_t *ud_track_kit(ud_machine_t *d,uint32_t t){return t?&d->extra[t-1]:&d->kit;}
static void ud_init_kit(ud_kit_t *kit,uint32_t model)
{
    for(uint32_t p=0;p<UD_PADS;++p){
        kit->pad[p].enabled=1;kit->pad[p].note=(uint8_t)(36+p);
        ud_layer_init(&kit->pad[p].layer[0],model,p%(ud_is_classic(model)?16u:12u));
        ud_layer_init(&kit->pad[p].layer[1],ENGI_DRUMLAB,DLAB_KICK);
        kit->pad[p].layer[1].enabled=0;
    }
}
static void ud_init(ud_machine_t *d)
{
    #if FELUCCA_UNIFIED_DRUMS
    if(ud_random_owner==d)ud_random_clear_all();
    #endif
    memset(d,0,sizeof *d);d->limit=UD_VOICES;
    memset(ud_fx_dist,0,sizeof ud_fx_dist);memset(ud_reso_note,0,sizeof ud_reso_note);
    ud_init_kit(&d->kit,ENGI_DRUM);
}
static void ud_enable_tracks(ud_machine_t *d)
{
    static const uint8_t models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND};
    static const uint8_t channels[]={10,1,2,3};
    d->multi=1;
    for(uint32_t t=0;t<UD_TRACKS;++t){
        udg_track_t *r=&d->tracks[t];
        memset(r,0,sizeof *r);r->rx=channels[t];r->level=100;
        r->fx[1]=r->fx[2]=r->fx[3]=100;
        memset(r->pad,100,sizeof r->pad);
        if(t)ud_init_kit(ud_track_kit(d,t),models[t]);
    }
}
static uint32_t ud_ratio(int32_t pitch16)
{
    if(!pitch16)return 4096;
    uint32_t base=pitch_inc(60u*16u);
    return (uint32_t)(((uint64_t)pitch_inc((uint32_t)clamp(60*16+pitch16,0,120*16))*4096u+base/2u)/base);
}
/* One independent oscillator per sounding layer. Phase is Q16 cycles;
 * FREE is anchored to the shared audio block clock; TRIG begins at onset.
 * No per-sample oscillator, float math or changes to the saved base patch. */
enum { UDLFO_LEVEL,UDLFO_PAN,UDLFO_PITCH,UDLFO_TONE,UDLFO_DIST,UDLFO_CHOR,UDLFO_DELAY,UDLFO_REVERB };
static uint32_t ud_lfo_rate10(uint32_t rate)
{return rate<40u?rate+1u:40u+5u*(rate-39u);}
static int32_t ud_lfo_mod(const ud_voice_t *v)
{
    const ud_layer_t *l=&v->cfg;
    if(!l->lfo_depth)return 0;
    uint32_t phase=(v->lfo_phase>>8)&255u,shape=l->lfo_shape%5u;
    int32_t x;
    if(shape==0){ /* integer sine approximation, zero at trigger */
        int32_t a=phase<128u?(int32_t)phase:(int32_t)phase-128;
        x=a*(128-a)/32;if(phase>=128u)x=-x;
    }else if(shape==1)x=phase<64u?(int32_t)phase*2:phase<192u?256-(int32_t)phase*2:(int32_t)phase*2-512;
    else if(shape==2)x=phase<128u?127:-127;
    else if(shape==3)x=(int32_t)phase-128;
    else{
        uint32_t h=(v->lfo_phase>>16)^((v->track*32u+v->pad*2u+v->layer+1u)*0x9e3779b9u);
        if(l->lfo_shape>=5u)h^=v->age;
        h^=h>>16;h*=0x7feb352du;h^=h>>15;
        x=(int32_t)(h&255u)-128;
    }
    return x*l->lfo_depth/128;
}
static int32_t ud_lfo_pitch(const ud_voice_t *v,int32_t modulation)
{return v->pitch16+(v->cfg.lfo_dest==UDLFO_PITCH?modulation*192/127:0);}
static void ud_start(ud_voice_t *v)
{
    const ud_layer_t *l=&v->cfg;
    uint32_t seed=0x13579BDFu^(v->age*0x9e3779b9u);
    int32_t pitch=ud_lfo_pitch(v,ud_lfo_mod(v));
    v->started=1;
    switch(l->model){
    case ENGI_DRUM: v->state.legacy.dx.x.rng=(int32_t)seed;dx_trigger(&v->state.legacy.dx.x);break;
    case ENGI_DRUMLAB:{
        dlab_patch_t p=l->patch.lab;p.kind=l->kind;
        dlab_trigger(&v->state.legacy.lab,&p,seed);
        int32_t note=(24+(int32_t)p.pitch*60/127)*16+pitch;
        v->state.legacy.lab.base_inc=pitch_inc((uint32_t)clamp(note,0,127*16));
        break;
    }
    case ENGI_DRUMAC:
        v->state.legacy.ac.voice.kind=l->kind;v->state.legacy.ac.voice.seed=seed?seed:1;
        v->state.legacy.ac.voice.body=v->state.legacy.ac.voice.transient=1<<24;
        v->state.legacy.ac.voice.active=1;break;
    case ENGI_DRUMIND:
        v->state.legacy.ind.kind=l->kind;v->state.legacy.ind.rng=seed?seed:1;
        v->state.legacy.ind.amp=v->state.legacy.ind.hit=1<<24;
        v->state.legacy.ind.active=1;break;
 #if UD_CLASSIC
    case UD_CLASSIC_808:ud_classic_start8(&v->state.classic,l->kind,v->velocity,seed,l->patch.classic,pitch);break;
    case UD_CLASSIC_909:ud_classic_start9(&v->state.classic,l->kind,v->velocity,seed,l->patch.classic,pitch);break;
 #endif
#if UD_SMP
    case UD_SMP_MODEL:v->active=smp_voice_start(&ud_smp_bank,&v->state.smp,l->kind,ud_ratio(pitch),FS);break;
#endif
    default:v->active=0;break;
    }
}
/* A new attack has priority over a decaying hit. Protect delayed
 * notes until they have played; if every candidate is pending, replace
 * the oldest pending note. Compare audible post-level recent amplitude
 * within each sounding class. Age breaks ties, including sequence wrap. */
#define UD_ATTACK_BLOCKS ((FS*12u+1000u*CTL-1u)/(1000u*CTL))
static uint32_t ud_rank(const ud_voice_t *v)
{
    if(!v->started)return 2u;
    return v->rendered<UD_ATTACK_BLOCKS?1u:0u;
}
static int ud_prefer_victim(const ud_voice_t *a,const ud_voice_t *b)
{
    uint32_t ra=ud_rank(a),rb=ud_rank(b);
    if(ra!=rb)return ra<rb;
    if(!ra&&a->loudness!=b->loudness)return a->loudness<b->loudness;
    return (int32_t)(a->age-b->age)<0;
}
static uint32_t ud_victim(const ud_machine_t *d)
{
    uint32_t best=UD_VOICES;
    for(uint32_t k=0;k<UD_VOICES;++k)
        if(d->voice[k].active&&(best==UD_VOICES||ud_prefer_victim(&d->voice[k],&d->voice[best])))best=k;
    return best;
}
/* Fade only voices which have actually emitted audio. Never add fade
 * work when the CPU is tight; emergency reduction also drops old tails. */
static void ud_retire(ud_machine_t *d,uint32_t slot,int allow_fade)
{
    ud_voice_t *v=&d->voice[slot];
    if(v->started&&v->rendered){
        uint32_t i=0;
        if(allow_fade)for(;i<UD_FADE_VOICES;++i)if(!d->tail[i].active)break;
        if(allow_fade&&i<UD_FADE_VOICES){
            d->tail[i]=*v;d->tail[i].fade=UD_FADE_BLOCKS;
        }else d->hard_steals++;
    }
    v->active=0;
    d->stolen++;
}
/* Provisional cost units, not FM1 measurements. A reference voice costs
 * four units. Reserve the full cost of pending hits and fade tails; do not
 * discount established decays until measured. */
#define UD_COST_REF 4u
#define UD_COST_MAX 10u
static uint32_t ud_layer_cost(const ud_machine_t *d,const ud_layer_t *l,uint32_t track)
{
    uint32_t w=4u,k=ud_sound_kind(l->model,l->kind);
    switch(l->model){
    case ENGI_DRUM:w=k==DV_KICK?3u:4u;break;
    case ENGI_DRUMLAB:w=k==DLAB_KICK?3u:k==DLAB_HEAVY_SNARE?5u:4u;break;
    case ENGI_DRUMAC:w=k==AC_KICK?4u:ac_is_metal(k)?6u:5u;break;
    case ENGI_DRUMIND:w=(k==IND_METAL||k==IND_WHISTLE||k==IND_SCREECH)?5u:4u;break;
    case 21u:w=k>=12u?6u:5u;break;
    case 22u:w=(k==7u||k==8u||k==13u||k==14u)?4u:5u;break;
#if UD_SMP
    case UD_SMP_MODEL:w=4u;break; /* conservative until target timing */
#endif
    }
    if(l->fx[3]||ud_fx_dist[0]||(d->multi&&d->tracks[track].fx[0])||
       (l->lfo_depth&&l->lfo_dest==UDLFO_DIST))++w;
    if(l->fx[0]||l->fx[1]||l->fx[2]||
       (l->lfo_depth&&l->lfo_dest>=UDLFO_CHOR))++w;
    if(l->lfo_depth&&l->lfo_dest==UDLFO_TONE)++w;
    return w;
}
static uint32_t ud_voice_cost(const ud_machine_t *d,const ud_voice_t *v)
{return ud_layer_cost(d,&v->cfg,v->track);}
static uint32_t ud_work(const ud_machine_t *d)
{
    uint32_t w=0;
    for(uint32_t k=0;k<UD_VOICES;++k)if(d->voice[k].active)w+=ud_voice_cost(d,&d->voice[k]);
    for(uint32_t k=0;k<UD_FADE_VOICES;++k)if(d->tail[k].active)w+=ud_voice_cost(d,&d->tail[k]);
    return w;
}
static int ud_drop_quiet_tail(ud_machine_t *d,uint32_t *work)
{
    uint32_t best=UD_FADE_VOICES;
    for(uint32_t i=0;i<UD_FADE_VOICES;++i)
        if(d->tail[i].active&&(best==UD_FADE_VOICES||ud_prefer_victim(&d->tail[i],&d->tail[best])))best=i;
    if(best==UD_FADE_VOICES)return 0;
    *work-=ud_voice_cost(d,&d->tail[best]);d->tail[best].active=0;return 1;
}
static uint32_t ud_trim_work(ud_machine_t *d,uint32_t work,uint32_t target)
{
    while(work>target){
        if(ud_drop_quiet_tail(d,&work))continue;
        uint32_t slot=ud_victim(d);if(slot==UD_VOICES)break;
        work-=ud_voice_cost(d,&d->voice[slot]);
        d->budget_steals++;ud_retire(d,slot,0);
    }
    return work;
}
static uint32_t ud_allocate(ud_machine_t *d,const ud_layer_t *l,uint32_t track)
{
    if(d->cost_limit){
        uint32_t incoming=ud_layer_cost(d,l,track);
        if(incoming>d->cost_limit)return UD_VOICES;
        ud_trim_work(d,ud_work(d),d->cost_limit-incoming);
    }
    uint32_t free=UD_VOICES,busy=0;
    for(uint32_t k=0;k<UD_VOICES;++k){
        if(!d->voice[k].active){if(free==UD_VOICES)free=k;}
        else busy++;
    }
    if(free<UD_VOICES&&busy<d->limit)return free;
    uint32_t slot=ud_victim(d);
    if(slot==UD_VOICES)return free;
    d->budget_steals++;
    ud_retire(d,slot,!d->tight);
    return slot;
}
static int ud_bank_allows(const ud_machine_t *d,const ud_layer_t *l)
{return !d->bank_on||!d->bank_pick||!(l->banks&1u)||(l->banks&(1u<<d->bank_pick));}
/* Fade in place (no additional voice allocation), including large bank changes.
 * Delayed attacks have not emitted sound, so cancel them immediately. */
static void ud_bank_refresh(ud_machine_t *d)
{
    for(uint32_t k=0;k<UD_VOICES;++k){
        ud_voice_t *v=&d->voice[k];
        if(!v->active||v->fade)continue;
        const ud_layer_t *l=&ud_track_kit(d,v->track)->pad[v->pad].layer[v->layer];
        if(ud_bank_allows(d,l))continue;
        if(v->started&&v->rendered)v->fade=UD_FADE_BLOCKS;
        else v->active=0;
    }
}
static int ud_layer_accepts(const ud_machine_t *d,const ud_layer_t *l,uint32_t velocity)
{
#if UD_SMP
    if(ud_is_smp(l->model))return ud_bank_allows(d,l)&&l->enabled&&velocity>=l->vmin&&velocity<=l->vmax&&l->level&&l->kind<16u&&ud_smp_bank.slot[l->kind].len;
#endif
    return ud_bank_allows(d,l)&&l->enabled&&velocity>=l->vmin&&velocity<=l->vmax&&l->level&&
        ((l->model==ENGI_DRUM&&l->kind<12)||(l->model==ENGI_DRUMLAB&&l->kind<DLAB_KIND_COUNT)||
        ((l->model==ENGI_DRUMAC||l->model==ENGI_DRUMIND)&&l->kind<12)||(ud_is_classic(l->model)&&l->kind<16));
}
static int ud_pad_accepts(const ud_machine_t *d,const ud_pad_t *p,uint32_t velocity)
{return p->enabled&&(ud_layer_accepts(d,&p->layer[0],velocity)||ud_layer_accepts(d,&p->layer[1],velocity));}
/* Choke old hits once per incoming event, before starting any new layer.
 * This preserves simultaneous A/B and intentional duplicate MIDI mappings.
 * Pending delayed hits in the group are canceled. Existing FX returns ring. */
static void ud_choke(ud_machine_t *d,uint32_t track,uint32_t groups)
{
    if(!groups)return;
    for(uint32_t k=0;k<UD_VOICES;++k){
        ud_voice_t *v=&d->voice[k];
        if(v->active&&v->track==track&&v->choke&&(groups&(1u<<v->choke)))ud_retire(d,k,!d->tight);
    }
}
/* Snapshot-only timbre modulation: MIDI strike strength, independent of volume curve.
 * A depth of zero preserves existing sounds; midpoint velocity is neutral. */
static void ud_tone_delta(ud_layer_t *l,int32_t delta)
{
    switch(l->model){
    case ENGI_DRUM:l->patch.x.tone=clamp((int32_t)l->patch.x.tone+delta,0,127);break;
    case ENGI_DRUMLAB:l->patch.lab.tone=clamp((int32_t)l->patch.lab.tone+delta,0,127);break;
    case ENGI_DRUMAC:l->patch.noise.patch[5]=clamp((int32_t)l->patch.noise.patch[5]+delta,0,127);break;
    case ENGI_DRUMIND:l->patch.noise.patch[3]=clamp((int32_t)l->patch.noise.patch[3]+delta,0,127);break;
    default:if(ud_is_classic(l->model))l->patch.classic[3]=clamp((int32_t)l->patch.classic[3]+delta,0,127);break;
    }
}
static void ud_velocity_sound(ud_layer_t *l,uint32_t velocity)
{if(l->vsound)ud_tone_delta(l,((int32_t)velocity-64)*(int32_t)l->vsound/127);}
enum { UDH_ALL,UDH_PITCH,UDH_VELOCITY,UDH_TIMING,UDH_TONE };
static uint32_t ud_human_random(uint32_t *state)
{
    uint32_t x=*state;x^=x<<13;x^=x>>17;x^=x<<5;*state=x;return x>>24;
}
static int32_t ud_human_delta(uint32_t *state,int32_t range,uint32_t depth)
{return ((int32_t)ud_human_random(state)-128)*range*(int32_t)depth/12800;}
/* Per-hit randomization only; always use the unmodified kit for eligibility. */
static uint32_t ud_humanize(ud_voice_t *v)
{
    const ud_layer_t *l=&v->cfg;
    if(!(l->human_mode&1u))return 0;
    uint32_t target=l->human_mode>>1,depth=l->human_depth;
    uint32_t rng=(v->age*0x9e3779b9u)^0x48554d41u;if(!rng)rng=1;
    if(!target||target==UDH_PITCH)v->pitch16+=ud_human_delta(&rng,16,depth);
    if(!target||target==UDH_VELOCITY)v->velocity=clamp((int32_t)v->velocity+ud_human_delta(&rng,v->velocity/5,depth),1,127);
    if(!target||target==UDH_TONE)ud_tone_delta(&v->cfg,ud_human_delta(&rng,32,depth));
    if(!target||target==UDH_TIMING)return ud_human_random(&rng)*20u*depth/25500u;
    return 0;
}
static uint32_t ud_alt_row(const ud_machine_t *d,const ud_pad_t *p,uint32_t track,uint32_t pad)
{
    return (p->layer[0].alt[0]!=p->layer[0].alt[1]||p->layer[1].alt[0]!=p->layer[1].alt[1])?((d->alt_phase[track]>>pad)&1u):0;
}
static int ud_alt_audible(const ud_machine_t *d,const ud_pad_t *p,uint32_t velocity,uint32_t row)
{return (p->layer[0].alt[row]&&ud_layer_accepts(d,&p->layer[0],velocity))||(p->layer[1].alt[row]&&ud_layer_accepts(d,&p->layer[1],velocity));}
static uint32_t ud_trigger_pad(ud_machine_t *d,uint32_t track,uint32_t p,uint32_t velocity,uint32_t source,uint32_t channel)
{
    uint32_t n=0;
    const ud_pad_t *pad=&ud_track_kit(d,track)->pad[p];
    uint32_t row=ud_alt_row(d,pad,track,p);
    /* Even a silent alternate row consumes the strike. No choke or restart
     * if neither layer will actually sound. */
    d->alt_phase[track]^=(uint16_t)(1u<<p);
    if(!ud_alt_audible(d,pad,velocity,row))return 0;
    if(d->multi)ud_reso_note[track]=pad->note+1u;
    if(pad->retrigger)for(uint32_t k=0;k<UD_VOICES;++k){
        ud_voice_t *old=&d->voice[k];
        if(old->active&&old->track==track&&old->pad==p)ud_retire(d,k,!d->tight);
    }
        for(uint32_t j=0;j<UD_LAYERS;++j){
            const ud_layer_t *l=&pad->layer[j];
            if(!l->alt[row]||!ud_layer_accepts(d,l,velocity))continue;
            uint32_t slot=ud_allocate(d,l,track);
            if(slot==UD_VOICES)continue;
            ud_voice_t *v=&d->voice[slot];memset(v,0,sizeof *v);
            v->cfg=*l;v->hit_gain=l->alt[row];ud_velocity_sound(&v->cfg,velocity);v->track=(uint8_t)track;v->pitch16=l->pitch*16;v->choke=pad->choke;v->age=++d->sequence;v->pad=(uint8_t)p;v->layer=(uint8_t)j;
            uint32_t vel=velocity;
            if(l->curve==DPERF_SOFT)vel=127-(127-vel)*(127-vel)/127;
            else if(l->curve==DPERF_HARD)vel=(vel*vel+63)/127;
            else if(l->curve==DPERF_FIXED)vel=100;
            v->velocity=(uint8_t)(vel?vel:1);v->loudness=65535u;v->active=1;v->source=(uint8_t)source;v->channel=(uint8_t)channel;
            /* Block-quantized for the prototype; independent layer timing. */
            uint32_t ms=l->delay+ud_humanize(v);
            if(d->multi){
                const udg_track_t *r=&d->tracks[track];
                v->pitch16+=(int32_t)r->trn*16+(int32_t)r->fine*16/100;
                ms+=r->delay;
            }
            v->wait=((FS*ms+999)/1000+CTL-1)/CTL;
            if(l->lfo_depth){
                v->lfo_step=(uint16_t)((65536u*CTL*ud_lfo_rate10(l->lfo_rate)+5u*FS)/(10u*FS));
                if(l->lfo_shape<5u)v->lfo_phase=(d->lfo_clock+v->wait)*v->lfo_step;
            }
            if(!v->wait)ud_start(v);
            n++;
        }
    return n;
}
static uint32_t ud_hit_track_pad(ud_machine_t *d,uint32_t track,uint32_t p,uint32_t velocity)
{
    if(ud_smp_flash_busy||ud_live_muted||track>=UD_TRACKS||p>=UD_PADS||!velocity||velocity>127)return 0;
    const ud_pad_t *pad=&ud_track_kit(d,track)->pad[p];
    if(!ud_pad_accepts(d,pad,velocity))return 0;
    if(pad->choke&&ud_alt_audible(d,pad,velocity,ud_alt_row(d,pad,track,p)))ud_choke(d,track,1u<<pad->choke);
    return ud_trigger_pad(d,track,p,velocity,0,0);
}
static uint32_t ud_hit_pad(ud_machine_t *d,uint32_t p,uint32_t velocity)
{return ud_hit_track_pad(d,d->multi?d->selected:0,p,velocity);}
static uint32_t ud_hit_from(ud_machine_t *d,uint32_t note,uint32_t velocity,uint32_t source,uint32_t channel)
{
    uint32_t n=0;
    if(ud_smp_flash_busy||ud_live_muted||!velocity||velocity>127||note>127||channel>15)return 0;
    for(uint32_t t=0;t<(d->multi?UD_TRACKS:1u);++t){
        uint32_t rx=ud_effective_rx(d,t);
        if(d->multi&&rx&&rx!=channel+1)continue;
        uint32_t match=0,groups=0;
        const ud_kit_t *kit=ud_track_kit(d,t);
        for(uint32_t p=0;p<UD_PADS;++p){
            const ud_pad_t *pad=&kit->pad[p];
            if(pad->note!=note||(pad->channel&&pad->channel!=channel+1)||!ud_pad_accepts(d,pad,velocity))continue;
            match|=1u<<p;if(pad->choke&&ud_alt_audible(d,pad,velocity,ud_alt_row(d,pad,t,p)))groups|=1u<<pad->choke;
        }
        ud_choke(d,t,groups);
        for(uint32_t p=0;p<UD_PADS;++p)if(match&(1u<<p))n+=ud_trigger_pad(d,t,p,velocity,source,channel);
    }
    return n;
}
static uint32_t ud_hit(ud_machine_t *d,uint32_t note,uint32_t velocity){return ud_hit_from(d,note,velocity,0,0);}
static uint32_t ud_busy(const ud_machine_t *d)
{
    uint32_t n=0;for(uint32_t i=0;i<UD_VOICES;++i)n+=!!d->voice[i].active;return n;
}
static int ud_awake(const ud_machine_t *d)
{
    if(ud_busy(d))return 1;for(uint32_t i=0;i<UD_FADE_VOICES;++i)if(d->tail[i].active)return 1;return 0;
}
/* Link loss and channel panic must not silence another controller. */
static void ud_release_source(ud_machine_t *d,uint32_t source,uint32_t channel)
{
    for(uint32_t i=0;i<UD_VOICES+UD_FADE_VOICES;++i){
        ud_voice_t *v=i<UD_VOICES?&d->voice[i]:&d->tail[i-UD_VOICES];
        if(v->active&&v->source==source&&(channel>=16||v->channel==channel))v->active=0;
    }
}
static void ud_limit(ud_machine_t *d,uint32_t limit,int emergency)
{
    d->limit=(uint8_t)clamp(limit,1,UD_VOICES);
    if(emergency)memset(d->tail,0,sizeof d->tail);
    uint32_t busy=ud_busy(d);
    while(busy>d->limit){
        uint32_t victim=ud_victim(d);
        if(victim==UD_VOICES)break;
        d->budget_steals++;
        ud_retire(d,victim,0); /* reduction must really remove synthesis work */
        busy--;
    }
}
static void ud_budget(ud_machine_t *d,uint32_t limit,int tight)
{
    /* The measured governor owns the cap. Transient pressure suppresses
     * extra fade synthesis, but must not turn two sounding voices into a
     * two-voice ceiling for the next hit. */
    d->tight=(uint8_t)!!tight;
    ud_limit(d,limit,0);
}
static void ud_weighted_budget(ud_machine_t *d,uint32_t equivalents,uint32_t ceiling,int tight)
{
    d->cost_limit=(uint16_t)(equivalents*UD_COST_REF);
    d->tight=(uint8_t)!!tight;
    if(d->limit!=ceiling)ud_limit(d,ceiling,0);
    ud_trim_work(d,ud_work(d),d->cost_limit);
}
static void ud_panic(ud_machine_t *d){memset(d->voice,0,sizeof d->voice);memset(d->tail,0,sizeof d->tail);}
/* Symmetric, stateless layer distortion. At zero the sample is unchanged.
 * More amount adds drive and blends in saturation; no shared distortion
 * state and no other layer is affected. */
static int32_t ud_distort(int32_t x,uint32_t amt)
{
    if(!amt)return x;
    x=clamp(x,-262144,262144);
    int32_t wet=softclip(x*(100+7*(int32_t)amt)/100);
    return (x*(100-(int32_t)amt)+wet*(int32_t)amt)/100;
}
/* The original MASHINA distortion models, adapted to independent drum
 * voices. The neutral global setting retains the existing layer soft drive.
 * New modes use the original drive/shape/filter equations, with per-voice
 * history copied along with a stolen voice into its fade tail. */
static void ud_distort_block(ud_voice_t *v,int32_t *y,uint32_t amt){
    if(!amt)return;
    uint32_t type=(uint32_t)clamp(ud_fx_dist[1],0,5);
    int32_t tone=ud_fx_dist[2];
    ud_dist_state_t *s=&v->dist;
    if(!type&&!tone){for(uint32_t i=0;i<CTL;++i)y[i]=ud_distort(y[i],amt);return;}
    if(s->type!=type+1){memset(s,0,sizeof *s);s->type=type+1;}
    int32_t d=amt*127/100,g=4096+d*d*2;
    int32_t k=type==5?clamp(14500+tone*90,9000,20000):clamp(32000-d*95+tone*300,2500,32767);
    int32_t mk=type==5?24000-d*70:(type>=1&&type<=3?30000-d*60:30000-d*120);
    for(uint32_t i=0;i<CTL;++i){
        int32_t raw=clamp(y[i],-262144,262144);
        s->hp+=(raw-s->hp+64)>>7;
        int32_t x=clamp(raw-s->hp,-230000,230000),z=((x>>2)*g)>>10,a;
        switch(type){
        case 1:z=clamp(z,-22000,22000);break;
        case 2:z=clamp(z,-110000,110000);for(uint32_t j=0;j<3;++j)z=z>22000?44000-z:z< -22000?-44000-z:z;break;
        case 3:
            if(!s->hc){uint32_t sh=4u+(uint32_t)d/12u;s->hold=(int32_t)((uint32_t)(clamp(x,-131072,131068)>>sh)<<sh);s->hc=1u+d/12u;}
            --s->hc;z=clamp(((s->hold>>2)*g)>>10,-26000,26000);break;
        case 4:a=x<0?-x:x;s->dc+=(a-s->dc)>>9;z=softclip((((a-s->dc)>>2)*g)>>10);break;
        case 5:a=softclip(clamp(z+(z>>1),-400000,400000)+7000)-softclip(7000);s->dc+=(a-s->dc)>>6;a-=s->dc;
            z=softclip(((a*(24+d))>>4)-3500)-softclip(-3500);break;
        default:z=softclip(z+2400)-softclip(2400);break;
        }
        s->l1+=mulq15(z-s->l1,k);s->l2+=mulq15(s->l1-s->l2,k);z=s->l2;
        if(type==5){a=z-s->cl-mulq15(s->cb,21000);s->cb=clamp(s->cb+mulq15(a,8400),-90000,90000);s->cl=clamp(s->cl+mulq15(s->cb,8400),-90000,90000);z+=mulq15(s->cb,19660);}
        z=mulq15(z,mk);
        y[i]=(raw*(100-(int32_t)amt)+z*(int32_t)amt)/100;
    }
}
/* Separate output arrays allow a later core-1 renderer to sum its own
 * dry stereo and all three sends without concurrent writes. */
/* All these buffers are aligned int32_t audio samples. The target's
 * generic memset clears bytes; use word stores and avoid clearing scratch
 * for inactive/pending slots altogether. */
static inline void ud_clear_samples(int32_t *p)
{
    for(uint32_t i=0;i<CTL;++i)p[i]=0;
}
/* Exact signed truncating gain division, without a wide divide per sample.
 * For 0 <= gain < D, floor(gain*2^32/D) underestimates the ratio by
 * less than 2^-32. For a 32-bit magnitude the quotient is therefore
 * exact or one too small. One comparison corrects that last unit.
 * Compute the reciprocal once per voice block. */
#define UD_GAIN_DEN (16129u*127u)
static inline uint32_t ud_gain_scale(uint32_t gain)
{
    return gain<UD_GAIN_DEN?(uint32_t)(((uint64_t)gain<<32)/UD_GAIN_DEN):0u;
}
static inline int32_t ud_gain_sample(int32_t sample,int32_t gain,uint32_t scale)
{
    if(gain==(int32_t)UD_GAIN_DEN)return sample;
    if(!gain)return 0;
    if((uint32_t)gain>UD_GAIN_DEN)
        return (int32_t)(((int64_t)sample*gain)/(int32_t)UD_GAIN_DEN);
    uint32_t mag=sample<0?0u-(uint32_t)sample:(uint32_t)sample;
    uint32_t q=(uint32_t)(((uint64_t)mag*scale)>>32);
    if((uint64_t)(q+1u)*UD_GAIN_DEN<=(uint64_t)mag*(uint32_t)gain)++q;
    return sample<0?(int32_t)(0u-q):(int32_t)q;
}
/* Same signed truncation as the wide reference. Ordinary audio is
 * comfortably inside the safe 32-bit product range; retain the wide
 * fallback for every possible int32 input, including saturated signals. */
static inline int32_t ud_send_sample(int32_t x,uint32_t send)
{
    if(send==100u)return x;
    if((uint32_t)x+21474836u<=42949672u)
        return x*(int32_t)send/100;
    return (int32_t)(((int64_t)x*send)/100);
}
/* Opt-in physical timing capture. In single-core mode store min/peak
 * timer ticks and count for each instrument's attack and steady render. */
#if FELUCCA_UNIFIED_DRUMS && !defined(FELUCCA_WEB) && !defined(MASHINA_HOST_TEST)
#define UD_COST_TIMING 1
static volatile uint8_t ud_cost_profile_on;
typedef struct {uint16_t min,peak,count;} ud_cost_sample_t;
static ud_cost_sample_t ud_cost_samples[6][16][2];
static uint32_t ud_cost_model_index(uint32_t model)
{
    switch(model){
    case ENGI_DRUM:return 0;case ENGI_DRUMLAB:return 1;
    case ENGI_DRUMAC:return 2;case ENGI_DRUMIND:return 3;
    case 21u:return 4;case 22u:return 5;default:return 6;
    }
}
static void ud_cost_record(const ud_voice_t *v,uint32_t stage,uint32_t ticks)
{
    uint32_t m=ud_cost_model_index(v->cfg.model),k=ud_sound_kind(v->cfg.model,v->cfg.kind);
    if(m>=6u||k>=16u)return;
    ud_cost_sample_t *r=&ud_cost_samples[m][k][stage];
    uint16_t t=(uint16_t)(ticks>65535u?65535u:ticks);
    if(!r->count||t<r->min)r->min=t;
    if(t>r->peak)r->peak=t;
    if(r->count<65535u)++r->count;
}
#endif
static uint32_t ud_render_range(ud_machine_t *d,int32_t *left,int32_t *right,
    int32_t *chor,int32_t *delay,int32_t *rev,uint32_t mask)
{
    uint32_t count=0;
    /* Exactly one of the disjoint renderer masks owns bit zero. The clock
     * is read only when creating hits on core 0 before dispatching work. */
    if(mask&1u)++d->lfo_clock;
    ud_clear_samples(left);ud_clear_samples(right);
    if(chor)ud_clear_samples(chor);
    if(delay)ud_clear_samples(delay);
    if(rev)ud_clear_samples(rev);
    for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k){
        if(!(mask&(1u<<k)))continue;
        ud_voice_t *v=k<UD_VOICES?&d->voice[k]:&d->tail[k-UD_VOICES];const ud_layer_t *l=&v->cfg;
        if(!v->active)continue;
        if(!v->started){
            if(v->wait){--v->wait;continue;}
            ud_start(v);
        }
        #if UD_COST_TIMING
        uint32_t measured=ud_cost_profile_on&&mask==UD_ALL_MASK;
        uint32_t stage=v->rendered>=UD_ATTACK_BLOCKS,t0=measured?fm1_ticks():0;
        #endif
        int32_t y[CTL];
        ud_clear_samples(y);
        count++;
        int32_t mod=ud_lfo_mod(v),pitch=ud_lfo_pitch(v,mod);
        v->lfo_phase+=v->lfo_step;
        vmod_t m={0};m.amp0=m.amp1=32767;
        int32_t kit[8]={0},origin[8];
        switch(l->model){
        case ENGI_DRUM:
            dx_run_core(&l->patch.x.patch,ud_sound_kind(l->model,l->kind),&v->state.legacy.dx.x,l->patch.x.morph,
              pitch+((int32_t)l->patch.x.tune-64)*3,
              (int32_t)l->patch.x.decay-64,(int32_t)l->patch.x.tone-64,
              (int32_t)l->patch.x.noise-64,l->patch.x.fold,l->patch.x.fm,y,CTL,
              l->patch.x.layer,l->patch.x.colour,l->patch.x.hands);
            v->active=v->state.legacy.dx.x.live||v->state.legacy.dx.x.trig;break;
        case ENGI_DRUMLAB:{
            dlab_patch_t p=l->patch.lab;p.kind=l->kind;
            if(l->lfo_depth&&l->lfo_dest==UDLFO_PITCH)v->state.legacy.lab.base_inc=pitch_inc((uint32_t)clamp((24+(int32_t)p.pitch*60/127)*16+pitch,0,127*16));
            if(p.kind==DLAB_HEAVY_SNARE)dlab_run_heavy_snare(&v->state.legacy.lab,&p,y,CTL);
            else if(p.kind==DLAB_KICK||p.kind==DLAB_SNARE)dlab_run(&v->state.legacy.lab,&p,y,CTL);
            else dlab_run_extra(&v->state.legacy.lab,&p,y,CTL);
            v->active=v->state.legacy.lab.active;break;
        }
        case ENGI_DRUMAC:
            for(uint32_t f=0;f<8;++f)origin[f]=l->patch.noise.origin[f];
            ac_render_core(&v->state.legacy.ac.voice,v->state.legacy.ac.plate,l->patch.noise.patch,
                origin,kit,ud_ratio(pitch),pitch/16,32768,0,0,0,y,CTL,&m);
            v->active=v->state.legacy.ac.voice.active;break;
        case ENGI_DRUMIND:
            for(uint32_t f=0;f<8;++f)origin[f]=l->patch.noise.origin[f];
            ind_render_core(&v->state.legacy.ind,l->patch.noise.patch,origin,kit,
                ud_ratio(pitch),32768,0,0,0,y,CTL,&m);
            v->active=v->state.legacy.ind.active;break;
 #if UD_CLASSIC
        case UD_CLASSIC_808:v->active=ud_classic_render8(&v->state.classic,y,CTL);break;
        case UD_CLASSIC_909:v->active=ud_classic_render9(&v->state.classic,y,CTL);break;
 #endif
#if UD_SMP
        case UD_SMP_MODEL:v->active=smp_voice_render(&ud_smp_bank,&v->state.smp,y,CTL);break;
#endif
        default:v->active=0;break;
        }
        int32_t level=l->level,pan=l->pan;
        if(l->lfo_dest==UDLFO_LEVEL)level=clamp(level+mod/2,0,127);
        if(l->lfo_dest==UDLFO_PAN)pan=clamp(pan+mod/2,-64,64);
        if(l->lfo_depth&&l->lfo_dest==UDLFO_TONE){
            /* Bipolar upper-mid/treble shelf, shared by all six engines. */
            for(uint32_t i=0;i<CTL;++i){int32_t x=clamp(y[i],-262144,262144);
                v->lfo_tone+=(x-v->lfo_tone)>>2;
                y[i]=x+(x-v->lfo_tone)*mod/256;}
        }
        int32_t gain=level*level*(ud_is_classic(l->model)?127:v->velocity); /* classic source already implements velocity */
        if(v->hit_gain!=100)gain=gain*v->hit_gain/100;
        uint32_t dist=l->fx[3],cs=l->fx[0],ds=l->fx[1],rs=l->fx[2];
        if(l->lfo_depth){int32_t a=mod*100/127;
            switch(l->lfo_dest){case UDLFO_DIST:dist=clamp((int32_t)dist+a,0,100);break;
            case UDLFO_CHOR:cs=clamp((int32_t)cs+a,0,100);break;
            case UDLFO_DELAY:ds=clamp((int32_t)ds+a,0,100);break;
            case UDLFO_REVERB:rs=clamp((int32_t)rs+a,0,100);break;default:break;}
        }
        if(d->multi){
            const udg_track_t *r=&d->tracks[v->track];
            gain=(int32_t)((int64_t)gain*r->level*r->pad[v->pad]/10000);
            pan=clamp(pan+r->pan,-64,64);
            dist=clamp(dist+r->fx[0],0,100);
            cs=cs*r->fx[1]/100;ds=ds*r->fx[2]/100;rs=rs*r->fx[3]/100;
        }
        dist=clamp((int32_t)dist+ud_fx_dist[0]*100/127,0,100);
        ud_distort_block(v,y,dist);
        uint32_t peak=0,scale=ud_gain_scale((uint32_t)gain);
        int32_t pl=pan>0?64-pan:64,pr=pan<0?64+pan:64;
        uint32_t sendmask=(chor&&cs?1u:0u)|(delay&&ds?2u:0u)|(rev&&rs?4u:0u);
        for(uint32_t i=0;i<CTL;++i){
            int32_t x=ud_gain_sample(y[i],gain,scale);
            uint32_t amp=(uint32_t)(x<0?-(int64_t)x:x);if(amp>peak)peak=amp;
            if(v->fade)x=x*(int32_t)(v->fade*CTL-i)/(int32_t)(UD_FADE_BLOCKS*CTL);
            /* Keep the original signed truncation on the attenuated side. */
            int32_t xl=pl==64?x:x*pl/64,xr=pr==64?x:x*pr/64;
            left[i]+=xl;right[i]+=xr;
            /* Post-level, post-distortion, post-pan mono sends into the
             * three shared stereo-return processors, not serial FX. */
            if(sendmask){
                int32_t mono=(xl+xr)/2;
                if(sendmask&1u)chor[i]+=ud_send_sample(mono,cs);
                if(sendmask&2u)delay[i]+=ud_send_sample(mono,ds);
                if(sendmask&4u)rev[i]+=ud_send_sample(mono,rs);
            }
        }
        v->loudness=(uint16_t)(peak>65535u?65535u:peak);
        if(v->rendered<65535u)v->rendered++;
        if(v->fade&&!--v->fade)v->active=0;
        #if UD_COST_TIMING
        if(measured)ud_cost_record(v,stage,fm1_ticks()-t0);
        #endif
    }
    return count;
}

static uint32_t ud_render_fx(ud_machine_t *d,int32_t *l,int32_t *r,int32_t *c,int32_t *de,int32_t *re)
{return ud_render_range(d,l,r,c,de,re,UD_ALL_MASK);}
static uint32_t ud_render(ud_machine_t *d,int32_t *l,int32_t *r)
{return ud_render_fx(d,l,r,0,0,0);}

/* Greedy workload split, largest estimated kernels first. The buses
 * have a core-1 head start in the estimate, so that core need not take
 * half the voices while running expensive shared effects. Voices waiting
 * for a delayed onset stay on core 0 until their next block is due. */
static uint32_t ud_split_mask_ex(const ud_machine_t *d,uint32_t fx_cost,uint32_t *core0_cost)
{
    uint32_t buckets[UD_COST_MAX+1]={0},mask=0,c0=0,c1=fx_cost;
    for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k){
        const ud_voice_t *v=k<UD_VOICES?&d->voice[k]:&d->tail[k-UD_VOICES];
        /* Pending classic onsets use core 0's shared setup workspace, never core 1. */
        if(!v->active||(!v->started&&v->wait))continue;
        uint32_t weight=d->cost_limit?ud_voice_cost(d,v):
            (ud_is_classic(v->cfg.model)?5u:v->cfg.model==ENGI_DRUMAC?4u:v->cfg.model==ENGI_DRUMIND?3u:2u)
            +(v->cfg.fx[3]!=0||(d->multi&&d->tracks[v->track].fx[0]!=0));
        if(!v->started&&ud_is_classic(v->cfg.model)){if(d->cost_limit)c0+=weight;continue;}
        buckets[weight]|=1u<<k;
    }
    /* Lowest set bit first preserves the old ascending index tie order.
     * No full-pool scans for empty buckets or unoccupied slots. */
    for(uint32_t w=UD_COST_MAX;w;--w)while(buckets[w]){
        uint32_t bit=buckets[w]&(0u-buckets[w]);
        buckets[w]^=bit;
        if(c1<c0){mask|=bit;c1+=w;}else c0+=w;
    }
    if(core0_cost)*core0_cost=c0;
    return mask;
}
static uint32_t ud_split_mask(const ud_machine_t *d,uint32_t fx_cost)
{return ud_split_mask_ex(d,fx_cost,0);}
/* Shared FX have measured block timings. Express them in the same
 * provisional voice units, retaining the old reserve before calibration. */
static uint32_t ud_fx_weight(uint32_t ticks,uint32_t unit,int active)
{
    if(!active)return 0;
    if(!unit||!ticks)return 4u;
    uint32_t w=ticks/unit+(ticks%unit!=0);
    return w<4u?4u:w>64u?64u:w;
}
static void ud_drop_mask(ud_machine_t *d,uint32_t mask)
{
    for(uint32_t k=0;k<UD_VOICES+UD_FADE_VOICES;++k)if(mask&(1u<<k)){
        ud_voice_t *v=k<UD_VOICES?&d->voice[k]:&d->tail[k-UD_VOICES];
        v->active=0;
    }
}

/* Shared patch edit logic, also applied to the baseline of a live variation. */
static uint32_t ud_patch_set(ud_patch_t *patch,uint32_t model,uint32_t i,int32_t value)
{
    if(model==ENGI_DRUMLAB&&i<10)((uint8_t *)&patch->lab)[i+1]=(uint8_t)clamp(value,0,127);
    else if((model==ENGI_DRUMAC||model==ENGI_DRUMIND)&&i<8)patch->noise.patch[i]=(uint8_t)clamp(value,0,127);
    else if(ud_is_classic(model)&&i<8)patch->classic[i]=(uint8_t)clamp(value,0,127);
    else if(model==ENGI_DRUM){
        uint8_t *x=&patch->x.patch.mode;
        if(i<7)((uint8_t *)&patch->x)[sizeof(dx_lane_t)+i]=(uint8_t)clamp(value,0,127);
        else if(i==7)patch->x.layer=clamp(value,0,255);
        else if(i==8)patch->x.colour=clamp(value,0,255);
        else if(i==9)patch->x.hands=clamp(value,0,15);
        else if(i==10)*x=(*x&~3u)|clamp(value,0,3);
        else if(i==11)*x=(*x&~12u)|(clamp(value,0,2)<<2);
        else if(i==12)*x=(*x&~16u)|(clamp(value,0,1)<<4);
        else if(i==13)*x=(*x&~96u)|(clamp(value,0,3)<<5);
        else if(i==14)*x=(*x&~128u)|(clamp(value,0,1)<<7);
        else if(i<20)patch->x.patch.a[i-15]=clamp(value,0,127);
        else if(i<25)patch->x.patch.b[i-20]=clamp(value,0,127);
        else if(i==25)patch->x.layer=(patch->x.layer&240u)|clamp(value,0,15);
        else if(i==26)patch->x.layer=(patch->x.layer&15u)|(clamp(value,0,15)<<4);
        else if(i==27)patch->x.colour=(patch->x.colour&240u)|clamp(value,0,15);
        else if(i==28)patch->x.colour=(patch->x.colour&15u)|(clamp(value,0,15)<<4);
        else return 1;
    }else return 1;
    return 0;
}
/* Shared edit interface, usable by either the browser or device UI. */
static uint32_t ud_set_track(ud_machine_t *d,uint32_t track,uint32_t pad,uint32_t layer,uint32_t field,int32_t value)
{
    if(track>=UD_TRACKS||pad>=UD_PADS||layer>=UD_LAYERS)return 1;
    ud_pad_t *p=&ud_track_kit(d,track)->pad[pad];
    ud_layer_t *l=&p->layer[layer];
    switch(field){
    case 0:p->note=(uint8_t)clamp(value,0,127);break;
    case 1:l->enabled=value!=0;break;
    case 2:
        if(value!=ENGI_DRUM&&value!=ENGI_DRUMLAB&&value!=ENGI_DRUMAC&&value!=ENGI_DRUMIND&&!ud_is_classic(value)&&!ud_is_smp(value))return 1;
        {
#if FELUCCA_UNIFIED_DRUMS
        ud_random_forget_layer(d,track,pad,layer);
#endif
        ud_layer_t n;ud_layer_init(&n,(uint32_t)value,0);l->model=n.model;l->kind=n.kind;l->patch=n.patch;if(ud_is_smp(value)){l->vsound=0;l->lfo_dest=l->lfo_shape=l->lfo_rate=l->lfo_depth=0;}}break;
    case 3:
        if(value<0||(uint32_t)value>=ud_kind_count(l->model))return 1;
        /* A clamped selector turn on an imported alias must not erase
         * its customized patch or mark its project reference dirty. */
        if(l->model==ENGI_DRUM&&l->kind>=DV_NLANE&&ud_sound_kind(l->model,l->kind)==(uint32_t)value)break;
        {
#if FELUCCA_UNIFIED_DRUMS
        ud_random_forget_layer(d,track,pad,layer);
#endif
        ud_layer_t n;ud_layer_init(&n,l->model,(uint32_t)value);l->kind=n.kind;l->patch=n.patch;}break;
    case 4:l->level=(uint8_t)clamp(value,0,127);break;
    case 5:l->pan=(int8_t)clamp(value,-64,64);break;
    case 6:l->pitch=(int8_t)clamp(value,-24,24);break;
    case 7:l->delay=(uint8_t)clamp(value,0,100);break;
    case 8:l->curve=(uint8_t)clamp(value,0,3);break;
    case 9:l->vmin=(uint8_t)clamp(value,1,l->vmax);break;
    case 10:l->vmax=(uint8_t)clamp(value,l->vmin,127);break;
    case 11:p->enabled=value!=0;break;
    case 12:case 13:case 14:case 15:l->fx[field-12]=(uint8_t)clamp(value,0,100);break;
    case 45:p->channel=(uint8_t)clamp(value,0,16);break;
    case 46:p->choke=(uint8_t)clamp(value,0,7);break;
    case 47:p->retrigger=(uint8_t)clamp(value,0,1);break;
    case 48:if(ud_is_smp(l->model))return 1;l->vsound=(uint8_t)clamp(value,0,127);break;
    case 49:if(ud_is_smp(l->model))return 1;l->lfo_dest=(uint8_t)clamp(value,0,7);break;
    case 50:if(ud_is_smp(l->model))return 1;l->lfo_shape=(uint8_t)clamp(value,0,9);break;
    case 51:if(ud_is_smp(l->model))return 1;l->lfo_rate=(uint8_t)clamp(value,0,63);break;
    case 52:if(ud_is_smp(l->model))return 1;l->lfo_depth=(uint8_t)clamp(value,0,127);break;
    case 53:case 54:case 55:{uint32_t bit=1u<<(field-53);l->banks=(l->banks&~bit)|(value>0?bit:0);ud_bank_refresh(d);break;}
    case 56:l->human_mode=(l->human_mode&~1u)|(value>0);break;
    case 57:l->human_depth=(uint8_t)clamp(value,1,100);break;
    case 58:l->human_mode=(l->human_mode&1u)|(clamp(value,0,4)<<1);break;
    case 59:case 60:case 61:case 62:{uint32_t f=field-59;uint8_t *a=&p->layer[f&1u].alt[f>>1];uint8_t v=clamp(value,0,100);if(*a!=v){*a=v;d->alt_phase[track]&=(uint16_t)~(1u<<pad);}break;}
    default:{
        if(field<16)return 1;
        uint32_t i=field-16;
        if(ud_patch_set(&l->patch,l->model,i,value))return 1;
#if FELUCCA_UNIFIED_DRUMS
        if(ud_random_layer_active(d,track,pad,layer))
            ud_patch_set(&ud_random_base[track][pad*2u+layer],l->model,i,value);
#endif
        break;
    }}
    return 0;
}
static uint32_t ud_set(ud_machine_t *d,uint32_t pad,uint32_t layer,uint32_t field,int32_t value)
{return ud_set_track(d,0,pad,layer,field,value);}
static int32_t ud_get_track(const ud_machine_t *d,uint32_t track,uint32_t pad,uint32_t layer,uint32_t field)
{
    if(track>=UD_TRACKS||pad>=UD_PADS||layer>=UD_LAYERS)return -1;
    const ud_pad_t *p=&(track?&d->extra[track-1]:&d->kit)->pad[pad];const ud_layer_t *l=&p->layer[layer];
    switch(field){case 0:return p->note;case 1:return l->enabled;case 2:return l->model;case 3:return ud_sound_kind(l->model,l->kind);case 4:return l->level;case 5:return l->pan;case 6:return l->pitch;case 7:return l->delay;case 8:return l->curve;case 9:return l->vmin;case 10:return l->vmax;case 11:return p->enabled;default:break;}
    if(field==45)return p->channel;
    if(field==46)return p->choke;
    if(field==47)return p->retrigger;
    if(field==48)return l->vsound;
    if(field==49)return l->lfo_dest;
    if(field==50)return l->lfo_shape;
    if(field==51)return l->lfo_rate;
    if(field==52)return l->lfo_depth;
    if(field>=53&&field<=55)return (l->banks>>(field-53))&1u;
    if(field==56)return l->human_mode&1u;
    if(field==57)return l->human_depth;
    if(field==58)return l->human_mode>>1;
    if(field>=59&&field<=62){uint32_t f=field-59;return p->layer[f&1u].alt[f>>1];}
    if(field>=12&&field<=15)return l->fx[field-12];
    if(field<16)return -1;
    uint32_t i=field-16;
    if(l->model==ENGI_DRUMLAB&&i<10)return ((const uint8_t *)&l->patch.lab)[i+1];
    if((l->model==ENGI_DRUMAC||l->model==ENGI_DRUMIND)&&i<8)return l->patch.noise.patch[i];
    if(ud_is_classic(l->model)&&i<8)return l->patch.classic[i];
    if(l->model!=ENGI_DRUM)return -1;
    if(i<7)return ((const uint8_t *)&l->patch.x)[sizeof(dx_lane_t)+i];
    if(i==7)return l->patch.x.layer;
    if(i==8)return l->patch.x.colour;
    if(i==9)return l->patch.x.hands;
    uint8_t mode=l->patch.x.patch.mode;
    if(i==10)return mode&3u;
    if(i==11)return (mode>>2)&3u;
    if(i==12)return (mode>>4)&1u;
    if(i==13)return (mode>>5)&3u;
    if(i==14)return (mode>>7)&1u;
    if(i<20)return l->patch.x.patch.a[i-15];
    if(i<25)return l->patch.x.patch.b[i-20];
    if(i==25)return l->patch.x.layer&15u;
    if(i==26)return l->patch.x.layer>>4;
    if(i==27)return l->patch.x.colour&15u;
    if(i==28)return l->patch.x.colour>>4;
    return -1;
}

static int32_t ud_get(const ud_machine_t *d,uint32_t pad,uint32_t layer,uint32_t field)
{return ud_get_track(d,0,pad,layer,field);}

/* Stable portable UDK2 kit payload: 16 records, each exactly 72 bytes.
 * Every field is an explicit byte, never a host pointer or runtime state.
 * Header: magic[4], little-endian payload length[4], CRC32[4].
 * Format is independent of the inherited performance/preset architecture. */
#define UD_KIT_V1_PAYLOAD 1024u
#define UD_KIT_PAYLOAD 1152u
#define UD_KIT_WIRE (12u+UD_KIT_PAYLOAD)
_Static_assert(sizeof(dx_lane_t)==11u,"DX patch wire size");
_Static_assert(sizeof(dlab_patch_t)==11u,"LAB patch wire size");
_Static_assert(sizeof(ud_patch_t)==21u,"layer patch wire size");
_Static_assert(sizeof(ud_layer_t)==45u,"layer RAM size");
_Static_assert(sizeof(ud_pad_t)==95u,"pad RAM size");
#define UD_LAYER_WIRE 35u
static uint32_t ud_crc(const uint8_t *p,uint32_t n)
{
    uint32_t crc=~0u;
    for(uint32_t i=0;i<n;++i){crc^=p[i];for(uint32_t j=0;j<8;++j)crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));}
    return ~crc;
}
static uint32_t ud_le32(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static void ud_put32(uint8_t *p,uint32_t n){for(uint32_t i=0;i<4;++i)p[i]=(uint8_t)(n>>(8*i));}
static int ud_layer_valid(const ud_layer_t *l)
{
    if(l->enabled>1||l->level>127||l->pan<-64||l->pan>64||l->pitch<-24||l->pitch>24||
       l->delay>100||l->curve>3||l->vsound>127||l->lfo_dest>7||l->lfo_shape>9||l->lfo_rate>63||l->lfo_depth>127||l->banks>7||l->human_mode>9||l->human_depth<1||l->human_depth>100||l->alt[0]>100||l->alt[1]>100||l->vmin<1||l->vmax>127||l->vmin>l->vmax)return 0;
    for(uint32_t i=0;i<4;++i)if(l->fx[i]>100)return 0;
    if(l->model==ENGI_DRUM){
        if(l->kind>=12||((l->patch.x.patch.mode>>2)&3u)>2||l->patch.x.hands>15)return 0;
        for(uint32_t i=0;i<5;++i)if(l->patch.x.patch.a[i]>127||l->patch.x.patch.b[i]>127)return 0;
        for(uint32_t i=0;i<7;++i)if(((const uint8_t *)&l->patch.x)[sizeof(dx_lane_t)+i]>127)return 0;
    }else if(l->model==ENGI_DRUMLAB){
        if(l->kind>=DLAB_KIND_COUNT||l->patch.lab.kind!=l->kind)return 0;
        for(uint32_t i=1;i<sizeof(dlab_patch_t);++i)if(((const uint8_t *)&l->patch.lab)[i]>127)return 0;
    }else if(l->model==ENGI_DRUMAC||l->model==ENGI_DRUMIND){
        if(l->kind>=12)return 0;
        for(uint32_t i=0;i<8;++i)if(l->patch.noise.patch[i]>127||l->patch.noise.origin[i]>127)return 0;
    }else if(ud_is_classic(l->model)){
        if(l->kind>=16)return 0;
        for(uint32_t i=0;i<8;++i)if(l->patch.classic[i]>127)return 0;
        for(uint32_t i=8;i<sizeof l->patch;++i)if(((const uint8_t *)&l->patch)[i])return 0;
    }else if(ud_is_smp(l->model)){
        if(l->kind>=16u||l->vsound||l->lfo_dest||l->lfo_shape||l->lfo_rate||l->lfo_depth)return 0;
        for(uint32_t i=0;i<sizeof l->patch;i++)if(((const uint8_t *)&l->patch)[i])return 0;
    }else return 0;
    return 1;
}
/* UDK3 retains the 72-byte wire stride. Spare bits in the two pad
 * header bytes hold 5 channel bits and 3 choke bits. Old portable UDK1/2
 * decode as OMNI and OFF. Keep canonical UDK2 for kits with no metadata,
 * so exact readback of earlier portable backups remains possible. */
/* UDK5 uses 20 previously unused bits in each 35-byte layer.
 * No increase in flash record stride; UDK1-4 stay readable and canonical.
 * Preserve the retrigger bit (curve bit 2) and the V>S enable high bits. */
static uint32_t ud_lfo_pack(const ud_layer_t *l,uint8_t *w)
{
    uint32_t b=l->lfo_dest|((uint32_t)l->lfo_shape<<3)|((uint32_t)l->lfo_rate<<7)|((uint32_t)l->lfo_depth<<13);
    w[1]|=(b&7u)<<5;w[2]|=((b>>3)&15u)<<4;
    w[7]|=((b>>7)&31u)<<3;
    static const uint8_t pos[]={3,6,8,9,31,32,33,34};
    for(uint32_t i=0;i<8;++i)w[pos[i]]|=((b>>(12+i))&1u)<<7;
    return b;
}
static void ud_lfo_unpack(ud_layer_t *l,const uint8_t *w)
{
    uint32_t b=(w[1]>>5)|((uint32_t)(w[2]>>4)<<3)|((uint32_t)(w[7]>>3)<<7);
    static const uint8_t pos[]={3,6,8,9,31,32,33,34};
    for(uint32_t i=0;i<8;++i)b|=(uint32_t)(w[pos[i]]>>7)<<(12+i);
    l->model&=31u;l->kind&=15u;l->curve&=7u;l->level&=127u;l->delay&=127u;l->vmin&=127u;l->vmax&=127u;
    for(uint32_t i=0;i<4;++i)l->fx[i]&=127u;
    l->lfo_dest=b&7u;l->lfo_shape=(b>>3)&15u;l->lfo_rate=(b>>7)&63u;l->lfo_depth=b>>13;
}
/* UDK7: exact 280 bits per layer, no larger records. Joint ranges
 * compress pan/pitch and velocity zones; all synthesis data is retained.
 * Only kits using new controls use this encoding. Earlier canonical bytes
 * remain unchanged for backwards-readable kits with default new settings. */
static const uint8_t ud7_models[]={ENGI_DRUM,ENGI_DRUMLAB,ENGI_DRUMAC,ENGI_DRUMIND
#if UD_CLASSIC
,UD_CLASSIC_808,UD_CLASSIC_909
#endif
#if UD_SMP
,UD_SMP_MODEL
#endif
};
static int ud7_needed(const ud_layer_t *l)
{return ud_is_smp(l->model)||l->human_mode||l->human_depth!=25||l->alt[0]!=100||l->alt[1]!=100;}
static void ud7_put(uint8_t *w,uint32_t *pos,uint32_t value,uint32_t bits)
{
    for(uint32_t j=0;j<bits;++j,++*pos)w[*pos>>3]|=((value>>j)&1u)<<(*pos&7u);
}
static uint32_t ud7_get(const uint8_t *w,uint32_t *pos,uint32_t bits)
{
    uint32_t v=0;for(uint32_t j=0;j<bits;++j,++*pos)v|=((w[*pos>>3]>>(*pos&7u))&1u)<<j;return v;
}
static void ud7_pack_layer(const ud_layer_t *l,uint8_t *w,uint32_t retrigger)
{
    uint32_t pos=0,m=0;memset(w,0,35);
    while(m+1<sizeof ud7_models&&ud7_models[m]!=l->model)++m;
#define P(v,b) ud7_put(w,&pos,(uint32_t)(v),b)
    P(l->enabled,1);P(m,3);P(l->kind,4);P(l->level,7);
    P((l->pan+64)*49+l->pitch+24,13);P(l->delay,7);P(l->curve,2);
    P(l->vmax*(l->vmax-1)/2+l->vmin-1,13);
    const uint8_t *p=(const uint8_t *)&l->patch;
    P(p[0],8);for(uint32_t k=1;k<=17;++k)P(p[k],7);P(p[18],8);P(p[19],8);P(p[20],4);
    for(uint32_t k=0;k<4;++k)P(l->fx[k],7);
    P(l->vsound,7);P(l->lfo_dest,3);P(l->lfo_shape,4);P(l->lfo_rate,6);P(l->lfo_depth,7);
    P(l->banks,3);P(l->human_mode*100u+l->human_depth-1u,10);
    P(l->alt[0],7);P(l->alt[1],7);P(retrigger,1);
#undef P
}
static int ud7_unpack_layer(ud_layer_t *l,const uint8_t *w,uint32_t *retrigger)
{
    uint32_t pos=0,m,x;
#define G(b) ud7_get(w,&pos,b)
    l->enabled=G(1);m=G(3);if(m>=sizeof ud7_models)return 1;l->model=ud7_models[m];l->kind=G(4);l->level=G(7);
    x=G(13);if(x>=129u*49u)return 1;l->pan=(int8_t)((int32_t)(x/49u)-64);l->pitch=(int8_t)((int32_t)(x%49u)-24);
    l->delay=G(7);l->curve=G(2);x=G(13);if(x>=8128)return 1;
    uint32_t vmax=1;while(x>=vmax){x-=vmax;++vmax;}l->vmax=vmax;l->vmin=x+1;
    uint8_t *p=(uint8_t *)&l->patch;
    p[0]=G(8);for(uint32_t k=1;k<=17;++k)p[k]=G(7);p[18]=G(8);p[19]=G(8);p[20]=G(4);
    for(uint32_t k=0;k<4;++k)l->fx[k]=G(7);
    l->vsound=G(7);l->lfo_dest=G(3);l->lfo_shape=G(4);l->lfo_rate=G(6);l->lfo_depth=G(7);
    l->banks=G(3);x=G(10);if(x>=1000)return 1;l->human_mode=x/100;l->human_depth=x%100+1;
    l->alt[0]=G(7);l->alt[1]=G(7);*retrigger=G(1);
#undef G
    return 0;
}
static void ud_kit_pack(const ud_kit_t *kit,uint8_t *out)
{
    uint32_t extended=0,performance=0,modulation=0,banks=0,newer=0;
    for(uint32_t i=0;i<UD_PADS;++i)for(uint32_t j=0;j<UD_LAYERS;++j){banks|=kit->pad[i].layer[j].banks;newer|=ud7_needed(&kit->pad[i].layer[j]);}
    for(uint32_t i=0;i<UD_PADS;++i){
        const ud_pad_t *p=&kit->pad[i];uint8_t *q=out+12+i*72u;
        uint32_t meta=p->channel|((uint32_t)p->choke<<5);
        extended|=meta;
        q[0]=p->note|((meta&1u)<<7);q[1]=p->enabled|(meta&254u);
        if(newer){ud7_pack_layer(&p->layer[0],q+2,p->retrigger);ud7_pack_layer(&p->layer[1],q+37,0);continue;}
        for(uint32_t j=0;j<UD_LAYERS;++j){
            uint8_t *w=q+2+j*UD_LAYER_WIRE;const ud_layer_t *l=&p->layer[j];
            memcpy(w,l,UD_LAYER_WIRE);
            w[0]|=l->vsound<<1; /* seven spare enable bits */
            performance|=l->vsound;
            modulation|=ud_lfo_pack(l,w);
            /* UDK6: biased pitch in six bits; two bank bits in its high bits.
             * Third bit uses the high bit of patch byte 1 (always 0..127). */
            if(banks){w[5]=(uint8_t)((l->pitch+24)|((l->banks&3u)<<6));w[11]|=(l->banks&4u)<<5;}
        }
        q[2+7]|=p->retrigger<<2; /* spare bit in layer A curve byte */
        performance|=p->retrigger;
    }
    memcpy(out,newer?"UDK7":banks?"UDK6":modulation?"UDK5":performance?"UDK4":extended?"UDK3":"UDK2",4);ud_put32(out+4,UD_KIT_PAYLOAD);
}
static void ud_kit_finish(uint8_t *out){ud_put32(out+8,ud_crc(out+12,UD_KIT_PAYLOAD));}
static void ud_kit_save(const ud_machine_t *d,uint8_t *out)
{ud_kit_pack(&d->kit,out);ud_kit_finish(out);}
static int ud_decode_pad(ud_pad_t *p,const uint8_t *in,uint32_t version)
{
    memset(p,0,sizeof *p);
    p->note=in[0];p->enabled=in[1];
    if(version>=3){
        uint32_t meta=(in[0]>>7)|(in[1]&254u);
        p->note&=127u;p->enabled&=1u;p->channel=meta&31u;p->choke=meta>>5;
    }
    if(version==7){uint32_t a,b;if(ud7_unpack_layer(&p->layer[0],in+2,&a)||ud7_unpack_layer(&p->layer[1],in+37,&b)||b)return 1;p->retrigger=a;return 0;}
    uint32_t layer=version==1?31u:35u;
    memcpy(&p->layer[0],in+2,layer);memcpy(&p->layer[1],in+2+layer,layer);
    for(uint32_t j=0;j<2;++j){p->layer[j].human_depth=25;p->layer[j].alt[0]=p->layer[j].alt[1]=100;}
    if(version>=4){
        for(uint32_t j=0;j<UD_LAYERS;++j){ud_layer_t *l=&p->layer[j];l->vsound=l->enabled>>1;l->enabled&=1u;
            if(version>=5)ud_lfo_unpack(l,in+2+j*UD_LAYER_WIRE);
            if(version==6){const uint8_t *w=in+2+j*UD_LAYER_WIRE;
                l->banks=(w[5]>>6)|((w[11]>>5)&4u);l->pitch=(int8_t)((int32_t)(w[5]&63u)-24);
                ((uint8_t *)&l->patch)[1]&=127u;}}
        p->retrigger=(p->layer[0].curve>>2)&1u;p->layer[0].curve&=(uint8_t)~4u;
    }
    return 0;
}
static int ud_kit_decode(ud_kit_t *out,const uint8_t *in,uint32_t n)
{
    if(n<12u)return 1;
    uint32_t version=!memcmp(in,"UDK1",4)?1u:!memcmp(in,"UDK2",4)?2u:!memcmp(in,"UDK3",4)?3u:!memcmp(in,"UDK4",4)?4u:!memcmp(in,"UDK5",4)?5u:!memcmp(in,"UDK6",4)?6u:!memcmp(in,"UDK7",4)?7u:0u;
    uint32_t size=version==1?UD_KIT_V1_PAYLOAD:UD_KIT_PAYLOAD,stride=version==1?64u:72u,extended=0,performance=0,modulation=0,banks=0,newer=0;
    if(!version||n!=12u+size||ud_le32(in+4)!=size||ud_le32(in+8)!=ud_crc(in+12,size))return 1;
    for(uint32_t i=0;i<UD_PADS;++i){
        ud_pad_t p;if(ud_decode_pad(&p,in+12+i*stride,version))return 2;
        if(p.note>127||p.enabled>1||p.channel>16||p.choke>7||!ud_layer_valid(&p.layer[0])||!ud_layer_valid(&p.layer[1]))return 2;
        extended|=p.channel|p.choke;
        performance|=p.retrigger|p.layer[0].vsound|p.layer[1].vsound;
        for(uint32_t j=0;j<2;++j){const ud_layer_t *l=&p.layer[j];modulation|=l->lfo_dest|l->lfo_shape|l->lfo_rate|l->lfo_depth;banks|=l->banks;newer|=ud7_needed(l);}
    }
    if(version==7&&!newer)return 2;
    if(version==6&&!banks)return 2;
    if(version==5&&!modulation)return 2;
    if(version==4&&!performance)return 2;
    if(version==3&&!extended)return 2; /* canonical representation */
    for(uint32_t i=0;i<UD_PADS;++i)ud_decode_pad(&out->pad[i],in+12+i*stride,version);
    return 0;
}
static int ud_kit_load(ud_machine_t *d,const uint8_t *in,uint32_t n)
{
    int rc=ud_kit_decode(&d->kit,in,n);
    if(!rc){
#if FELUCCA_UNIFIED_DRUMS
        ud_random_forget(d,0);
#endif
        ud_panic(d);d->alt_phase[0]=0;}
    return rc;
}

#endif
