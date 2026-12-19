/* SPDX-License-Identifier: GPL-3.0-only
 * Voice split masks are internal audio state, never storage/wire ABI.
 * Baseline builds retain a single machine word. Wider experimental builds
 * have up to 60 sounding slots and four separate retirement slots. */
#ifndef SAMPLER_VOICE_MASK_H
#define SAMPLER_VOICE_MASK_H
#include <stdint.h>
#if UD_VOICES + UD_FADE_VOICES <= 32
typedef uint32_t ud_voice_mask_t;
#define UD_MASK_BITS 32u
#else
typedef uint64_t ud_voice_mask_t;
#define UD_MASK_BITS 64u
#endif
_Static_assert(UD_VOICES>=12u&&UD_VOICES+UD_FADE_VOICES<=UD_MASK_BITS,"voice partition mask capacity");
#define UD_ALL_MASK ((ud_voice_mask_t)~(ud_voice_mask_t)0 >> (UD_MASK_BITS-UD_VOICES-UD_FADE_VOICES))
static inline ud_voice_mask_t ud_voice_bit(uint32_t k){return (ud_voice_mask_t)1u<<k;}
static inline ud_voice_mask_t ud_lowest_bit(ud_voice_mask_t mask){return mask&((ud_voice_mask_t)0-mask);}
#endif
