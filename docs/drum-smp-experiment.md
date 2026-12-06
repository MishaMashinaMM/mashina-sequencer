# DRUM-SMP — storage feasibility experiment

Base: MASHINA DRUMS weighted-polyphony, 35d1bcac. No device code is connected to this prototype. Do not flash an image from this branch as a sample engine yet.

## Verified source-level flash map

Both known supported NOR chips are 1 MiB. Current firmware application: 536072 / 584336 bytes, 48264 bytes free. Main RAM: 1908 bytes free; external pool: 14848 bytes free. Sample audio must not be allocated in either the app image or a complete RAM buffer.

Retired, currently write-blocked DRUMS sectors:

- 0x97000–0x9FFFF (36 KiB), former project store / FM6 companion.
- 0xDC000–0xDFFFF (16 KiB), former legacy USER store.
- 0xE5000–0xE7FFF (12 KiB), former legacy autosave / FM6 voice bank.

The app HAL FL_STORE_OK includes these exact regions. The DRUMS ud_write_allowed gate currently excludes them; the DRUMS layout initialization currently preserves them. The update loader excludes all of these sectors from its update-record cleanup and does not write application data outside 0x4000–0x92FFF. No changes to these gates in this commit.

Proposed: two 32 KiB sample-bank generations, A=0x97000–0x9EFFF, B=0xDC000–0xDFFFF + 0xE5000–0xE7FFF + 0x9F000. B is logically contiguous, physically segmented. Header occupies 256 bytes, leaving 32512 bytes of shared sample payload per generation. Four descriptors carry names, offsets, lengths and sample rates. Existing kits, projects, performance, BLE settings, app slot, OTA staging, stock OTA record and unknown reserved regions remain untouched.

This is reclaimed *legacy* storage, not confirmed blank flash. Require explicit one-time approval and backup of any older firmware data before claiming these sectors. Never reformat current DRUMS data. Downgrade to an older DRUMS build or switch firmware may make these samples inaccessible or overwrite them; backup/export first.

## Format and playback plan

Provisional signed 8-bit mono PCM, per sample 8 / 11.025 / 16 / 22.05 / 32 kHz, shared budget. At 22.05 kHz: 1.47 seconds total, about 369 ms per slot if equally divided. Lower sample rates can extend duration; actual audio quality depends on material. Test PCM before considering ADPCM: variable pitch, independent polyphony, random access and near-full RAM favor cheap direct PCM playback. XIP unencrypted window and cache coherency must be confirmed physically on both chips; no SPI command reads from the audio callback. Use a tiny position/step state in the existing voice union, not another voice allocator. Measure worst-case high-pitch overlapping playback, both cores, BLE, FX and EQ. Preserve existing engine behaviors.

Same SEL and ENV layout. Four global slots, each selectable by sample name. EDIT and LFO unavailable; no velocity-to-timbre or HUMANIZE tone processing for this engine; common pitch/velocity/timing/level/pan/choke/retrigger/FX/alternate/bank controls remain. UDK7 has spare model IDs but current REC target codes 6/7 mean shared FX/GLO. Preserve old macro rows; use a backward-compatible explicit sample target encoding, not a conflicting engine index. Old validators must fail safely for new sample-enabled kits. No size changes to existing records without separate justification.

## Storage and web integration plan

Use header-last commits and CRC for the entire packed bank; update inactive bank, preserve active generation through interrupted writes. No auto-format at boot. Validate metadata and expected payload CRC first; current prototype uses a replayable stream source and no full-bank RAM buffer. For real USB protocol, use a bounded staged transaction that writes only the inactive bank and validates all data before header commit. Need stale-generation comparison, exclusive ownership of shared flash, explicit quiet/panic semantics for bank writes, and recovery from lost USB responses. Avoid firmware-wide protocol incompatibility. Add SAMPLES tab in the same MASHINA web layout with WAV import/conversion, preview, rename, queue, checksum verification and exact readback. Backups/performance files must include global sample bank with independent versioning; old backups without sample data must not silently clear samples. Show shared-slot impact, protect used sample slots against accidental removal. No reflashing needed after initial feature firmware install.

## Status

Isolated reusable map/header/streamed storage prototype and NOR interruption tests. No actual flash writes, model ID additions, UI changes, audio changes or installer yet. Physical acceptance, RAM/code measurements and sample playback quality are not established.

## Playback implementation

The read-only engine is integrated as model 23 / UDK7 engine index 6. Four shared slots are exposed in SEL, existing ENV controls and FX/bank/humanize/alternate are reused. Unsupported timbre and LFO controls are rejected. A separate REC field-bit discriminator preserves existing global FX/GLO macros. Slot data is read directly from validated sector pointers; the 16-byte cursor fits inside the existing voice-state union. No actual sample write gate is enabled yet. Native first playback build: 538472 bytes application (45864 bytes free), 96556 bytes main RAM (1748 free); pool unchanged. The next step is the sample streaming write protocol and the Web Library interface.

