# MASHINA DRUMS — User manual

Dedicated finger-drumming and live percussion firmware for the M-VAVE FM1. Four MIDI tracks, each with 16 pads and two independent sound layers per pad. No song sequencer or melodic synthesizer.

## 1. Getting started and controls

Connect a MIDI pad controller or keyboard via TRS MIDI or USB MIDI from a host. The FM1 receives the notes assigned to its pads, without octave repetition. GLO → MIXER opens at startup. Choose the track with ALGORITHM there, set K1 RX to the controller's channel (1–16 or ANY), and turn K2 for volume and K3 for pan. Tracks sharing a channel can sound together. The activity dot indicates received MIDI.

On pad pages, PRESET selects pads 1–16, ALGORITHM selects layer A/B, SELECT selects pages, and K1–K4 edit the displayed cards. A selected disabled layer is still editable. HOME opens/closes system settings with a short press. GLO + OCT− is panic. PLAY and OCT buttons have special bank functions outside contextual menus.

Panel buttons are fully bright when held or active, and otherwise share a steady idle glow. The current page (including HOME and REC), armed PLAY mode and selected bank are indicated without blinking.

| Button | Purpose |
| --- | --- |
| SEL | Pad note, pad enable, engine, sound |
| EDIT | Engine-specific sound parameters |
| ENV | Layer mix, velocity, performance |
| FX | Layer sends and shared effects |
| LFO | Independent layer modulation |
| ARP | Humanize and alternate strikes |
| SEQ | Layer bank membership |
| PLAY | Global live bank switching |
| REC | CC macros and live section recall |
| GLO | Track/global mixer and settings |
| SAVE | Kits, projects, current performance |
| HOME | System menu |

## 2. Build a kit

In SEL → PAD MAP, K1 sets MIDI NOTE (0–127), K2 PAD ON (both layers), K3 ENGINE and K4 SOUND (selected layer). Several pads may use the same note. In ENV → MIX, K1 LAYER ON, K2 LEVEL (0–127), K3 PAN (−64 to +64), K4 PITCH (−24 to +24 semitones). A pad or layer switched off cannot be enabled by a performance bank.

Choose any of seven engines independently for each layer. EDIT exposes synthesis parameters; SELECT moves through pages.

| Engine | Sounds and character |
| --- | --- |
| DRUM-X | 8 electronic sounds; morph, tune, tone, decay, noise, FM, oscillator and filter shaping |
| DRUM-LAB | 10 synthesized percussion sounds; pitch, sweep, body, snap, noise, tone, drive, wires, weight, metal |
| DRUM-AC | 12 acoustic-style sounds; tune, damp, body, hit, wires, brightness, metal, ring |
| DRUM-IND | 12 mechanical/industrial sounds; grain, decay, weight, strike, motion, air, crunch, tail |
| DRUM-808 | 16 classic electronic percussion sounds |
| DRUM-909 | 16 classic sounds including cymbals and hi-hats |
| DRUM-SMP | 16 replaceable user sample slots shared by all tracks |

Both classic engines offer TUNE, DECAY, ATTACK, TONE, BODY, SNAP, DRIVE and GRAIN. They are editable sound engines, not user sample importers. Different engines may be combined in one pad or kit.

Select DRUM-SMP with K3 in SEL and a sample slot with K4. Combine a sampled sound with a synthesized sound or another sample. ENV, FX, velocity zones, choke, retrigger, timing, bank membership, HUMANIZE (except TONE) and ALTERNATE apply as usual. EDIT, LFO and V>S are unavailable for DRUM-SMP. Empty slots are silent.

## 3. Velocity, timing and articulation

ENV → VELOCITY: K1 VEL MIN, K2 VEL MAX (1–127, inclusive), K3 CURVE (LINEAR, SOFT, HARD, FIXED), K4 OFFSET (0–100 ms per layer). Nonoverlapping ranges select different layers at different strike strengths; overlapping ranges layer them. Track delay (0–50 ms) adds to the layer delay.

ENV → PERFORMANCE: K1 CHOKE (OFF or groups 1–7, per pad and track), K2 RETRIGGER (OVERLAP or RESTART, per pad), K3 V>S (0–127, per layer, velocity-to-timbre amount), K4 CHANNEL (ANY or 1–16, per pad in addition to track RX). Choke cancels older sounds in the same group, e.g. open and closed hi-hats. RESTART retires earlier hits of that pad before triggering its layers.

