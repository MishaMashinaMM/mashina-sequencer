/* SPDX-License-Identifier: GPL-3.0-only
 * Live variations: only synthesized EDIT bytes, with independent baselines.
 * No per-voice or per-sample work. State lives in the spare external RAM pool.
 * All mutations run on the MIDI consumer or under its existing IRQ lock.
 */
#define UDR_TRACKS 3u
static ud_patch_t ud_random_base[UDR_TRACKS][UD_PADS*UD_LAYERS] __attribute__((section(".pool"),aligned(4)));
static ud_machine_t *ud_random_owner;
static uint32_t ud_random_mask[UDR_TRACKS];
static uint32_t ud_random_seed=0x8fe43da1u;
static uint32_t ud_random_last[UDR_TRACKS][3];
static uint8_t ud_random_held[UDR_TRACKS];
static uint8_t ud_random_seeded;
static void ud_random_clear_all(void)
{
    memset(ud_random_mask,0,sizeof ud_random_mask);
    memset(ud_random_held,0,sizeof ud_random_held);
    ud_random_owner=0;
}
static int ud_random_layer_active(const ud_machine_t *d,uint32_t t,uint32_t p,uint32_t j)
{return d==ud_random_owner&&t<UDR_TRACKS&&(ud_random_mask[t]&(1u<<(p*2u+j)));}
static void ud_random_forget_layer(const ud_machine_t *d,uint32_t t,uint32_t p,uint32_t j)
{if(ud_random_layer_active(d,t,p,j))ud_random_mask[t]&=~(1u<<(p*2u+j));}
static void ud_random_forget(const ud_machine_t *d,uint32_t t)
{if(d==ud_random_owner&&t<UDR_TRACKS)ud_random_mask[t]=0;}
/* Restore the original patch bytes in a snapshot without changing the live
 * kit. Manual changes are mirrored to the baseline by ud_set_track. */
static void ud_random_original(const ud_machine_t *d,uint32_t t,ud_kit_t *kit)
{
    if(d!=ud_random_owner||t>=UDR_TRACKS)return;
    uint32_t mask=ud_random_mask[t];
    for(uint32_t i=0;i<UD_PADS*UD_LAYERS;++i)
        if(mask&(1u<<i))kit->pad[i/2].layer[i%2].patch=ud_random_base[t][i];
}
static uint32_t ud_random_next(void)
{
    uint32_t x=ud_random_seed;x^=x<<13;x^=x>>17;x^=x<<5;return ud_random_seed=x;
}
/* Bit i denotes the EDIT parameter at field 16+i. The masks deliberately
 * exclude pitch/tune, selectors and drive. Per-kind masks avoid e.g. wires
 * on kicks and body controls on metallic sounds. */
static uint32_t ud_random_eligible(uint32_t model,uint32_t kind)
{
    if(model==ENGI_DRUM){
        kind=ud_sound_kind(model,kind);
        if(kind==DV_HATC||kind==DV_HATO||kind==DV_BELL)return 0x3cu; /* tone, decay, noise, FM */
        return 0x1du; /* morph, tone, decay, noise */
    }
    if(model==ENGI_DRUMLAB){
        if(kind==DLAB_KICK)return 0x33cu; /* body, snap, noise, tone, weight, metal */
        if(kind==DLAB_SNARE||kind==DLAB_HEAVY_SNARE||kind==DLAB_CLAP)return 0x1bcu;
        if(kind==DLAB_HAT_C||kind==DLAB_HAT_O||kind==DLAB_METAL||kind==DLAB_CRASH)return 0x238u;
        return 0x13cu;
    }
    if(model==ENGI_DRUMAC){
        if(kind==AC_KICK)return 0x2eu; /* damp, body, hit, bright */
        if(kind==AC_SNARE||kind==AC_CLAP)return 0x3eu;
        if(kind==AC_CRASH||kind==AC_HAT_C||kind==AC_HAT_O||kind==AC_RIDE_BELL||kind==AC_RIDE_SPLASH)return 0xeau;
        return 0xaeu;
    }
    if(model==ENGI_DRUMIND){
        if(kind==IND_WHISTLE||kind==IND_SCREECH||kind==IND_BUZZ)return 0xbau;
        return 0xfeu; /* decay, weight, strike, motion, air, crunch, tail */
    }
    if(ud_is_classic(model)){
        if((model==21u&&kind>=12u)||(model==22u&&((kind>=7u&&kind<=10u)||kind>=13u)))return 0x8eu;
        return 0xbeu; /* decay, attack, tone, body, snap, grain */
    }
    return 0;
}
static uint8_t *ud_random_byte(ud_layer_t *l,uint32_t i)
{
    if(l->model==ENGI_DRUM)return (uint8_t *)&l->patch.x+sizeof(dx_lane_t)+i;
    if(l->model==ENGI_DRUMLAB)return (uint8_t *)&l->patch.lab+i+1u;
    if(ud_is_classic(l->model))return &l->patch.classic[i];
    return &l->patch.noise.patch[i];
}
/* Full-scale percentage converted to inclusive integer steps: 13–38
 * (10–30% of 127) or 39–76 (30–60%). Choose a legal direction; if neither
 * direction accommodates the requested magnitude, use the farther edge.
 * Every chosen field therefore moves within its range, never wraps. */
