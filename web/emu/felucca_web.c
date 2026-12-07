/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Portions Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant)
 * The design (the device clock driven by the audio the worklet asks for, the exports below, the saved
 * flash handed back before boot) follows X0X's browser build, web/emu/x0x_web.c of charlesvestal/fm1-x0x
 * (GPL-3.0), a Felucca fork. */
/* Felucca in the browser: the firmware's sources, as the host tests build them (tests/hostsim.c: libc,
 * engines, voices, FX, sequencer; then the UI, main.c, storage and projects, in src/felucca.c's order),
 * compiled to WebAssembly and run in an AudioWorklet against a simulated FM-1:
 *   - the device clock: TIMER4 ticks (24 MHz) and fm1_ms advance with the audio the worklet asks for; the
 *     audio ISR (audio.c fm1_alnk0_irq, the real one) renders each I2S half (HALF_FRAMES) as the DMA would
 *     ask for it, and the main loop (main.c's, below in web_frame) runs every 15 ms, with ui_input on every
 *     millisecond in between as main.c's wait loop calls it;
 *   - the panel: buttons and encoders by their printed labels (panel.c's table maps them to the matrix),
 *     the keys as fm1_in.notes, the LEDs read back from fm1_led / fm1_led_dim through the key matrix;
 *   - the screen: lcd_fill / lcd_blit into a 240 x 240 RGB565 frame (the panel's byte order);
 *   - the flash: a 1 MiB NOR image behind storage.c's hooks (settings, projects, user presets, the user
 *     sample slots read through it as XIP); the page keeps its storage sectors and gives them back at boot.
 * Not here: USB (MIDI, audio, the editor, updates), TRS MIDI, the serial console, the battery (full), the
 * crash / UBOOT paths. Nothing of the firmware changes for this file.
 *   web/emu/build.sh  ->  build/emu/{felucca.wasm, worklet.js, index.html} */
#include <stdint.h>

#define FELUCCA_WEB 1
#ifndef FELUCCA_NO_SEQUENCER
#define FELUCCA_NO_SEQUENCER 1  /* Jiant Live Drums default; 0 for legacy tests */
#endif
#ifndef FELUCCA_CDC
#define FELUCCA_CDC 1                    /* as src/felucca.c: MENU > USB SERIAL is there (nothing behind it) */
#endif
#define FELUCCA_FLASH 1
/* Opt-in, browser-only reference-project preview. This code always uses the
 * 1 MiB in-memory NOR array below, never a physical flash driver. */
#ifndef MASHINA_EMU_REFS
#define MASHINA_EMU_REFS 0
#endif
#if MASHINA_EMU_REFS
#define FELUCCA_LIB32 1
#define FELUCCA_PROJECT_REFS 1
#define FELUCCA_PROJECT_REFS_WRITE 1
#define MASHINA_LIB_HOST_FLASH 1
#define MASHINA_MPRS_HOST_FLASH 1
#endif
#define FELUCCA_OTA 0
#define FELUCCA_UAC 0
#define FELUCCA_UART 0
#ifndef FELUCCA_VERSION
#define FELUCCA_VERSION "WEB"
#endif

static uint8_t nor[0x100000];            /* the SPI NOR (erased: 0xFF) */
#define main hostsim_main
#include "../../tests/hostsim.c"
#undef main

/* ------------------------------------------------------------ the clock --- */
#define FM1_TICKS_PER_US 24u             /* TIMER4: 24 MHz */
static uint32_t web_ticks;
static uint32_t fm1_ticks(void) { return web_ticks; }

/* ------------------------------------------------------ audio (ALNK0) --- */
static uint32_t web_half;                /* the half the next render fills */
#define FM1_AUDIO_HALF 1u
static uint8_t fm1_audio_pending(void) { return FM1_AUDIO_HALF; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static uint32_t fm1_audio_free_half(void) { return web_half; }
static void fm1_audio_ack_half(void) {}
static void fm1_audio_init(int32_t *buf, uint32_t words, void (*isr)(void), uint32_t prio)
{ (void)buf; (void)words; (void)isr; (void)prio; }
static void fm1_audio_stop(void) {}
void isr_alnk0(void) {}
#include "../../firmware/src/audio.c"

/* ------------------------------------------------------------ the panel --- */
#define FM1_NCOL 11u
static const int8_t FM1_KEYMAP[6][FM1_NCOL] = {      /* as hal/fm1_input.h: key id at (column, row bit) */
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};
static uint8_t fm1_led[FM1_NCOL], fm1_led_dim[FM1_NCOL], fm1_led_breath[FM1_NCOL], fm1_led_mid[FM1_NCOL], fm1_led_hi[FM1_NCOL];
static uint32_t web_dim_lo;
static void fm1_led_dim_level(uint32_t lo) { web_dim_lo = lo; }
/* the power-on LED sweep (hal/fm1_input.h fm1_led_anim_start, the picture hal/fm1_led_anim.h): its frame from the
 * clock (a scan frame 1.1 ms), the page draws each LED's level (web_anim_levels); at its end, or on a key or a button
 * down, the last picture (the glow everywhere, or dark) and the UI's LEDs from the next frame, as the scan does */
#include "../../firmware/hal/fm1_led_anim.h"
static uint32_t web_anim_t0, web_anim_glow, web_anim_run;
static uint32_t web_anim_frame(void) { return (web_ticks - web_anim_t0) / (1100u * FM1_TICKS_PER_US); }
static void fm1_led_anim_start(uint32_t glow)
{
    memset(fm1_led, 0, sizeof fm1_led);
    memset(fm1_led_dim, 0, sizeof fm1_led_dim);
    memset(fm1_led_breath, 0, sizeof fm1_led_breath);
    memset(fm1_led_mid, 0, sizeof fm1_led_mid);
    memset(fm1_led_hi, 0, sizeof fm1_led_hi);
    web_anim_t0 = web_ticks;
    web_anim_glow = glow != 0u;
    web_anim_run = 1;
}
static int fm1_led_anim_on(void)
{
    if (web_anim_run && (web_anim_frame() >= FM1_ANIM_FRAMES || fm1_in.notes || fm1_in.buttons)) {
        uint32_t c, r;
        web_anim_run = 0;
        for (c = 0; c < FM1_NCOL; c++)
            for (r = 1; r < 5u; r++)
                if (web_anim_glow && FM1_KEYMAP[r][c] >= 0)
                    fm1_led_dim[c] |= (uint8_t)(1u << r);
    }
    return (int)web_anim_run;
}
static uint32_t web_pressed, web_released, web_notes_pressed;
static int32_t web_enc_steps[7];
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t p = web_pressed;
    if (released)
        *released = web_released;
    web_pressed = web_released = 0;
    return p;
}
static uint32_t fm1_input_note_edges(void) { uint32_t n = web_notes_pressed; web_notes_pressed = 0; return n; }
static int32_t fm1_enc_take(uint32_t e) { int32_t s = web_enc_steps[e % 7u]; web_enc_steps[e % 7u] = 0; return s; }
static void fm1_input_init(void) {}
static void fm1_input_tick(void) {}
static void fm1_wdt_feed(void) {}
static void fm1_irq_off(void) {}
static void fm1_irq_on(void) {}
static int fm1_clk_320(void) { return 0; }                /* (0.9.12) the emulator: 360 MHz, one core */
static uint32_t fm1_cnum(void) { return 0; }

/* ----------------------------------------------------------- the screen --- */
static uint16_t web_fb[240 * 240];       /* RGB565 as the panel gets it (high byte first) */
static uint32_t web_draws,web_full_clears,web_lcd_pixels;
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    uint16_t sw = (uint16_t)((c >> 8) | (c << 8));
    web_full_clears+=x==0&&y==0&&w==240&&h==240;web_lcd_pixels+=w*h;
    for (j = 0; j < h && y + j < 240u; j++)
        for (i = 0; i < w && x + i < 240u; i++)
            web_fb[(y + j) * 240u + x + i] = sw;
    web_draws++;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    uint32_t i, j;web_lcd_pixels+=w*h;
    for (j = 0; j < h && y + j < 240u; j++)
        for (i = 0; i < w && x + i < 240u; i++)
            web_fb[(y + j) * 240u + x + i] = p[j * w + i];
    web_draws++;
}
static void lcd_sync(void) {}
static void lcd_power(uint32_t s)              /* MENU > SCREEN OFF (lcd.c): off, the page dark; on: redrawn before */
{
    if (!s) {
        memset(web_fb, 0, sizeof web_fb);
        web_draws++;
    }
}
static void lcd_wake_now(void) {}
static void lcd_init(void) {}

#include "../../firmware/src/gfx.c"
#include "../../firmware/src/panel.c"
#include "../../firmware/src/ui.c"
#include "../../firmware/src/menu_items.c"
#include "../../firmware/src/icons.c"
#include "../../firmware/src/ui_graph.c"
#include "../../firmware/src/ui_draw.c"
#include "../../firmware/src/ui_menu.c"
#include "../../firmware/src/ui_input.c"
#include "../../firmware/src/ui_layer.c"