## 4. Modulation and live variations

LFO → MODULATION: K1 DESTINATION (LEVEL, PAN, PITCH, TONE, DIST, CHORUS, DELAY, REVERB), K2 WAVE / MODE (sine, triangle, square, saw or random, FREE or TRIG), K3 RATE (0.1–16 Hz), K4 DEPTH (OFF–100%). FREE runs independently of strikes; TRIG restarts at onset. Classic 808/909 pitch is sampled at the strike, not continuously modulated. Other destinations modulate over time. Set depth OFF for no modulation.

ARP → HUMANIZE (1/2): K1 HUMANIZE ON/OFF, K2 DEPTH 1–100%, K3 TARGET (ALL, PITCH, VELOCITY, TIMING, TONE). Each hit varies independently without changing the saved sound. At full depth the ranges are approximately ±1 semitone, ±20% velocity, 0–20 ms added delay, and ±32 tone units. Velocity zones use the incoming velocity before variation. Default OFF, depth 25%.

ARP → ALTERNATE (2/2): K1 HIT 1 A, K2 HIT 1 B, K3 HIT 2 A, K4 HIT 2 B, each 0–100% of original layer gain. All default to 100%. Example: 100/0 then 0/100 alternates two snares. 100/25 then 25/100 alternates blended layers. Settings are per pad, regardless of selected layer; each pad has its own counter, reset to hit 1 on kit/project recall. Zero gain skips that layer. Silent alternate rows can advance the counter.

SEQ → BANK MODE: K1 MODE, K2 BANK A, K3 BANK B (ON/OFF per layer). MODE OFF ignores bank membership. MODE ON plays the layer only in enabled banks when a bank is selected. Press PLAY to arm bank mode; neither bank is selected initially. OCT− selects A, OCT+ selects B; only the selected OCT LED is fully bright. PLAY OFF returns to the original setup. All four tracks switch together; existing disabled pads/layers and velocity zones still apply. Newly muted voices fade or cancel if pending. Membership is stored with the kit; live bank selection starts OFF at reboot. SAVE, REC and system dialogs retain their contextual shortcuts.

## 5. Mixing, FX and connectivity

GLO has seven pages: MIXER (RX, LEVEL, PAN, activity); PAD MIXER (16 pad levels, four at a time via PRESET); TUNING (transpose ±36 semitones, fine ±50 cents, delay 0–50 ms); SENDS (chorus, delay, reverb, distortion); EQ (three bands ±15 dB and on/off); SYSTEM (load mode, CPU usage and voice count); BLUETOOTH. Voice capacity is shared dynamically, not per track. Choose a conservative load setting if audio breaks up.

Polyphony is shared by all four tracks and adapts to sound and effects complexity. Two cores at 320 MHz are recommended for heavily layered kits. Long cymbal tails may be retired to make room for new hits. The SYSTEM page shows CPU load and voice usage; reduce LOAD if needed.

FX → PAD FX sets individual layer chorus, delay, reverb and distortion amounts (0–100%). Further FX pages edit the shared distortion, delay, reverb and chorus processors. SELECT changes pages; ALGORITHM selects effect groups on global FX pages.

Bluetooth MIDI supports up to two compatible controllers; in GLO → BLUETOOTH use K1 RADIO, K2 SCAN, ALGORITHM to select the device, K4 right to connect / left to drop. Wait for LINKED. Wired MIDI can also be used. The emulator's Bluetooth panel is simulated.

## 6. MIDI macros and recall

Tap REC to open/close the 32 CC macro list. OCT+ arms capture; send a CC from your controller, then navigate to a supported parameter and turn its knob. REC lists captured destinations. SELECT selects a macro, ALGORITHM enables/disables it, K1 selects toggle/continuous response, K2/K3 set range endpoints, K4 reverses response. OCT− requests deletion; confirm with OCT+ or cancel with OCT−. Macros are saved with projects and current performance.

Hold REC to activate Live Recall; FX, SEL, ENV, LFO now recall sections A, B, C, D of the selected project. Hold REC again to exit recall mode. An empty section can mute the performance until a valid section is recalled. The buttons return to their usual functions when recall mode is off.

### Live kit randomization and MIDI channel switching (CC85–90)

These six CC numbers are reserved, not assignable REC macros.