static uint8_t ud_random_value(uint8_t original,uint32_t heavy)
{
    uint32_t r=ud_random_next(),delta=heavy?39u+r%38u:13u+r%26u;
    uint32_t up=127u-original,down=original;
    if(delta>up&&delta>down)delta=up>down?up:down;
    if(delta<=up&&(delta>down||(r>>31)))return (uint8_t)(original+delta);
    return (uint8_t)(original-delta);
}
/* This is invoked exactly on a command; sounding voices retain their cfg
 * snapshots. Reset/variation operates on all eligible layers of one kit. */
static void ud_random_apply(ud_machine_t *d,uint32_t t,uint32_t cmd)
{
    if(t>=UDR_TRACKS)return;
    if(d!=ud_random_owner){ud_random_clear_all();ud_random_owner=d;}
    ud_kit_t *kit=t?&d->extra[t-1]:&d->kit;
    ud_random_original(d,t,kit);
    ud_random_mask[t]=0;
    if(cmd==2)return;
    for(uint32_t p=0;p<UD_PADS;++p){
        ud_pad_t *pad=&kit->pad[p];
        if(!pad->enabled)continue;
        for(uint32_t j=0;j<UD_LAYERS;++j){
            ud_layer_t *l=&pad->layer[j];
            if(!l->enabled)continue;
            uint32_t mask=ud_random_eligible(l->model,l->kind);
            if(!mask)continue;
            uint32_t idx=p*2u+j;
            ud_random_base[t][idx]=l->patch;
            ud_random_mask[t]|=1u<<idx;
            uint8_t candidates[10];uint32_t n=0;
            for(uint32_t i=0;i<10u;++i)if(mask&(1u<<i))candidates[n++]=(uint8_t)i;
            uint32_t take=cmd?4u:2u;
            while(n&&take--){
                uint32_t k=ud_random_next()%n;
                uint8_t *v=ud_random_byte(l,candidates[k]);
                candidates[k]=candidates[--n];
                *v=ud_random_value(*v,cmd);
            }
        }
    }
}
/* Consume CC85–87 on all channels. As in MASHINA, the command channels
 * are CH13–15, values 64–127 trigger, releases re-arm, repeated highs
 * without releases are rate limited to 120 ms. */
static int ud_random_receive(ud_machine_t *d,uint32_t ch,uint32_t cc,uint32_t value,uint32_t now)
{
    if(cc<85u||cc>87u)return 0;
    if(ch<12u||ch>14u)return 1;
    if(d!=ud_random_owner){ud_random_clear_all();ud_random_owner=d;}
    uint32_t t=ch-12u,cmd=cc-85u,bit=1u<<cmd;
    if(value<64u){ud_random_held[t]&=~bit;return 1;}
    if((ud_random_held[t]&bit)&&now-ud_random_last[t][cmd]<120u)return 1;
    ud_random_held[t]|=bit;ud_random_last[t][cmd]=now;
    if(!ud_random_seeded){
        ud_random_seed^=(now+1u)*0x9e3779b9u;
        if(!ud_random_seed)ud_random_seed=1;
        ud_random_seeded=1;
    }
    ud_random_apply(d,t,cmd);
    return 2;
}