/* ------------------------------------------------------------ the flash --- */
static uint32_t web_flash_writes;
static int32_t web_fail_flash_after=-1; /* test-only interruption injection */
static uint32_t web_torn_bytes; /* prefix of failed operation completed */
static uint8_t flash_ok;
static int st_read(uint32_t off, void *dst, uint32_t n)
{
    if (off >= sizeof nor || n > sizeof nor - off)
        return -1;
    memcpy(dst, nor + off, n);
    return 0;
}
static int st_erase(uint32_t off)
{
#if FELUCCA_UNIFIED_DRUMS
    if(!ud_write_allowed(off,4096u))return -8;
#endif
    if (off >= sizeof nor || 4096u > sizeof nor - off)
        return -8;
    if(web_fail_flash_after==0){memset(nor+(off&~4095u),0xff,web_torn_bytes<4096u?web_torn_bytes:4096u);return -9;}
    if(web_fail_flash_after>0)--web_fail_flash_after;
    memset(nor + (off & ~4095u), 0xFF, 4096);
    web_flash_writes++;
    return 0;
}
static int st_prog(uint32_t off, const void *src, uint32_t n)       /* NOR: a write only clears bits */
{
    const uint8_t *s = src;
    uint32_t i;
#if FELUCCA_UNIFIED_DRUMS
    if(!ud_write_allowed(off,n))return -8;
#endif
    if (off >= sizeof nor || n > sizeof nor - off)
        return -8;
    if(web_fail_flash_after==0){for(i=0;i<n&&i<web_torn_bytes;++i)nor[off+i]&=s[i];return -9;}
    if(web_fail_flash_after>0)--web_fail_flash_after;
    for (i = 0; i < n; i++)
        nor[off + i] &= s[i];
    web_flash_writes++;
    return 0;
}
static uint32_t irq_save(void) { return 0; }
static void irq_restore(uint32_t f) { (void)f; }
static uint32_t web_flash_jedec=0x856014u;
static uint32_t fl_jedec_ram(void) { return web_flash_jedec; }
static void fl_plain_window_init(void) {}
#define FL_FAR(fn) (fn)
#include "../../firmware/src/storage.c"
#include "../../firmware/src/upreset.c"
#if MASHINA_EMU_REFS
/* Match the host-NOR integration tests: bounded simulation-only flash
 * writes preserve CRC/A-B behavior and increment the worklet snapshot counter.
 * No HAL/SPI flash driver or USB editor is present in the browser build. */
static int lib_host_read(uint32_t off, void *p, uint32_t n)
{
    if(off<0xC0000u || off>=MASHINA_LIBRARY_END || n>MASHINA_LIBRARY_END-off)return -1;
    return st_read(off,p,n);
}
static int lib_host_erase(uint32_t off)
{
    if(off<0xC0000u || off>=MASHINA_LIBRARY_END || (off&4095u))return -1;
    return st_erase(off);
}
static int lib_host_prog(uint32_t off,const void *p,uint32_t n)
{
    if(off<0xC0000u || off>=MASHINA_LIBRARY_END || n>MASHINA_LIBRARY_END-off ||
       n>256u || ((off&255u)+n)>256u)return -1;
    return st_prog(off,p,n);
}
#include "../../firmware/src/preset_library_runtime.c"
#endif
#include "../../firmware/src/project.c"
#if FELUCCA_UNIFIED_DRUMS
#include "../../firmware/src/unified_store.c"
#include "../../firmware/src/unified_library.c"
#include "../../firmware/src/unified_layout.c"
#include "../../firmware/src/unified_wire.c"
#include "../../firmware/src/sequencer_persistence.c"
#endif

/* ------------------------------------------------- main.c and its HAL --- */
typedef struct { uint32_t magic, count, vec, pc, emu, dbg, rets, sp, r2, r6; } fm1_crash_t;
#define FM1_CRASH_MAGIC 0x43525348u
static fm1_crash_t fm1_crash;                     /* (none: main.c boot_leds runs the sweep) */
static struct { uint8_t p3_rst, wdt_con; uint32_t rst_src; } fm1_boot;
uint32_t _data_start[1], _data_end[1], _data_load[1], _bss_start[1], _bss_end[1];
uint32_t _pool_start[1], _pool_end[1], _rt_start[1], _rt_end[1], _rt_load[1];
/* (0.6.80) the RAM code and the low buffers (app.ld, JIANT 0.6.78): none here; each start the same array as its end,
 * so main.c's copy and clear loops do nothing */
#define _hot_start _hot_end
#define _low_start _low_end
uint32_t _hot_end[1], _hot_load[1], _low_end[1];
static uint32_t web_master_adc = 700;   /* MASTER, 0..1023 as the ADC reads it */
enum { FM1_ADC_BATT = 3, FM1_ADC_MASTER = 4 };
static int32_t fm1_adc_read(uint32_t ch) { return ch == FM1_ADC_MASTER ? (int32_t)web_master_adc : 620; }
static void fm1_adc_init(void) {}
static void fm1_timer5_ack(void) {}
static void fm1_timer5_start(void (*isr)(void), uint32_t prio) { (void)isr; (void)prio; }
void isr_timer5(void) {}
static void fm1_reboot(void) {}
static void fm1_core1_stop(void) {}               /* (0.6.71: no second core here, FELUCCA_DUAL_CORE 0) */
static void fm1_enter_uboot(void) {}
static void fm1_guard_lock_top(void) {}
static void fm1_irq_enable_all(void) {}
static void fm1_irq_init(void) {}
static void fm1_time_init(void) {}
static void fm1_reset_reason(void) {}
static void fm1_wdt_arm(uint32_t v) { (void)v; }
static void fm1_mailbox_clear(void) {}
static void fm1_guard_enable(uint32_t m) { (void)m; }
enum { FM1_GUARD_STACK = 1, FM1_GUARD_WRITE = 2, FM1_GUARD_BUS = 4, FM1_GUARD_PC = 8 };
#if FELUCCA_CDC
static void cdc_task(void) {}
#endif
/* main.c's calls into the USB driver (registers): nothing here (usb.c's own functions stay as they are) */
#define usb_poll() ((void)0)
#define usb_start() ((void)0)
#define usb_retry(ms) ((void)(ms))
#define usb_detach() ((void)0)
#include "../../firmware/src/master.c"
#include "../../firmware/src/main.c"
#undef usb_poll
#undef usb_start
#undef usb_retry
#undef usb_detach

/* --------------------------------------------------------- the device --- */
static uint32_t web_booted, web_boot_ms, web_last_frame;

static uint32_t web_seed_v = 1u;          /* (JIANT 0.4) the page's random seed before web_boot (worklet.js), else 1 */
/* main.c fm1_main's boot, up to the main loop (no USB, no UART, no panel setup) */
static void web_power_on(void)
{
    persist_boot();
    settings_init();
    prefs_update();                       /* main.c (JIANT 0.6.44): FX LATCH ON by default (0.6.58: here too) */
    usb_serial_apply();
    lcd_init();
    draw_splash();                        /* main.c: the splash (ui_draw.c) */
    memset(&felucca_dbg, 0, sizeof felucca_dbg);
    felucca_dbg.magic = DBG_MAGIC;
    fm1_input_init();
    fm1_adc_init();
    panel_init();
    felucca_init();
    master_boot();                        /* main.c (#137): the pot's level from the first block */
    kb_boot_hold = 1;                     /* main.c (#137): the keys silent under the splash */
    audio_init();
    boot_leds();                          /* main.c: the power-on LED sweep, from the scan's start */
#if !FELUCCA_UNIFIED_DRUMS
    autosave_boot(boot_clean);
#endif
    session_dice(web_seed_v);             /* main.c (JIANT 0.4): this session's macros (the page's seed: web_seed) */
    web_boot_ms = fm1_ms + 30u + SPL_HOLD;   /* main.c: 30 ms + the splash before the first frame */
    web_booted = 1;
}

/* one pass of main.c fm1_main's loop (what the browser has: no USB, editor, UBOOT, console) */
static void web_frame(void)
{
    int32_t b = fm1_adc_read(FM1_ADC_BATT);
    if (b > 0)
        song.batt_raw = song.batt_raw ? song.batt_raw + (b - song.batt_raw) / 32 : b;
    master_poll();
    felucca_dbg.ui_frames++;
    ui_input();
    settings_poll();
#if FELUCCA_UNIFIED_DRUMS
    sq_sync_service();
    sq_prefetch_poll();
    ud_store_poll();
#else
    autosave_poll();
#endif
#if !FELUCCA_UNIFIED_DRUMS
    song_poll();
#endif
    ui_leds();
    ui_draw();
}