| MIDI CC | Command | Channel |
| --- | --- | --- |
| CC85 | Slight kit variation (10–30%) | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC86 | Heavy kit variation (30–60%) | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC87 | Restore original kit sound | CH13 → T1, CH14 → T2, CH15 → T3 |
| CC88 | T1: value 127 → CH1, value 0 → CH2 | Any |
| CC89 | T2: value 127 → CH1, value 0 → CH2 | Any |
| CC90 | T3: value 127 → CH1, value 0 → CH2 | Any |

For CC85–87, use momentary buttons (127 on press, 0 on release). Values 64–127 trigger; 0–63 re-arm. Repeated high values without release are accepted at intervals of at least 120 ms. Each variation starts from the original patch, not the previous random result. Slight changes two eligible EDIT parameters per enabled synthesized layer, heavy up to four; the percentages refer to the full parameter range, rounded to valid steps. Tuning, selectors, pad and layer activation, level, pan, FX, MIDI mappings, DRUM-SMP and all other performance settings are protected. Existing drum tails continue; new hits use the variation. HUMANIZE remains independent. Manual EDIT changes also update the original. CC87 restores the original patch; kit or project recall clears the variation. RESTORE LAST, SAVE ALL, current-performance backup and project capture retain the original rather than temporary variations. Deliberately SAVE a varied kit into USER to keep it as the new original.

For CC88–90, use toggle buttons: 64–127 sets CH1 and 0–63 sets CH2, not a relative toggle. The command channel is independent of the playing channel. GLO > MIXER shows the effective RX, and individual pad channel restrictions still apply (set a pad to ALL to follow track RX). Existing tails finish normally. These are temporary track overrides; project or performance recall restores saved channels, and manually changing RX in GLO cancels that track's override. T4 is unaffected by all six commands.

## 7. Kits, projects and Web Library

There are 16 USER kits (001–016), 16 LIBRARY kits (017–032), and eight projects with A–D sections. A kit contains 16 pads × two layers, including all editing and performance parameters. A project section references one to four stored kit slots and stores track/global mixer settings, FX and macros separately. Replacing a shared kit affects every referencing section.

SAVE → USER: ALGORITHM selects track, PRESET or K1 selects USER slot, K2 LOAD, K3 ERASE, K4 SAVE; choose an action and confirm with OCT+. Follow overwrite confirmation and name prompt. In the name editor SELECT/ALGORITHM moves the cursor, PRESET/K knobs change characters; OCT+ confirms, OCT− cancels. SAVE → PRESETS browses both banks; select track and kit then K3 LOAD and OCT+. LIBRARY is not a panel USER save destination.

A project section saves track/global mixer settings, global EQ, global FX and macros alongside its kit references. Confirmed SAVE, LOAD and ERASE actions stop sounding voices before storage operations; referenced kits remain protected. The name editor wraps through its alphabet in both directions, including the blank character.

SAVE → PROJECTS selects the project and section; SAVE → SECTIONS selects A–D in the current project. K3 LOAD and K4 SAVE, confirm with OCT+. Save each kit you want to include in USER first. A section may use one to four assigned tracks; unassigned tracks recall silent. Edited assigned kits must be saved before storing a section. Use separate slots for different versions. SAVE → TOOLS provides current-performance storage/restore; follow the on-screen action and confirmation.

HOME → CONTROLS → RESTORE LAST (ON by default) automatically saves the current performance after it has been unchanged and silent for at least 10 seconds, with at most one automatic write per minute after a successful save. It restores that snapshot on startup, including unsaved kit adjustments. Allow time for autosave before switching off, or use SAVE ALL for an explicit snapshot. OFF disables automatic save/restore; LOAD ALL remains available. SAVE ALL and autosave share the same snapshot. Screen sleep is always NEVER. Keep HOME closed while waiting for autosave.

HOME → CONTROLS → AUDIO OUT (K2) selects STEREO (default) or MONO. MONO combines left and right at half gain each and sends the same signal to both analog output channels. USB audio remains stereo. The setting is saved globally, independently of kits and projects. LED brightness is fixed to HIGH.

HOME → CONTROLS → KNOB SPEEDUP (K4, default ON) accelerates fast turns on wide numeric ranges, including all GLO mixer/tuning/send/EQ controls, SEL, ENV, EDIT, FX, LFO, ARP, REC range endpoints and long SAVE selections. Slow turns stay precise; OFF gives one step per detent. Switches and short lists remain precise in either mode.

For one mixer input in MONO mode, use a stereo TRS-to-dual-TS breakout and connect either branch. Do not short the unused output with a mono plug.