## Temporary hardware-audition defaults
Four CC0-1.0 one-shots from Octal house-core (https://github.com/octalmusic/octal-samples, pinned commit 22d222ce36e290ba3792c776811aa9c69dcc8776). Original paths: samples/kicks/tight-01.wav, samples/snares/snap-01.wav, samples/hats/closed-01.wav, samples/cymbals/ride-01.wav (ride derived from public-domain uzu-drumkit). See upstream LICENSES.md for provenance. The generator verifies Git blob hashes and converts to signed 8-bit mono PCM. Defaults are temporary app-resident samples, overridden by any valid persistent sample bank. No legacy sectors are reclaimed. No sample upload support yet. Existing 32 USER/32 LIBRARY kits are unchanged.

## Agreed follow-up: sixteen variable-length sample positions

2026-12-04: Adopt 16 globally shared sample slots, any number of populated slots from 1 to 16 (allow an empty staging bank too). No fixed per-slot audio allocation. Each slot retains its identity when another slot is replaced or cleared; existing kit references must not be silently renumbered. UDK7 already reserves four bits for kind, so slots 0–15 fit without enlarging kit records. Update every sample-specific range check and exported capability. The current SMP1 four-descriptor header, eight-sector pointers and 16.16 cursor are NOT sufficient for the larger bank: introduce a versioned multi-page header and safe larger position range (e.g. 17.15 or 18.14, depending on confirmed capacity), with header-last A/B transaction and full CRC verification. Audit actual ownership and XIP before enabling writes. No application-flash headroom counted as writable storage.

Web Library SAMPLES tab: 16 independent rows, name, sample rate, converted PCM bytes and duration; total used / device-reported usable payload capacity, free or over-budget bytes and occupied slots. Budget reflects final converted/trimmed mono signed 8-bit PCM, not source WAV file size. Rates 8, 11.025, 16, 22.05, 32 kHz. Updating a slot subtracts its old length; empty slots use zero payload. Stage locally, reject excess before any device write; never silently truncate or downsample. Preserve other slots, warn about affected kit references, preview, and export/import collections. Query actual device capacity instead of hardcoding provisional 76 KiB. First integrate 16+16 kit geometry, MUTATE removal and packed factory recipes from the separate audit; no new physical sample write authorization in this change.

The browser staging and packing module `web/drums-sample-core.mjs` implements byte accounting and validates the exact final payload independently of the future wire protocol. This is not the UI or physical upload implementation.

## Sixteen-slot SMP2 implementation (read-only)

SMP2 uses 512 bytes of metadata (16 packed 28-byte descriptors, CRC, two header pages), with the magic/commit page written last. The playback cursor is Q17.15, preserving the 16-byte voice state while supporting a future 76 KiB sample bank. Physical firmware still reads only the old 32 KiB map; the 19-sector (76 KiB per generation) expanded map is deliberately host-test-only until 16+16 kit storage is integrated and ownership verified. Usable payload is 32256 bytes now, or 77312 bytes if the expanded map is approved. Existing four-slot SMP1 prototype records are not adopted by SMP2; no physical writable sample bank was released. The four audition defaults are generated in SMP2 format. All 16 sample indices fit UDK7 unchanged.

## Compact geometry integration

The firmware now reserves 11 kit A/B banks (16 USER + 16 LIBRARY), retains all four project banks and current-performance locations, and uses compatibility marker v7. The former upper 11 kit banks are no longer cleared or written by kit storage; 22 sectors are added to the read-only sample map, making two 76 KiB generations with 77312 usable audio bytes each. Sample writes are still disabled. Existing 32+32 users must export backups before changing geometry. Inherited melodic MUTATE polling is compiled out; 16 provisional factory kits use independently compressed 608-byte recipes (3440 bytes plus 34-byte index). All 32 original draft recipes remain in factory/drums-kit-recipes.h; final factory selection remains provisional.

All five rates are independently selectable per sample. At the compact 77,312-byte payload limit, 8 kHz provides 9.664 seconds total and 11.025 kHz provides approximately 7.012 seconds. No bank ABI changes or extra per-voice RAM are required.

## USB transfer implementation

SMP2 read and write operations share the existing USB SysEx session, with 32-bit byte offsets. A complete collection is staged in the browser and validated before transmission. The device validates all 512 header bytes before the first erase, streams payload pages only to the inactive generation, checks each page's readback and the complete payload CRC, then commits the header last. No full-bank RAM buffer. The previous active generation is preserved. First use explicitly confirms reclaim of the retired sectors. A successful commit (or ambiguous final-header failure) blocks another sample write until restart, when the audio engine binds the latest valid generation. No reflashing. The browser verifies every returned byte and provides Read FM1, independent sample collection backups, and Write to FM1 with a full-bank replacement warning. Existing kit and project backups remain separate from sample collections. Hardware confirmation of XIP playback and actual flash behavior is still required before release.

## Reclaimed application tail

The compact application slot shrinks by 72 KiB to 0x7CA90. The entire encrypted app/config region must end at or before physical 0x81000. The legacy 0x93000 package and loader remain unchanged, deliberately allowing firmware updates to erase the reclaimed tail. The unencrypted XIP window starts at 0x81000 in DRUMS. Each sample bank retains the existing 19-sector prefix and adds nine sectors from [0x81000,0x93000), for 28 sectors / 114,176 usable PCM bytes per generation. No change to kit geometry, metadata ABI or project locations. Q17.15 remains sufficient. No embedded audition audio; uninitialized banks are empty. Back up samples separately before firmware updates. The loader may destroy long samples in the reclaimed tail; re-import the saved collection rather than assuming it survived. Physical validation remains required.

## Single-bank SMP3 (supersedes the A/B design above)

The same 56 physical sectors are now one 229,376-byte bank with a 512-byte header and 228,864 usable PCM bytes (223.5 KiB). The protected sectors precede the application tail. SMP3 rejects previous SMP2 headers; export the old collection with the previous Web Library before upgrading, then import the unchanged portable JSON. Slot numbering, kit and project records remain unchanged. Playback uses Q18.14 position/step in the same 16-byte voice structure. PANIC handshake is mandatory before the first destructive operation, incoming notes and CC macros are blocked during the transfer, and the output is muted. The header is committed last after payload CRC and per-page readback. Once validated, XIP is refreshed with core parking and pointers are published under the IRQ lock. No restart required. Invalid/partially written banks are silent; interruption may destroy the collection but not the firmware or other storage. Timeout/abort releases PANIC; restore the collection to recover. Hardware tests remain necessary.