/* output ring, stereo float, filled by web_ms, drained by web_render */
#define RING 4096u
static float ring[RING * 2];
static uint32_t ring_w, ring_r, web_samples_due;

/* one millisecond of the device: the clock, the audio halves due by now, the main loop */
static void web_ms(void)
{
    fm1_ms++;
    web_ticks += 1000u * FM1_TICKS_PER_US;
    web_samples_due += FS;
    while (web_samples_due >= 1000u * HALF_FRAMES) {      /* an I2S half: the audio ISR renders it */
        uint32_t k;
        const int32_t *o = &abuf[web_half * HALF_WORDS];
        web_samples_due -= 1000u * HALF_FRAMES;
        fm1_alnk0_irq();
        for (k = 0; k < HALF_FRAMES; k++) {
            uint32_t i = (ring_w++ % RING) * 2u;
            ring[i] = (float)o[2u * k] / 8388608.0f;
            ring[i + 1] = (float)o[2u * k + 1u] / 8388608.0f;
        }
        web_half ^= 1u;
    }
    if (!web_booted || (int32_t)(fm1_ms - web_boot_ms) < 0)
        return;
    if (web_boot_ms) {                                    /* main.c: the splash goes, the loop starts */
        web_boot_ms = 0;
        kb_boot_hold = 0;
        lcd_fill(0, 0, 240, 240, T_BG);
        web_last_frame = fm1_ms - 15u;
    }
    if (fm1_ms - web_last_frame >= 15u) {                /* main.c: a frame, then ui_input until 15 ms are over */
        web_last_frame = fm1_ms;
        web_frame();
    } else {
        ui_input();                                       /* main.c's wait loop */
    }
}

#define EXPORT __attribute__((used, visibility("default")))
#undef __attribute__

static float out_l[1024], out_r[1024];
/* Separate audition instance: never touches legacy kit or NOR. */
#include "../../firmware/src/unified_drums.c"
static ud_machine_t web_ud;
static int32_t web_ud_l[CTL],web_ud_r[CTL];
static uint32_t web_ud_pos=CTL;
EXPORT void web_ud_init(void){ud_init(&web_ud);web_ud_pos=CTL;}
EXPORT uint32_t web_ud_hit(uint32_t note,uint32_t vel){return ud_hit(&web_ud,note,vel);}
EXPORT uint32_t web_ud_hit_pad(uint32_t pad,uint32_t vel){return ud_hit_pad(&web_ud,pad,vel);}
EXPORT uint32_t web_ud_hit_channel(uint32_t note,uint32_t vel,uint32_t ch){return ud_hit_from(&web_ud,note,vel,1,ch);}
EXPORT void web_ud_panic(void){ud_panic(&web_ud);web_ud_pos=CTL;}
EXPORT uint32_t web_ud_set(uint32_t pad,uint32_t layer,uint32_t field,int32_t value){return ud_set(&web_ud,pad,layer,field,value);}
EXPORT int32_t web_ud_get(uint32_t pad,uint32_t layer,uint32_t field){return ud_get(&web_ud,pad,layer,field);}
static uint8_t web_ud_wire[UD_KIT_WIRE];
EXPORT uint8_t *web_ud_kit_buffer(void){return web_ud_wire;}
EXPORT uint32_t web_ud_kit_size(void){return UD_KIT_WIRE;}
EXPORT void web_ud_kit_save(void){ud_kit_save(&web_ud,web_ud_wire);}
EXPORT uint32_t web_ud_kit_load(uint32_t n){uint32_t r=ud_kit_load(&web_ud,web_ud_wire,n);if(!r)web_ud_pos=CTL;return r;}
EXPORT void web_ud_render(uint32_t n){
    if(n>1024)n=1024;
    for(uint32_t i=0;i<n;++i){
        if(web_ud_pos==CTL){ud_render(&web_ud,web_ud_l,web_ud_r);web_ud_pos=0;}
        out_l[i]=(float)clamp(web_ud_l[web_ud_pos],-65536,65536)/65536.0f;
        out_r[i]=(float)clamp(web_ud_r[web_ud_pos],-65536,65536)/65536.0f;
        ++web_ud_pos;
    }
}
#if FELUCCA_UNIFIED_DRUMS
/* Test hooks run inside the single audio-worklet thread; no hardware writes. */
EXPORT uint32_t web_ud_glo_state(uint32_t field,uint32_t track,uint32_t pad){
    if(field==0)return udg_page;
    if(field==1)return udg_track;
    if(field==2)return udg_group;
    if(track>=UD_TRACKS)return 0;
    if(field==3)return ud_effective_rx(&ud_device,track);
    if(field==4)return udg_tracks[track].level;
    if(field==5&&pad<16)return udg_tracks[track].pad[pad];
    if(field==6)return udg_activity[track];
    if(field==7&&pad<4)return udg_tracks[track].fx[pad];
    return 0;
}
EXPORT uint32_t web_ud_track_set(uint32_t t,uint32_t p,uint32_t l,uint32_t f,int32_t v){return ud_set_track(&ud_device,t,p,l,f,v);}
EXPORT int32_t web_ud_track_get(uint32_t t,uint32_t p,uint32_t l,uint32_t f){return ud_get_track(&ud_device,t,p,l,f);}
EXPORT uint32_t web_ud_track_rx(uint32_t t,uint32_t rx){if(t>=UD_TRACKS||rx>16)return 1;ud_device.tracks[t].rx=rx;ud_device.live_rx[0]=0;return 0;}
EXPORT uint32_t web_ud_random_mask(uint32_t t){return t<UDR_TRACKS?ud_random_mask[t]:0;}
EXPORT uint32_t web_ud_saved_rx(uint32_t t){return t<UD_TRACKS?ud_device.tracks[t].rx:0;}
EXPORT uint32_t web_ud_track_busy(uint32_t t){uint32_t n=0;for(uint32_t i=0;i<UD_VOICES;++i)n+=ud_device.voice[i].active&&ud_device.voice[i].track==t;return n;}
EXPORT uint32_t web_ud_device_busy(void){return ud_busy(&ud_device);}
EXPORT uint32_t web_ud_device_hit_pad(uint32_t pad,uint32_t vel){ud_apply_device_budget(load_tight);return ud_hit_pad(&ud_device,pad,vel);}
EXPORT uint32_t web_ud_library_slots(void){return UDL_SLOTS;}
EXPORT uint32_t web_ud_classic_enabled(void){return UD_CLASSIC;}
#if UD_SMP
EXPORT uint32_t web_ud_smp_reload(void){ud_panic(&ud_device);ud_panic(&web_ud);ud_smp_boot();return ud_smp_bank.slot[0].len;}
EXPORT uint32_t web_ud_smp_length(uint32_t i){return i<SMP_SLOTS?ud_smp_bank.slot[i].len:0;}
EXPORT uint32_t web_ud_smp_capacity(void){return SMP_DATA_BYTES;}
EXPORT uint32_t web_ud_smp_slots(void){return SMP_SLOTS;}
EXPORT const char *web_ud_smp_name(uint32_t i){return ud_smp_name(i);}
#endif
EXPORT uint32_t web_ud_fx_page(void){return ud_fx_page;}
EXPORT int32_t web_ud_fx_value(uint32_t p,uint32_t k){int16_t *v;const param_desc_t *d=ud_fx_desc(p,k,&v);return d&&v?*v:-32768;}
EXPORT uint32_t web_ud_fx_pages(void){return UD_FX_PAGES;}
EXPORT void web_ud_fx_set_test(uint32_t p,uint32_t k,int32_t v){int16_t *ptr;const param_desc_t *d=ud_fx_desc(p,k,&ptr);if(d&&ptr){uint32_t prev=song.g[G_RTYPE];*ptr=clamp(v,d->min,d->max);ud_cm_fx_adjust(prev);}}
EXPORT int32_t web_ud_eq_test(uint32_t k,int32_t v){if(k>3)return 0;if(v!=-999){if(k==3)global_eq_on=!!v;else global_eq_gain[k]=clamp(v,-15,15);}return k==3?global_eq_on:global_eq_gain[k];}
EXPORT uint32_t web_ud_menu_row(uint32_t page,uint32_t col){return page<MP_COUNT&&col<4?MPAGE[page].row[col]:MI_NONE;}
EXPORT uint32_t web_ud_clock_preference(void){return cpu_get(1)?320u:360u;}
EXPORT void web_ud_clock_preference_set(uint32_t mhz){cpu_put(1,mhz==320u);settings_save();}
EXPORT uint32_t web_ud_restore_enabled(void){return menu_get(MI_RESTORE);}
EXPORT uint32_t web_ud_audio_out(void){return menu_get(MI_AUDIO_OUT);}
EXPORT uint32_t web_ud_speedup(void){return !(ui_prefs&PREF_ACCEL_OFF);}
EXPORT int32_t web_ud_mono_sample(int32_t l,int32_t r){return audio_mono_sample(l,r);}
EXPORT uint32_t web_ud_led_setting(void){return settings_leds;}
EXPORT void web_ud_restore_set(uint32_t v){menu_put(MI_RESTORE,v!=0);settings_save();}
EXPORT uint32_t web_ud_sleep(void){return scr_get();}
EXPORT void web_ud_sleep_set(uint32_t v){scr_put(v);}
EXPORT int32_t web_ud_hit_state(uint32_t track,uint32_t pad,uint32_t layer,uint32_t field){
    const ud_voice_t *best=0;for(uint32_t k=0;k<UD_VOICES;++k){const ud_voice_t *v=&ud_device.voice[k];if(v->active&&v->track==track&&v->pad==pad&&v->layer==layer&&(!best||v->age>best->age))best=v;}
    if(!best)return -9999;switch(field){case 0:return best->hit_gain;case 1:return best->pitch16;case 2:return best->velocity;case 3:return best->wait;case 4:return 0;default:return -9999;}}