The dedicated DRUMS Web Library manages complete kits, project sections and current performance over USB MIDI. Use Chrome or Edge on HTTPS or localhost. Open the [DRUMS Web Library](https://mishamashinamm.github.io/mashina-drums-fw/web-library/). CONNECT FM1 opens a progress dialog and verifies the device snapshot. Stop playing during transfers.

**USER / LIBRARY:** the left table shows the 16 positions of the selected bank. Add device kits or the entire bank to Available kits, or open/add a portable JSON collection. Add factory kits without connecting. Save collection writes a JSON file to your computer; Open JSON replaces the offline list and Add JSON appends. Click kits to select, Ctrl/Command-click for multiple, Shift-click for a range; choose a destination or drag onto a slot. Names are edited inline. Queue selected stages consecutive positions within one bank. Clearing a USER slot and restoring a factory LIBRARY kit also stage changes. Review shared project references before writing; nothing is sent until Write queued changes is confirmed.

**PROJECTS:** add a section to the offline collection with its exact dependent kits. Save/open the JSON section collection. To restore a section at any destination, add bundled kits to the kit collection, queue them into your chosen slots, then select the matching positions for T1–T4. Unassigned tracks remain unassigned. A project cannot be written with missing dependencies.

**BACKUP:** Save complete backup writes the verified device snapshot, including 32 kit positions, 32 sections and current performance. Save staged performance includes queued changes. Open offline workspace permits rearranging a backup without connecting. Open backup for restore and Stage restore prepare the complete restore; Write queued changes confirms it. Writes stop on failure and are individually verified, not one atomic device transaction. Reconnect and inspect before retrying. Current performance restores to RAM; use SAVE ALL to persist it immediately, or let RESTORE LAST autosave it. Export USER 001–016 creates a slot-ordered collection of 16 refined factory kits for handover. Factory restoration writes the compiled default kit bytes into a LIBRARY position. The original MASHINA 96-slot library and synthesizer Web Editor are incompatible. Do not use them with DRUMS. USB is for library transfer; Bluetooth is for playing. Back up before firmware changes. A complete performance snapshot does not include Bluetooth pairings or every system setting.

**SAMPLES:** 16 shared slots, 228,864 bytes (223.5 KiB) of 8-bit mono audio. Choose 8, 11.025, 16, 22.05 or 32 kHz when importing. Lower rates allow longer samples (up to 28.61 seconds total at 8 kHz, 20.76 at 11.025 kHz). Add audio files, replace individual slots, preview, rename or clear them. Slot numbers stay fixed across kits. Open collection and Save collection use portable JSON. Read FM1 retrieves the current samples. Stop all external sequencers and playback before Write to FM1; FM1 enters PANIC MODE, ignores notes, writes and verifies the collection, then activates it immediately. No restart or reflash. An interrupted write can erase the collection; save both the old and new collections first. Samples are not included in complete kit/project backups. Before firmware updates, save samples separately with the previous Web Library; reimport them if erased. Earlier 32+32 kit backups can be imported as portable collections, not restored directly. Earlier dual-bank sample collections must be exported before updating.

## 8. Emulator and installation

Open the [emulator](https://mishamashinamm.github.io/mashina-drums-fw/emu/) in your browser. Switch on and play with the MIDI test panel or controller; export emulator data before changing versions.

Install MASHINA DRUMS using the [Web Installer](https://mishamashinamm.github.io/mashina-drums-fw/webapp/installer/) in Chrome or Edge. Back up kits, projects and samples using the matching previous firmware tools before changing firmware. Connect just one FM1 by USB and do not unplug or power off during installation. Incompatible firmware data is erased; keep DRUMS and MASHINA backups separate.

## 9. Credits

MASHINA DRUMS by Misha Mashina, based on JIANT by Juan Ignacio Antonucci (Juan Jiant) and Felucca by Hügelton Instruments. Classic engine code adapted from Charles Vestal's X0X; Bluetooth MIDI based on Melodee / Optimist. GPL-3.0-only; original source and third-party notices retained.

**CPU clock:** New installations default to 320 MHz. The optional 360 MHz setting may be unstable on some FM1 units, particularly with two cores and Bluetooth enabled. If crashes occur, use 320 MHz or one core. Existing saved CPU preferences are retained; the clock selection takes effect after a complete power cycle. Automatic single-core recovery remains enabled.
