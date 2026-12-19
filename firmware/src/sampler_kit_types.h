/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef SAMPLER_KIT_TYPES_H
#define SAMPLER_KIT_TYPES_H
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
#endif