EXPORT void web_sq_test_init(void){sq_init();}
EXPORT uint32_t web_sq_management(uint32_t f){return f==0?sq_p:f==1?sq_s:f==2?sq_modal:f==3?sq_save_mode:f==4?sq_save_dest:f==5?sq_editor.dirty:f==6?sq_confirm:f==7?sq_leave_choice:0;}
EXPORT const char *web_sq_notice(void){return sq_notice;}
static int web_sq_long_row(void *ctx,uint32_t i,sqob_row_t *r){(void)ctx;*r=(sqob_row_t){(uint16_t)(256u+i%24u),0,1};return 0;}
EXPORT int32_t web_sq_seed_long(void){
    sq_init();if(sq_running||!sq_store.ready)return -99;
    sq_pat_t p;memset(&p,0,sizeof p);p.used=1;p.len=1;str_cpy(p.name,"LONG",17);p.hit[0][0]=(sq_hit_t){100,0,0,1};
    int rc=0;udl_io=5;
    for(uint32_t j=256;j<280&&!rc;j++)rc=sqob_pattern_save(&sq_store,j,&p,sq_code_buf,sizeof sq_code_buf);
    sqob_song_t s;memset(&s,0,sizeof s);str_cpy(s.name,"LONG SONG",17);s.rows=300;s.bpm=300;s.kit=1;s.repeat=1;s.level=100;s.count=1;
    if(!rc)rc=sqob_song_save(&sq_store,400,&s,web_sq_long_row,0,sq_code_buf,sizeof sq_code_buf);
    udl_io=0;return rc;
}
EXPORT int32_t web_sq_seed_banks(void){
    sq_init();if(sq_running||!sq_store.ready)return -99;
    sq_pat_t p;memset(&p,0,sizeof p);p.used=1;p.len=4;str_cpy(p.name,"BANK HIT",17);p.hit[0][0]=(sq_hit_t){100,0,0,1};
    int rc=0;udl_io=5;
    for(uint32_t j=1;j<=32&&!rc;j++)rc=sqob_pattern_save(&sq_store,j,&p,sq_code_buf,sizeof sq_code_buf);
    sqob_live_t v;sqob_live_defaults(&v);
    for(uint32_t bank=0;bank<2&&!rc;bank++){
        for(uint32_t j=0;j<16;j++){v.pattern[j]=bank*16u+j+1u;v.channel[j]=bank?15:16;v.note[j]=36+j;}
        v.bpm=bank?200:120;v.level=bank?20:100;rc=sqob_live_save(&sq_store,bank+1u,&v);
    }
    udl_io=0;return rc;
}
EXPORT uint32_t web_sq_bank_state(uint32_t field){return field==0?sq_live_bank:field==1?sq_live_dirty:field==2?sq_live_queue_pat+1u:field==3?sq_live_key_bank:field==4?sq_live_queue_bank:field==5?sq_live_pat[0]:field==6?sq_live_ch[0]:(uint32_t)(int32_t)sq_live_trn;}
EXPORT int32_t web_sq_seed_browser(void){
    sq_init();if(sq_running||!sq_store.ready)return -99;
    sq_pat_t p;int rc=0;udl_io=5;
    for(uint32_t j=1;j<=505&&!rc;j++){
        memset(&p,0,sizeof p);p.used=1;p.len=j<=40?16:32;
        if(j<=40){str_cpy(p.name,"C 000",17);uint32_t n=41u-j;p.name[2]='0'+n/100u;p.name[3]='0'+n/10u%10u;p.name[4]='0'+n%10u;
            p.hit[0][0]=(sq_hit_t){100,0,0,1};p.hit[1][15]=(sq_hit_t){100,0,0,2};p.hit[2][31]=(sq_hit_t){100,0,0,1};
        }else{str_cpy(p.name,"Z 000",17);p.name[2]='0'+j/100u;p.name[3]='0'+j/10u%10u;p.name[4]='0'+j%10u;
            if(j%2)for(uint32_t k=0;k<32;k++)p.hit[0][k].vel=128;}
        if(j==41)str_cpy(p.name,"a beta",17);if(j==42)str_cpy(p.name,"A ALPHA",17);
        if(j==43)str_cpy(p.name,"9 DIGIT",17);if(j==44)str_cpy(p.name,"- SPECIAL",17);
        if(j==45)str_cpy(p.name,"A ALPHA",17);
        rc=sqob_pattern_save(&sq_store,j,&p,sq_code_buf,sizeof sq_code_buf);
    }
    sqob_live_t v;sqob_live_defaults(&v);v.pattern[0]=40;if(!rc)rc=sqob_live_save(&sq_store,16,&v);
    udl_io=0;return rc;
}
EXPORT uint32_t web_sq_browser_state(uint32_t f){return f==0?sq_edit_page:f==1?sqb_filter:f==2?sqb_length:f==3?sqb_pads:f==4?sqb_total:f==5?sqb_pos:f==6?sqb_selected():f==7?sqb_first:f==8?sqb_count:sqb_confirm;}
EXPORT uint32_t web_sq_browser_row(uint32_t k){return k<sqb_count?sqb_list[k].id+1u:0u;}
EXPORT int32_t web_sq_store_result(void){return sq_store_result;}
EXPORT uint32_t web_sq_store_busy(void){return sq_store_busy();}
EXPORT uint32_t web_sq_store_count(uint32_t kind){uint32_t cursor=0,n=0;sqst_record_t r;while(!sqst_index_next(&sq_store,&cursor,SQOB_KIND,kind<<24,&r))n++;return n;}
EXPORT uint32_t web_sq_store_song_rows(uint32_t id){sqob_song_t v;return !sqob_song_load(&sq_store,id,&v)?v.rows:0;}
EXPORT uint32_t web_sq_store_live_ref(uint32_t k){sqob_live_t v;return k<16&&!sqob_live_load(&sq_store,1,&v)?v.pattern[k]:0;}
EXPORT uint32_t web_sq_test_hit(uint32_t p,uint32_t pad,uint32_t step,uint32_t vel,int32_t timing,int32_t pitch,uint32_t layer){if(p>=SQ_ID_LIMIT||pad>=SQ_PADS||step>=SQ_STEPS||vel>128||timing< -50||timing>50||pitch< -24||pitch>24||layer>2)return 0;sq_pat_t *v=sq_cache_get(p,1);if(!v)return 0;v->hit[pad][step]=(sq_hit_t){vel,timing,pitch,layer};sq_cache_mark(p);return 1;}
EXPORT uint32_t web_sq_test_length(uint32_t p){sq_pat_t *v=sq_cache_get(p,0);return v?v->len:0;}
EXPORT uint32_t web_sq_test_encoded(uint32_t p){sq_pat_t *v=sq_cache_get(p,0);return v?sq_code_encode(v,sq_code_buf,sizeof sq_code_buf):0;}
EXPORT uint32_t web_sq_test_encoding(void){return sq_code_buf[5];}
EXPORT void web_sq_test_start(uint32_t p){if(sq_cache_get(p,0))sq_start(0,p,sq_s);}
EXPORT void web_sq_test_stop(void){sq_stop();}
EXPORT uint32_t web_sq_test_play_row(void){return sq_play_row==SQ_ROW_NONE?255u:sq_play_row;}
EXPORT void web_sq_test_follow_setup(uint32_t random,uint32_t countin){
    sq_init();sq_stop();sq_page=0;sq_newsong(0);sq_editor.meta.bpm=120;sq_editor.meta.random=random;sq_editor.meta.countpat=countin?3:0;sq_editor.meta.count=1;
    for(uint32_t j=0;j<12;j++){sqob_row_t row={(uint16_t)((j==1?0:j%2)+1u),0,1};sqse_insert(&sq_editor,j,&row);}
    for(uint32_t j=0;j<3;j++){sq_newpat(j);sq_pat_cached(j)->len=4;sq_pat_cached(j)->hit[0][0]=(sq_hit_t){100,0,0,1};}sq_row=2;
}
EXPORT uint32_t web_sq_test_state(uint32_t f){return f==0?sq_running:f==1?sq_play_step:f==2?sq_hits_played:f==3?sq_play_pattern:f==4?sq_page:f==5?sq_run_pass:sq_run_row;}
EXPORT uint32_t web_sq_test_get(uint32_t p,uint32_t pad,uint32_t step,uint32_t f){if(p>=SQ_ID_LIMIT||pad>=SQ_PADS||step>=SQ_STEPS)return 0;sq_pat_t *v=sq_cache_get(p,0);if(!v)return 0;sq_hit_t *h=&v->hit[pad][step];return f==0?h->vel:f==1?(uint32_t)(int32_t)h->timing:f==2?(uint32_t)(int32_t)h->pitch:h->layer;}
EXPORT void web_sq_test_song(uint32_t random){
    sq_init();sq_stop();sq_newsong(0);sq_newpat(1);sq_newpat(2);
    sq_cache_get(0,1);sq_pat_cached(0)->len=sq_pat_cached(1)->len=sq_pat_cached(2)->len=1;
    sq_editor.meta.bpm=300;sqob_row_t a={1,0,2},b={2,240,3};sqse_insert(&sq_editor,0,&a);sqse_insert(&sq_editor,1,&b);
    sq_editor.meta.repeat=2;sq_editor.meta.countpat=3;sq_editor.meta.count=2;sq_editor.meta.random=random;
    for(uint32_t j=0;j<3;j++)sq_pat_cached(j)->hit[0][0]=(sq_hit_t){100,0,0,1};
    if(sq_cache_prepare_start(1,0,0)){sq_start(1,0,0);sq_prefetch_poll();}
}
EXPORT void web_sq_test_rec(uint32_t on){sq_rec_armed=on!=0;sq_recmode=0;sq_quant=100;sq_recvel=0;sq_reclayer=2;}
EXPORT uint32_t web_sq_live_state(uint32_t field){return field==0?sq_live_on:field==1?sq_live_stop:field==2?sq_live_key:field==3?sq_live_queued:field==4?sq_live_page:field==5?sq_live_pick:field==6?sq_live_bpm:field==7?sq_live_level:field==8?sq_step:field==9?udg_page:field==10?cm_ui_open:field==11?ud_ui_save_mode:field==12?sq_editor.meta.rows:field==13?sq_p:field==14?sq_live_pat[sq_live_pick]:field==15?sq_live_ch[sq_live_pick]:field==17?sq_live_reps:sq_live_note[sq_live_pick];}
EXPORT int32_t web_sq_test_djf(void){return song.g[G_DJF];}
EXPORT uint32_t web_ud_bank_state(void){return ud_device.bank_on|(ud_device.bank_pick<<1);}
EXPORT uint32_t web_ud_ui_state(uint32_t field){switch(field){case 0:return ud_ui_page;case 1:return ui.menu;case 2:return ui.menu?menu_page():0;case 3:return ud_ui_pad;case 4:return ud_ui_layer;case 5:return ui.menu_sel;case 6:return ud_ui_sub;default:return 0;}}
EXPORT uint32_t web_ud_model_count(void){return 1u;}
EXPORT uint32_t web_ud_layout_ready(void){return ud_layout_ready;}
/* Offline Web Library preflight: the exact native validators, not a
 * second JS implementation of UDK7 or the global FX/macro constraints.
 * This private WASM instance never applies the records or writes flash. */
