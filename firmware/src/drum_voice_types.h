/* SPDX-License-Identifier: GPL-3.0-only
 * DRUM-X state: Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant).
 * Other percussion state definitions retained from MASHINA v1.0.
 * These types are also used by standalone host DSP tests.
 */
#ifndef MASHINA_DRUM_VOICE_TYPES_H
#define MASHINA_DRUM_VOICE_TYPES_H
#include <stdint.h>
typedef struct {                                         /* a hit */
    uint32_t ph, ph2, inc;                               /* the phases; the last block's end increment */
    int32_t ea, en, ep;                                  /* amplitude, noise (Q30), pitch (Q15) envelopes */
    int32_t ic1, ic2, rng;                               /* the noise filter's state, the noise */
    int32_t mo;                                          /* WARP: the modulator's last output (its feedback) */
    uint32_t ph3;                                        /* (JIANT 0.4) the SINE pitch modulation's phase */
    int32_t lp;                                          /* (JIANT 0.5) the output's one-pole low-pass state */
    int32_t hl;                                          /* (0.6.17) the last half-rate sample (dx_run's upsampling) */
    int32_t b1, b2;                                      /* (0.6.36) TONE's band-pass state */
    uint32_t ph4;                                        /* (0.6.49) LAYER's oscillator phase */
    uint8_t live, trig, choke;
    uint16_t hpos, hsum, hseed;                          /* (0.7.9) CLAP's HANDS: half-rate samples since the hit, the
                                                          * hands come in so far (Q12, over the hit's own), this hit's dice */
} dx_voice_t;

typedef struct {
    uint32_t phase, phase2, phase3, seed, base_inc;
    uint32_t age_samples;
    int32_t body_env, snap_env, sweep_env, wire_env; /* Q24, initially 1.0 */
    int32_t noise_lp, wire_lp;                   /* Q15 one-pole states */
    int32_t body_fast_lp, body_slow_lp;          /* Stage 23C snare low-mid band */
    uint8_t active;
    int8_t perf_timbre;                           /* per-hit velocity-to-sound offset */
} dlab_voice_t;

typedef struct {
    dx_voice_t x;                /* the hit */
    uint8_t owner;               /* the voice playing the lane: index + 1, 0 = none */
    int8_t st;                   /* its semitones from the lane's pitch (the GM map) */
    uint8_t mg;                  /* its group mute's fade: DXG_FADE (sounding) .. 0 (muted, silent) */
    uint8_t age;                 /* blocks since the hit (255: and more): PUNCH's shape */
    int8_t rm, rt;               /* (0.5.1) X-MOD RAND: this hit's MORPH offset, its tune (1/16 semitones) */
    int16_t bc, bd, bs;          /* (0.6.82) a step's BEND on the hit: now, where to, a block's step (1/16 semitones) */
    uint8_t dm, fl, fv;          /* (0.8.5) its TOUCH 0..3 (DXO_*: SHORT GHOST FLAM, 0 as the kit has it); FLAM: blocks
                                  * to the hit itself (0 none), its velocity */
} drum_lane_t;

typedef struct {
    uint32_t phase[3], inc, seed, age;
    int32_t body, transient, noise_lp, noise_fast, wires_lp;
    uint8_t kind, active;
} ac_voice_t;

typedef struct {
    uint32_t rng, age;
    int32_t lp, mid, slow, rough, band, band_low, bright_lp, amp, hit;
    uint8_t kind, active;
} ind_voice_t;
#endif
