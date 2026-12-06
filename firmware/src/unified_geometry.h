/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef MASHINA_DRUMS_GEOMETRY_H
#define MASHINA_DRUMS_GEOMETRY_H
#define UD_KIT_USER 8u
#define UD_KIT_LIBRARY 0u
#define UD_KIT_COUNT (UD_KIT_USER+UD_KIT_LIBRARY)
#define UD_KIT_BASE 0xA0000u
#define UD_KIT_BANKS 3u
#define UD_KIT_END 0xA6000u
#define UD_SONG_BASE 0x59000u
#define UD_SONG_END 0x71000u /* reserved, no writes until sequencer implementation */
#endif