EXPORT uint8_t *web_ud_validate_buffer(void){return udw_data;}
EXPORT uint32_t web_ud_validate_record(uint32_t kind,uint32_t size){
    if(kind==UDW_KIT&&size==UDL_REC)return udl_record_valid(udw_data);
    if(kind==UDW_PROJECT)return 0;
    if(kind==UDW_CURRENT&&size==UDS_BYTES){memcpy(ud_store_wire,udw_data,UDS_BYTES);return uds_validate();}
    return 0;
}
/* Exact shared command dispatcher; JS tests simulate request frames. */
static uint8_t web_udw_in[192],web_udw_out[UDW_REPLY];
EXPORT uint8_t *web_ud_wire_in(void){return web_udw_in;}
EXPORT uint8_t *web_ud_wire_out(void){return web_udw_out;}
EXPORT uint32_t web_ud_wire_call(uint32_t n,uint32_t now,uint32_t link){
    if(n>sizeof web_udw_in)return 0;
    uint32_t reply=udw_reply(web_udw_in,n,web_udw_out,now,link);
#if UD_SMP
    if(ud_smp_flash_busy&&panic_all_req){ud_panic(&web_ud);web_ud_pos=CTL;fm1_alnk0_irq();}
#endif
    return reply;
}
EXPORT void web_ud_flash_fail_after(int32_t n){web_fail_flash_after=n;web_torn_bytes=0;}
EXPORT void web_ud_flash_torn(int32_t n,uint32_t bytes){web_fail_flash_after=n;web_torn_bytes=bytes;}
EXPORT uint32_t web_ud_snapshot_save(void){ud_store_save();return ud_store_status;}
EXPORT uint32_t web_ud_snapshot_load(void){ud_store_load();return ud_store_status;}
EXPORT int32_t web_ud_legacy_write(uint32_t addr){return st_erase(addr);}
EXPORT int32_t web_ud_legacy_mprs(void){return mprs_erase(0xA0000u);}
EXPORT int32_t web_ud_legacy_lib(void){return lib_flash_erase(0xC0000u);}
EXPORT uint32_t web_ud_library_user_slots(void){return UDL_USER;}
EXPORT uint8_t *web_ud_library_entry(void){return udl_entry;}
EXPORT uint32_t web_ud_library_entry_size(void){return UDL_REC;}
EXPORT uint32_t web_ud_library_read(uint32_t slot){return udl_slot_read(slot,udl_entry);}
EXPORT uint32_t web_ud_library_write(uint32_t slot,uint32_t allow){return udl_slot_write(slot,udl_entry,allow);}
EXPORT uint32_t web_ud_library_recall(uint32_t slot){return udl_recall(slot);}
EXPORT uint8_t *web_ud_project_entry(void){return udl_project;}
EXPORT uint32_t web_ud_macro_state(uint32_t f){return f==0?cm_count:f==1?cm_ui_open:f==2?cm_wait:f==3?live_recall_on:f==4?ud_live_muted:cm_pick;}
EXPORT uint8_t *web_ud_macro_rows(void){return &cm_rows[0][0];}
EXPORT uint32_t web_ud_project_read(uint32_t p,uint32_t s){return udl_project_read(p,s,udl_project);}
EXPORT uint32_t web_ud_project_write(uint32_t p,uint32_t s){return udl_project_write(p,s,udl_project);}
EXPORT uint32_t web_ud_project_recall(uint32_t p,uint32_t s){return udl_project_recall(p,s);}
EXPORT uint32_t web_ud_track_ref(uint32_t t){return t<UD_TRACKS?ud_device.kit_ref[t]:0;}
EXPORT uint32_t web_ud_section_preview_ref(uint32_t t){return ud_sv_preview_ref(t);}
EXPORT const char *web_ud_section_preview_name(uint32_t t){return ud_sv_preview_name(t);}
EXPORT uint32_t web_ud_store_bad_track(void){return ud_store_bad_track;}
EXPORT uint32_t web_ud_capture_track(uint32_t t,uint32_t slot,uint32_t allow){return udl_capture_track(t,slot,allow);}
EXPORT uint32_t web_ud_capture_project(uint32_t p,uint32_t s){return udl_capture_project(p,s);}
EXPORT uint32_t web_ud_library_refs(uint32_t slot){uint32_t mask=0;return udl_referenced(slot,&mask)?0:mask;}

