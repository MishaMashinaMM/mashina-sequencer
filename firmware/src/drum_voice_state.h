/* SPDX-License-Identifier: GPL-3.0-only
 * One state slot for each existing track/voice. Each slot holds only the
 * current drum model's state. No allocation, no shared inter-track writes.
 */
#ifndef MASHINA_DRUM_VOICE_STATE_H
#define MASHINA_DRUM_VOICE_STATE_H
#include "drum_voice_types.h"
typedef union {
    drum_lane_t dx;
    dlab_voice_t lab;
    struct { ac_voice_t voice; int32_t plate[3]; } ac;
    ind_voice_t ind;
} drum_voice_state_t;
static drum_voice_state_t drum_voice_state[NPART][NVOICE];
static uint8_t drum_voice_engine[NPART];
/* Keep the old engine's state until the normal fade completes. First hit
 * also prepares the slot, for host harnesses that set engine directly. */
static void drum_state_prepare(uint32_t ti, uint32_t engine)
{
    if (ti >= NPART || drum_voice_engine[ti] == engine) return;
    memset(drum_voice_state[ti], 0, sizeof drum_voice_state[ti]);
    drum_voice_engine[ti] = (uint8_t)engine;
}
_Static_assert(sizeof(drum_voice_state_t) == sizeof(drum_lane_t),
               "largest drum voice must remain the DRUM-X state");
#endif
