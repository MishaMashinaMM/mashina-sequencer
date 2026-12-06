# MASHINA DRUMS v1.1 — FM1 drum performance firmware

**MASHINA DRUMS** turns the M-VAVE FM1 into a dedicated finger-drumming instrument and live percussion sound module. Four tracks, 16 dual-layer pads per track, six sound engines, combining synthesis and user samples. Sequencer development baseline; sequencing is not enabled yet.

![MASHINA DRUMS — six engines, user samples, dual-layer pads, live modulation, kit randomization, MIDI channel switching and performance banks](docs/mashina-overview.svg)

**[Web Installer](https://mishamashinamm.github.io/mashina-drums-fw/webapp/installer/) · [Web Library](https://mishamashinamm.github.io/mashina-drums-fw/web-library/) · [Emulator](https://mishamashinamm.github.io/mashina-drums-fw/emu/) · [User manual](https://mishamashinamm.github.io/mashina-drums-fw/manual/)**

## Performance features

| Feature | What you can do |
| --- | --- |
| **Five synthesis engines** | DRUM-X (8 sounds), DRUM-LAB (10), DRUM-IND (12), DRUM-808 and DRUM-909 (16 each). Choose independently for each layer. |
| **DRUM-SMP sampler** | 16 shared, replaceable samples; 223.5 KiB (228,864 bytes) of 8-bit mono audio; five sample rates from 8 to 32 kHz. Mix samples with synthesized sounds or other samples on any pad. |
| **Four tracks × 16 pads × two layers** | Mix engines freely, assign MIDI notes and channels, set independent layer volume, pitch, pan, velocity zones and timing. |
| **Live articulation** | Per-pad choke groups and overlap/restart retrigger, per-layer velocity curve and velocity-to-timbre. |
| **LFO** | Independent layer modulation of level, pan, pitch, tone and FX; five waveforms, free or triggered. Classic pitch modulates at onset. |
| **HUMANIZE** | Per-hit random pitch, velocity, timing and tone variation, independently by layer. |
| **Live kit randomization** | CC85/86 create slight (10–30%) or heavy (30–60%) variations of eligible synthesis parameters across an entire kit; CC87 restores the original. CH13–15 target T1–T3. Samples and performance settings stay intact. |
| **Live MIDI routing** | CC88/89/90 temporarily set T1/T2/T3 to CH1 (127) or CH2 (0), from any MIDI channel. Saved RX and T4 stay intact. |
| **ALTERNATE** | Four independent gain multipliers for two alternating hits of a pad. |
| **BANK MODE** | Three live setups: original, A, B. Set membership per layer; PLAY and OCT−/OCT+ switch all four tracks. |
| **Mixer and effects** | Track and pad levels, track tuning, additive timing, chorus, delay, reverb, distortion and three-band EQ. |
| **External MIDI** | Independent track RX (including ANY), per-pad note/channel and 32 assignable CC macros. Up to two compatible Bluetooth MIDI controllers plus wired MIDI, with independent input routing. |
| **32 kit slots** | 16 USER (001–016) and 16 LIBRARY (017–032). Eight projects × four A–D sections, each referencing one to four kits and retaining mixer, EQ, global FX and macros. |
| **Live recall** | Hold REC and select A–D with FX / SEL / ENV / LFO. GLO + OCT− panic. |
| **Adaptive polyphony** | Shared voice capacity adapts to sound complexity and effects; two cores distribute the work. |
| **RESTORE LAST** | Automatic performance save and restore, including unsaved kit adjustments but excluding temporary CC85–90 variations and routing overrides; SAVE, LOAD and ERASE stop sounding voices before storage. |
| **AUDIO OUT** | Global stereo or clipping-safe averaged mono for the analog output; USB audio stays stereo. |
| **KNOB SPEEDUP** | Fast turns sweep wide parameter ranges and long lists; slow turns remain precise. Circular character selection when naming kits and projects. |
| **Complete panel** | Every function button has a dedicated use; HOME opens the system menu. No song sequencer. |

## Live MIDI commands

| CC | Action | MIDI channel |
| --- | --- | --- |
| 85 | Slight kit variation (10–30%) | CH13 / 14 / 15 → T1 / 2 / 3 |
| 86 | Heavy kit variation (30–60%) | CH13 / 14 / 15 → T1 / 2 / 3 |
| 87 | Restore original kit | CH13 / 14 / 15 → T1 / 2 / 3 |
| 88 / 89 / 90 | T1 / T2 / T3: 127 = CH1, 0 = CH2 | Any |

Use momentary buttons for CC85–87 (127 press, 0 release) and toggle buttons for CC88–90. A new variation is always based on the original; explicitly save a varied kit to USER to keep it. Project recall restores saved routing; per-pad RX restrictions remain active. All six commands leave T4 unchanged.

## User manuals

[English](docs/MASHINA_MANUAL.md) · [Српски](docs/MASHINA_MANUAL.sr.md) · [Español](docs/MASHINA_MANUAL.es.md) · [Русский](docs/MASHINA_MANUAL.ru.md) · [日本語](docs/MASHINA_MANUAL.ja.md) · [हिन्दी](docs/MASHINA_MANUAL.hi.md)

## Play, create and manage sounds

[Play in the browser emulator](https://mishamashinamm.github.io/mashina-drums-fw/emu/) or install MASHINA DRUMS on your FM1 using the [Web Installer](https://mishamashinamm.github.io/mashina-drums-fw/webapp/installer/). The [Web Library](https://mishamashinamm.github.io/mashina-drums-fw/web-library/) manages USER and LIBRARY kits, project sections, complete performance backups and portable JSON collections. Drag kits to any position, rename them, and write verified changes to FM1.

### DRUM-SMP

Import audio files in SAMPLES and choose 8, 11.025, 16, 22.05 or 32 kHz. The shared memory holds up to 28.61 seconds at 8 kHz or 20.76 seconds at 11.025 kHz. Preview, rename and replace any of the 16 slots, save your collection as JSON and write it to FM1. Stop external sequencers and playback before writing. FM1 automatically enters PANIC MODE and activates the verified samples without restarting or reflashing. Select DRUM-SMP in SEL with K3 and the sample with K4; use layer controls to shape and combine sounds.

**Before installation or updates:** save kits and projects using the matching previous Web Library, and save samples separately using SAMPLES → Read FM1 → Save collection. An interrupted sample write or firmware update can erase the sample collection. Earlier 32+32 kit backups can be imported as portable collections; earlier dual-bank samples must be exported before updating. Use Chrome or Edge with USB MIDI permission. Do not use the original MASHINA installer or Web Library for DRUMS.

## Credits and license

MASHINA DRUMS by **Misha Mashina**. Based on [JIANT by Juan Ignacio Antonucci (Juan Jiant)](https://github.com/juanjiant-bit/JIANT) and [Felucca](https://github.com/hugelton/Felucca) by Hügelton Instruments. Classic engines adapted from [X0X by Charles Vestal](https://github.com/charlesvestal/fm1-x0x). Bluetooth MIDI based on [Melodee / Optimist](https://github.com/keremimo/melodee).

[GPL-3.0-only](LICENSE). Source credits and third-party licenses remain intact. Legacy upstream manuals and technical documents are historical references, not DRUMS operating instructions.

### SEQUENCER development note

The acoustic engine (DRUM-AC) has been retired. Existing engine IDs, including DRUM-SMP (23), are not renumbered. Factory recipes formerly using DRUM-AC now use DRUM-LAB substitutes; old kit records containing the retired engine are rejected, not silently reassigned. The 16-slot sample bank retains its original physical map and capacity. Back up kits, projects and samples before any future firmware installation.