EXPORT void web_ud_device_store(uint32_t op){ud_store_request(op);}
EXPORT uint32_t web_ud_device_store_status(void){return ud_store_status;}
EXPORT uint32_t web_ud_name_char(uint32_t i){return ud_ui_name_on&&i<16u?(uint8_t)ud_ui_name[i]:0u;}
EXPORT void web_ud_device_cores(uint32_t n){mc_host=(n==2);mc_host_v12=(n==2);mc_off=0;}
EXPORT uint32_t web_ud_device_core_mask(void){return ud_mc_last;}
/* Deterministic governor injection for tests only; not hardware timing. */
EXPORT uint32_t web_ud_device_governor(uint32_t mode,uint32_t halves){
    for(uint32_t i=0;i<halves;++i){
        gov_tick(mode==1,mode==2,mode==0,mode==3);
        if(mode==3)ud_emergency_shed();
        ud_apply_device_budget(mode!=0);
    }
    return gov_cap;
}
/* Deterministic capture probe: hardware tick timings are not emulated. */
EXPORT void web_ud_peak_probe(uint32_t total,uint32_t voices,uint32_t setup){
    ud_half_profile.voices=voices;ud_half_profile.stage[UDP_SETUP]=setup;
    ud_profile_capture(total,0);
}
EXPORT uint32_t web_ud_peak_read(uint32_t low,uint32_t field){
    const ud_peak_profile_t *p=low?&ud_low_profile:&ud_peak_profile;
    return field==0?p->total:field==1?p->voices:p->stage[UDP_SETUP];
}
EXPORT uint32_t web_ud_device_voice_limit(void){return voice_cap();}
EXPORT uint32_t web_ud_device_actual_cap(void){return ud_device.limit;}
EXPORT uint32_t web_ud_device_cost_limit(void){return ud_device.cost_limit;}
EXPORT uint32_t web_ud_device_work(void){return ud_work(&ud_device);}
EXPORT uint32_t web_ud_device_budget_steals(void){return ud_device.budget_steals;}
EXPORT void web_ud_probe_clear_voices(void){ud_panic(&ud_device);}
EXPORT uint32_t web_ud_device_probe_hit(uint32_t note,uint32_t vel){
    ud_apply_device_budget(0);return ud_hit(&ud_device,note,vel);
}
EXPORT uint32_t web_ud_device_source(uint32_t source){
    uint32_t n=0;for(uint32_t i=0;i<UD_VOICES;++i)n+=ud_device.voice[i].active&&ud_device.voice[i].source==source;return n;
}
EXPORT uint32_t web_ud_device_set(uint32_t p,uint32_t l,uint32_t f,int32_t v){return ud_set(&ud_device,p,l,f,v);}
EXPORT int32_t web_ud_device_get(uint32_t p,uint32_t l,uint32_t f){return ud_get(&ud_device,p,l,f);}
EXPORT void web_ud_device_kit_save(void){ud_kit_save(&ud_device,web_ud_wire);}
EXPORT uint32_t web_ud_device_kit_load(uint32_t n){return ud_kit_load(&ud_device,web_ud_wire,n);}
EXPORT uint32_t web_ud_device_midi(uint32_t source,uint32_t status,uint32_t d1,uint32_t d2){
    if(source<1||source>4)return 0;
    if(!status&&(source==3||source==4))return midi_enqueue(0,source);
    if(status==0xf8||status==0xfa||status==0xfb||status==0xfc)return midi_enqueue(15u|(status<<8),source);
    if(status<0x80||status>=0xf0)return 0;
    return midi_enqueue((status>>4)|(status<<8)|((d1&127u)<<16)|((d2&127u)<<24),source);
}
EXPORT void web_sq_usb_connected(uint32_t on){usb.config=on?1:0;mo_r=mo_w;}
EXPORT uint32_t web_sq_usb_pop(void){return mo_r==mo_w?0:midi_out_q[mo_r++%MQ];}
EXPORT uint32_t web_sq_sync_state(uint32_t f){return f==0?sq_midi.source:f==1?sq_midi.clock_out:f==2?sq_midi.transport_rx:f==3?sq_midi.transport_tx:f==4?sq_midi.note_out:f==5?sq_midi.channel:f==6?sq_midi.local:f==7?sq_midi.gate:f==8?sq_sync_wait:f==9?sq_sync_paused:f==10?sq_sync_bpm:f==11?sq_elapsed:f==12?sq_sync_seen:sq_sync_grid;}
EXPORT void web_ud_device_panic(void){panic_all_req=1;}
EXPORT uint32_t web_ud_device_fx_input(void){
    uint32_t c=0,d=0,r=0;
    for(uint32_t i=0;i<CTL;++i){c|=(uint32_t)fxq_c[i];d|=(uint32_t)fxq_d[i];r|=(uint32_t)fxq_r[i];}
    return (!!c)|((!!d)<<1)|((!!r)<<2);
}

#endif
EXPORT float *web_out_l(void) { return out_l; }
EXPORT float *web_out_r(void) { return out_r; }
/* n frames (<= 1024) into out_l / out_r: the device runs until they exist */
EXPORT void web_render(uint32_t n)
{
    uint32_t k;
    if (n > 1024u)
        n = 1024u;
    while (ring_w - ring_r < n)
        web_ms();
    for (k = 0; k < n; k++) {
        uint32_t i = (ring_r++ % RING) * 2u;
        out_l[k] = ring[i];
        out_r[k] = ring[i + 1];
    }
}

/* the flash: erased, then the page's saved sectors (web_nor), then boot */
EXPORT uint8_t *web_nor(void) { return nor; }
EXPORT uint32_t web_nor_size(void) { return sizeof nor; }
EXPORT void web_nor_erase(void) { memset(nor, 0xFF, sizeof nor); }
EXPORT uint32_t web_flash_writes_count(void) { return web_flash_writes; }
EXPORT void web_flash_jedec_set(uint32_t id) { web_flash_jedec=id; }
#if MASHINA_EMU_REFS
/* Browser CI-only inspection of REAL firmware MPR1 invariants. These are
 * read-only probes apart from web_mpr_test_save(), which writes only the
 * emulator's in-memory NOR and is never called by the browser page. */
EXPORT uint32_t web_lib_slots(void) { return LIB_SLOTS; }
EXPORT uint32_t web_drums_engine_count(void) { return NENG_SHOWN; }
EXPORT uint32_t web_drums_engine_at(uint32_t i) { return eng_vis(i); }
EXPORT uint32_t web_drums_track_engine(uint32_t i) { return i<NTRK?trk[i].eng_req:255u; }
EXPORT void web_drums_test_hit(uint32_t i,uint32_t note,uint32_t vel) { if(i<NTRK)trk_note_on(&trk[i],note,vel); }
#if MASHINA_LIBRARY_SLOTS == 96u
EXPORT uint32_t web_factory_record(uint32_t slot)
{ return mashina_factory_decode(slot,library_record)?0u:(uint32_t)(uintptr_t)library_record; }
EXPORT uint32_t web_factory_object(uint32_t id)
{
    int rc=1;
    switch(id){
    case 0: rc=MASHINA_FACTORY_UNPACK(0,proj_wire_u.raw);break;
    case 1: rc=MASHINA_FACTORY_UNPACK(1,proj_wire_u.raw);break;
    case 10:rc=MASHINA_FACTORY_UNPACK(10,proj_wire_u.raw);break;
    }
    return rc?0u:(uint32_t)(uintptr_t)proj_wire_u.raw;
}
#endif
EXPORT uint32_t web_test_rx_channel(uint32_t track)
{ return track<NTRK?midi_rx[track]:0; }
EXPORT uint32_t web_lib_factory_engine(uint32_t slot)
{ uint32_t k; return library_factory_at(slot,&k); }
EXPORT uint32_t web_lib_factory_index(uint32_t slot)
{ uint32_t k; library_factory_at(slot,&k); return k; }
EXPORT uint32_t web_mpr_ref(uint32_t track)
{ return track < NTRK ? trk[track].user : 0u; }
EXPORT uint32_t web_mpr_dirty(uint32_t track)
{ return track < NTRK ? (uint32_t)mpr_source_modified(&trk[track]) : 2u; }
/* Investigation probes: distinguish source-fingerprint capture problems
 * from actual sound parameter or shared drum-kit mutations at runtime. */
EXPORT uint32_t web_mpr_origin_hash(uint32_t track)
{ return track < NTRK ? mpr_origin_hash[track] : 0u; }
EXPORT uint32_t web_mpr_current_hash(uint32_t track)
{ return track < NTRK ? mpr_current_sound_hash(&trk[track]) : 0u; }
EXPORT uint32_t web_mpr_track_hash(uint32_t track)
{
    if (track >= NTRK) return 0u;
    const track_t *t=&trk[track];
    uint32_t h=2166136261u;
    h=mpr_hash_bytes(h,&t->eng_req,sizeof t->eng_req);
    for(uint32_t i=0;i<P_COUNT;i++)if(!mpr_is_project_param(i)){
        int16_t v=motion_base_value(t,i);
        h=mpr_hash_bytes(h,&v,sizeof v);
    }
    return h;
}
EXPORT uint32_t web_mpr_drum_hash(void)
{
    uint32_t h=2166136261u;
    h=mpr_hash_bytes(h,dx_kit,sizeof dx_kit);
    h=mpr_hash_bytes(h,dx_kit12,sizeof dx_kit12);
    return h;
}
EXPORT uint32_t web_mpr_test_save(void)
{ return (uint32_t)mpr_live_save(0u,"BOOT TEST"); }
EXPORT uint32_t web_mpr_test_load(void)
{ return (uint32_t)mpr_live_load(0u); } /* emulator CI only, not browser UI */
EXPORT uint32_t web_mpr_test_used(void)
{ return (uint32_t)mpr_slot_used(0u); }
/* Browser-only RESTORE LAST regression helpers. Never used by the UI. */
EXPORT uint32_t web_mpr_restore_flag(void)
{ return (uint32_t)!!(ui_prefs & PREF_RESTORE_ON); }
EXPORT void web_mpr_restore_enable(void)
{
    ui_prefs |= PREF_RESTORE_ON;
    settings_save();
}
EXPORT uint32_t web_mpr_assign(uint32_t track,uint32_t source)
{ return (uint32_t)project_reference_load(track,source); }
EXPORT uint32_t web_mpr_autosave_writes(void)
{ return as.writes; }
EXPORT uint32_t web_mpr_autosave_record(void)
{
    uint8_t buf[MPR_MAX_RECORD];
    return (uint32_t)(st_load(OBJ_AUTOSAVE,buf,sizeof buf)==MPR_MAX_RECORD &&
                      mpr_get32(buf)==MPR_MAGIC);
}
EXPORT uint32_t web_mpr_boot_clean(void)
{ return (uint32_t)boot_clean; }
EXPORT void web_mpr_test_edit(uint32_t track)
{
    if (track < NTRK)
        trk[track].p[P_ATK] = (int16_t)(trk[track].p[P_ATK] + 1);
}
#endif
EXPORT void web_seed(uint32_t s) { web_seed_v = s; }   /* (JIANT 0.4) the session's macros: a seed of the page's */
EXPORT void web_boot(void)
{
    if (!web_booted)
        web_power_on();
}

