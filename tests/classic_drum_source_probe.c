/* SPDX-License-Identifier: GPL-3.0-only
 * Host-only baseline for the pinned X0X drum DSP. Do not confuse this with
 * the production per-hit adapter; the upstream structures are whole machines.
 */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "drum808.h"
#include "drum909.h"
#include "drum_voice_types.h"

enum { BLOCK=32, BLOCKS=4410 };
static drum808_t a8,b8;
static drum909_t a9,b9;

static void report(const char *engine, int lane, int alt, double energy, float peak)
{
    assert(isfinite(energy)&&energy>1e-8&&peak>0.00001f);
    printf("%s lane %02d alt %d: energy %.7g peak %.7g\n",engine,lane,alt,energy,peak);
}
static void probe8(int lane,int alt)
{
    drum808_init(&a8);drum808_init(&b8);
    if(alt){
        int found=0;
        for(int p=0;p<drum808_nparams(lane);p++)
            if(!strcmp(drum808_param(lane,p)->name,"Sound")){
                drum808_set(&a8,lane,p,1);found=1;break;
            }
        assert(found);
    }
    drum808_trigger(&a8,lane,0.82f);
    double energy=0;float peak=0;
    for(int n=0;n<BLOCKS;n++){
        float dry[BLOCK]={0},rev[BLOCK]={0},dly[BLOCK]={0};
        float silent[BLOCK]={0},sr[BLOCK]={0},sd[BLOCK]={0};
        drum808_render(&a8,dry,rev,dly,BLOCK);
        drum808_render(&b8,silent,sr,sd,BLOCK);
        for(int i=0;i<BLOCK;i++){
            assert(isfinite(dry[i])&&silent[i]==0);
            energy+=(double)dry[i]*dry[i];
            if(fabsf(dry[i])>peak)peak=fabsf(dry[i]);
        }
    }
    report("808",lane,alt,energy,peak);
}
static void probe9(int lane)
{
    drum909_init(&a9);drum909_init(&b9);
    drum909_trigger(&a9,lane,0.82f);
    double energy=0;float peak=0;
    for(int n=0;n<BLOCKS;n++){
        float dry[BLOCK]={0},rev[BLOCK]={0},dly[BLOCK]={0};
        float silent[BLOCK]={0},sr[BLOCK]={0},sd[BLOCK]={0};
        drum909_render(&a9,dry,rev,dly,BLOCK);
        drum909_render(&b9,silent,sr,sd,BLOCK);
        for(int i=0;i<BLOCK;i++){
            assert(isfinite(dry[i])&&silent[i]==0);
            energy+=(double)dry[i]*dry[i];
            if(fabsf(dry[i])>peak)peak=fabsf(dry[i]);
        }
    }
    report("909",lane,0,energy,peak);
}
int main(void)
{
    printf("HOST_STATE_BYTES current-largest=%zu 808-whole=%zu 909-whole=%zu\n",
        sizeof(drum_lane_t),sizeof(drum808_t),sizeof(drum909_t));
    printf("808_KERNEL_STATE_BYTES bd=%zu sd=%zu tom=%zu rim=%zu clave=%zu maracas=%zu clap=%zu cowbell=%zu cymbal=%zu hat=%zu metal-bank=%zu\n",
        sizeof(d8_bd_t),sizeof(d8_sd_t),sizeof(d8_tom_t),sizeof(d8_rim_t),sizeof(d8_clave_t),sizeof(d8_ma_t),sizeof(d8_cp_t),sizeof(d8_cb_t),sizeof(d8_cy_t),sizeof(d8_hat_t),sizeof(d8_bank_t));
    printf("909_KERNEL_STATE_BYTES bd-sd=%zu tom=%zu rim=%zu clap=%zu sample=%zu noise-buffer=%zu\n",
        sizeof(d9_bt_t),sizeof(d9_tom_t),sizeof(d9_rim_t),sizeof(d9_clap_t),sizeof(d9_smp_t),sizeof(a9.nz_buf));
    int count=0;
    for(int i=0;i<D8_NUM;i++){probe8(i,0);count++;}
    const int alt[]={D8_LT,D8_MT,D8_HT,D8_RS,D8_CP};
    for(unsigned i=0;i<sizeof alt/sizeof alt[0];i++){probe8(alt[i],1);count++;}
    for(int i=0;i<DR_NUM;i++){probe9(i);count++;}
    assert(count==27);
    puts("PASS: all 27 upstream sounds render finite non-silent output; independent inactive instance stays silent");
    return 0;
}