/* input, by the printed labels: buttons bit b = B_FX .. B_OCTUP (panel.c), keys bit k = key k (F3 .. G5),
 * encoders by role (EN_SELECT .. EN_K4), MASTER 0..1023 */
static uint32_t web_btn_labels, web_key_mask;
EXPORT void web_buttons(uint32_t labels)
{
    uint32_t m = 0, b, old = fm1_in.buttons;
    web_btn_labels = labels;
    for (b = 0; b < NB; b++)
        if ((labels >> b) & 1u)
            m |= 1u << panel.btn[b];
    web_pressed |= m & ~old;
    web_released |= old & ~m;
    fm1_in.buttons = m;
}
EXPORT void web_keys(uint32_t mask)
{
    uint32_t old = fm1_in.notes;
    mask &= (1u << 27) - 1u;
    web_key_mask = mask;
    web_notes_pressed |= mask & ~old;
    fm1_in.notes = mask;
}
EXPORT void web_enc(uint32_t role, int32_t n)
{
    if (role < NE)
        web_enc_steps[panel.enc[role] % 7u] += n * panel.dir[role];
}
EXPORT void web_master(uint32_t v) { web_master_adc = v > 1023u ? 1023u : v; }
/* a channel message from Web MIDI, as a USB-MIDI packet arrives (usb.c midi_enqueue): 0 = the ring was full */
EXPORT uint32_t web_midi(uint32_t status, uint32_t d1, uint32_t d2)
{
    if (status < 0x80u || status >= 0xF0u)
        return 1;
    return (uint32_t)midi_enqueue((status >> 4) | status << 8 | (d1 & 127u) << 16 | (d2 & 127u) << 24, 1);
}

#if defined(MASHINA_EMU_BLE) && MASHINA_EMU_BLE
/* Simulated link lifecycle; the actual upstream BLE-MIDI packet decoder is shared
 * with the device build. Radio discovery, encryption and timing are not simulated. */
#define BLE_API static
#include "../../firmware/src/ble/ble_midi.c"
static struct ble_midi_dec web_ble_decoder;
static uint8_t web_ble_buffer[20];
static uint32_t web_ble_state, web_ble_received;
EXPORT uint32_t web_ble_control(uint32_t cmd)
{
    /* 0 off, 1 idle, 2 scan, 3 connected. Commands: off/on/scan/connect/disconnect. */
    if (cmd == 0 || cmd == 4) {
        if (web_ble_state == 3) (void)midi_enqueue(0,3u);
        web_ble_state = cmd == 0 ? 0 : web_ble_state ? 1 : 0;
        ble_midi_dec_reset(&web_ble_decoder);
    } else if (cmd == 1 && !web_ble_state) web_ble_state = 1;
    else if (cmd == 2 && web_ble_state == 1) web_ble_state = 2;
    else if (cmd == 3 && web_ble_state == 2) {
        ble_midi_dec_reset(&web_ble_decoder);
        web_ble_state = 3;
    }
    return web_ble_state;
}
EXPORT uint32_t web_ble_buf(void) { return (uint32_t)(uintptr_t)web_ble_buffer; }
EXPORT uint32_t web_ble_count(void) { return web_ble_received; }
EXPORT uint32_t web_ble_owner(uint32_t source,uint32_t ch,uint32_t note)
{ return mn_get((source==3u?16u:source==4u?32u:0u)+(ch&15u),note&127u); }
/* Inject peer 2 only for the independent ownership regression test. */
EXPORT uint32_t web_ble_second(uint32_t status,uint32_t d1,uint32_t d2)
{
    if(!status)return midi_enqueue(0,4u);
    if(status<0x80u || status>=0xF0u)return 0;
    return midi_enqueue((status>>4)|(status<<8)|((d1&127u)<<16)|((d2&127u)<<24),4u);
}
static void web_ble_sink(void *ctx, uint32_t pkt, uint16_t ts)
{
    (void)ctx; (void)ts;
    uint32_t st = (pkt >> 8) & 255u;
    if (st >= 0x80u && st < 0xF0u && midi_enqueue(pkt, 3u)) web_ble_received++;
}
EXPORT uint32_t web_ble_packet(uint32_t n)
{
    if (web_ble_state != 3 || !n || n > sizeof web_ble_buffer) return 0;
    return ble_midi_dec(&web_ble_decoder, web_ble_buffer, (uint16_t)n, web_ble_sink, 0);
}
#endif

/* the LEDs: bit b = the button labelled b lit (bit 14: PLAY's green), keys bit k; the dim glow and the breath alike */
static uint32_t led_on(const uint8_t *l, uint32_t id)
{
    uint32_t c, r;
    for (c = 0; c < FM1_NCOL; c++)
        for (r = 1; r < 5u; r++)
            if (FM1_KEYMAP[r][c] == (int8_t)id)
                return (l[c] >> r) & 1u;
    return 0;
}
static uint32_t led_buttons(const uint8_t *l)
{
    uint32_t b, m = 0;
    for (b = 0; b < NB; b++)
        m |= led_on(l, panel.btn[b]) << b;
    return m;
}
static uint32_t led_keys(const uint8_t *l)
{
    uint32_t k, m = 0;
    for (k = 0; k < 27u; k++)
        m |= led_on(l, 14u + k) << k;
    return m;
}
EXPORT uint32_t web_lit_buttons(void)
{
    return led_buttons(fm1_led) | ((fm1_led[LED_PLAY_GREEN >> 3] >> (LED_PLAY_GREEN & 7u)) & 1u) << 14;
}
EXPORT uint32_t web_lit_keys(void) { return led_keys(fm1_led); }
EXPORT uint32_t web_dim_buttons(void) { return led_buttons(fm1_led_dim); }
EXPORT uint32_t web_dim_keys(void) { return led_keys(fm1_led_dim); }
EXPORT uint32_t web_dim_level(void) { return web_dim_lo; }
#if FELUCCA_UNIFIED_DRUMS
/* Emulator test hooks: inspect the actual published LED masks. */
EXPORT void web_ud_led_mode(uint32_t mode){if(mode<LEDS_COUNT)settings_leds=(uint8_t)mode;}
EXPORT uint32_t web_ud_mid_buttons(void){return led_buttons(fm1_led_mid);}
#endif
EXPORT uint32_t web_breath_buttons(void) { return led_buttons(fm1_led_breath); }   /* #119: dark .. ~60 % of lit */
EXPORT uint32_t web_breath_keys(void) { return led_keys(fm1_led_breath); }
EXPORT uint32_t web_mid_keys(void) { return led_keys(fm1_led_mid); }   /* the DRUM grid's beats: a steady mid level */
/* the power-on sweep running: each LED's level now (hal/fm1_led_anim.h: 0..64 /64 of lit, | 0x80 the glow under
 * it), 0..13 the buttons by label, 14..40 the keys F3..G5; 0 when it is not */
EXPORT uint8_t *web_anim_levels(void)
{
    static uint8_t lv[FM1_ANIM_NBTN + FM1_ANIM_NKEY];
    uint32_t f = web_anim_frame(), i;
    if (!fm1_led_anim_on())
        return 0;
    for (i = 0; i < FM1_ANIM_NBTN + FM1_ANIM_NKEY; i++)
        lv[i] = (uint8_t)fm1_anim_level(f, i < FM1_ANIM_NBTN ? (i < NB ? panel.btn[i] : i) : i, web_anim_glow);
    return lv;
}

/* Legacy song-generator API: retained as inert exports for older emulator
 * test harnesses. MASHINA does not provide GEN or a song sequencer. */
EXPORT void web_gen(uint32_t genre, uint32_t seed, uint32_t energy, uint32_t form)
{
    (void)genre; (void)seed; (void)energy; (void)form;
}
EXPORT const char *web_gen_last(void) { return ""; }
EXPORT uint32_t web_gen_count(void) { return 0u; }
EXPORT const char *web_gen_name(uint32_t i) { (void)i; return ""; }

/* Live-only stress fixture: all six tracks use percussion engines. */
EXPORT void web_test_heavy(void)
{
    static const uint8_t ENG[NTRK] = {ENGI_DRUM, ENGI_DRUMLAB, ENGI_DRUMLAB, ENGI_DRUMIND, ENGI_DRUMLAB, ENGI_DRUMLAB};
    uint32_t p;
    for (p = 0; p < NTRK; p++) {
        track_t *t = &trk[p];
        set_engine_of(t, ENG[p]);
        t->engine = t->eng_req;
        t->xf_on = 0;
        t->p[P_MUTE] = 0;
        trk_note_on(t, 36, 110);
        trk_note_on(t, 38, 110);
        trk_note_on(t, 42, 100);
    }
    ui.force = 1;
}

EXPORT uint32_t web_test_user_preset(uint32_t i) { return (uint32_t)up_used(i); }

EXPORT uint16_t *web_screen(void) { return web_fb; }
EXPORT uint32_t web_screen_draws(void) { return web_draws; }
EXPORT uint32_t web_screen_metrics(uint32_t field) { return field?web_lcd_pixels:web_full_clears; }
EXPORT void web_screen_force(void) { ui.force=1;ui_draw(); }
EXPORT uint32_t web_now_ms(void) { return fm1_ms; }
EXPORT uint32_t web_playing(void) { return song.playing; }
EXPORT uint32_t web_live_only(void) { return FELUCCA_NO_SEQUENCER != 0; }
/* Emulator drum audition buttons follow the selected track's actual MIDI map. */
EXPORT uint32_t web_drum_pad_note(uint32_t lane)
{
    uint32_t ti = song.sel;
    if (ti >= NPART || lane >= 12u) return 255u;
    if (trk[ti].eng_req == ENGI_DRUM)
        return drum_midi_custom[ti] ? drum_midi_note[ti][lane] : DRUM_NOTE12[lane];
    if (trk[ti].eng_req == ENGI_DRUMLAB || trk[ti].eng_req == ENGI_DRUMIND)
        return drumlab_midi_custom[ti] ? drumlab_midi_note[ti][lane] :
               (36u + lane);
    return 255u;
}
EXPORT uint32_t web_drum_selected_track(void) { return song.sel; }
EXPORT uint32_t web_sample_rate(void) { return FS; }

/* (0.7.1) stems from the browser (web/emu/stems.js): a backup file's objects into this device, as the editor's RESTORE
 * writes them (editor_backup.c ed_bk_commit, not built here): the songs' sections and index into the flash, the user
 * presets, the live music last into RAM; then a song or the live section rendered with parts left out of the mix (fx.c
 * mix_skip: the part still runs, only its sound and sends are left out), each part alone in turn */
EXPORT uint8_t *web_bk_buf(void) { return proj_wire_u.raw; }
EXPORT uint32_t web_bk_max(void) { return (uint32_t)sizeof proj_wire_u.raw; }
EXPORT uint32_t web_bk_put(uint32_t id, uint32_t len)   /* the bytes in web_bk_buf(): 0 = done, 1 unknown, 2 bad, 4 flash */
{
    uint8_t *raw = proj_wire_u.raw;
    if (len > sizeof proj_wire_u.raw) return 2;
    if (id == 0u || (id >= 40u && id < 40u + NSONG * 4u)) {   /* the live music; song s's section k (song 1: the slots) */
        uint32_t s = (id - 40u) / 4u, k = (id - 40u) % 4u;
        if (!len) return 0;
        if (!proj_import(&proj_scratch, raw, (int)len)) return 2;
        proj_bound(&proj_scratch);
        if (id == 0u) return project_restore_runtime(&proj_scratch) ? 2u : 0u;
        if (!proj_pack((project_store_t *)raw, &proj_scratch)) return 2;
        if (!s)                                        /* song 1's sections live in RAM too (the slots) */
            memcpy(&proj_slot[k], raw, sizeof proj_slot[0]);
        return st_save(s ? OBJ_SONG1 + (s - 1u) * 4u + k : OBJ_PROJECT0 + k, raw, sizeof(project_store_t)) ? 4u : 0u;
    }
    if (id == 1u) {                                    /* saved settings: migrate PER4/PER5 into PER6 */
        persist_t p = {0};
        if (len > sizeof p || len < 8u) return 2u;
        memcpy(&p, raw, len);
        if (!settings_import(&p, (int)len)) return 2u;
        if (st_save(OBJ_SETTINGS, &p, sizeof p)) return 4u;
        persist_saved = p;
        return 0u;
    }
    if (id == 10u) {                                   /* the song index: the rows and scenes, into RAM too */
        if (len != sizeof song_idx || ((const song_index_t *)raw)->magic != SONG_MAGIC) return 2;
        memcpy(&song_idx, raw, sizeof song_idx);
        song_idx.cur = 0;
        chain_config = song_idx.rows[song_cur];        /* (the rows now, as editor_backup.c) */
        return st_save(OBJ_SONGIDX, raw, len) ? 4u : 0u;
    }
    if (id == 6u || id == 7u) return !len ? 0u : st_save(OBJ_UPRESET0 + id - 6u, raw, len) ? 4u : 0u;   /* user presets */
    if (id == 9u) {                                    /* their FM6 patches */
        if (!len) return 0;
        if (len != sizeof upf || !upf_valid((const upf_t *)raw)) return 2;
        memcpy(&upf, raw, sizeof upf);
        return upf_save() == 2 ? 4u : 0u;
    }
    return id == 1u || id == 8u || (id >= 2u && id <= 5u) ? 0u : 1u;   /* (settings, the retired bank, the current song's
                                                         * sections: the songs' ids carry them) */
}
EXPORT uint32_t web_bk_len(uint32_t id)   /* the object as it is now, into web_bk_buf(): its length, 0 none */
{
    uint8_t *raw = proj_wire_u.raw;
    if (id == 0u) {                                    /* the live music, packed as a section is stored */
        project_capture(&proj_scratch);
        return proj_pack((project_store_t *)raw, &proj_scratch) ? (uint32_t)sizeof(project_store_t) : 0u;
    }
    if (id == 10u) {                                   /* the index with this song's rows as they are now (song_flush) */
        song_idx.rows[song_cur] = chain_config;
        memcpy(raw, &song_idx, sizeof song_idx);
        return (uint32_t)sizeof song_idx;
    }
    if (id >= 40u && id < 40u + NSONG * 4u) {
        uint32_t s = (id - 40u) / 4u, k = (id - 40u) % 4u;
        int n;
        if (!s) {                                      /* song 1's sections: the RAM slots (as editor_backup.c ids 2..5) */
            if (!project_used(k)) return 0;
            memcpy(raw, &proj_slot[k], sizeof proj_slot[0]);
            return (uint32_t)sizeof proj_slot[0];
        }
        n = st_load(OBJ_SONG1 + (s - 1u) * 4u + k, raw, (uint32_t)sizeof proj_wire_u.raw);
        return n > 0 ? (uint32_t)n : 0u;
    }
    return 0;
}
EXPORT void web_mix_skip(uint32_t mask) { mix_skip = (uint8_t)mask; }
EXPORT uint32_t web_song_select(uint32_t n) { return (uint32_t)song_switch(n, 1); }   /* 0 = done (stopped, n < 8) */
EXPORT uint32_t web_song_cur(void) { return song_cur; }
EXPORT uint32_t web_song_rows(void) { return chain_config.count; }
EXPORT uint32_t web_song_bars(void)                    /* the rows' bars, once round (stems.js: a LOOP song's length) */
{
    uint32_t i, n = 0;
    for (i = 0; i < chain_config.count && i < CHAIN_ROWS; i++) n += chain_config.row[i].bars ? chain_config.row[i].bars : 1u;
    return n;
}
EXPORT uint32_t web_song_end(void) { return SONG_END(&chain_config); }   /* 0 once, 2..8 times, 255 round and round */
EXPORT uint32_t web_song_play(void) { return chain_prepare(); }   /* 0 = the song starts (song_main.c's codes) */
EXPORT void web_play(uint32_t on) { transport_req = (uint8_t)(on ? 1u : 2u); }
EXPORT uint32_t web_beat_samples(void) { return beat_samples(); }
EXPORT uint32_t web_trk_live(void) { return trk_live; }

#include "sample-kit-api.h"
