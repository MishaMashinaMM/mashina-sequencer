# MASHINA SEQUENCER — historical UI development notes

> Historical notes below describe successive test stages, not the current operating instructions. For current features, MIDI examples and installation warnings see [User manual](MASHINA_MANUAL.md).

This branch is a **RAM-only UI development preview**, not a flashable release.
The existing sampler, 384 KiB sample bank, eight USER kit slots and 96 KiB reserved song region remain unchanged. The new screens have scratch capacity for eight patterns, four songs and 24 arrangement entries; these are temporary preview limits, not the final storage design. No scratch data is persisted.
SEQ: PRESET pattern, ALGORITHM pad, SELECT step, K1 hit/velocity, K2 timing, K3 transpose, K4 layer. EDIT: length, duplicate, clear, delete. LFO: arrangement, settings, tools, performance. REC: long press opens configuration; short press arms the preview. SAVE names the current scratch object. PLAY starts/stops RAM pattern or song audition, with actual sampler hit triggering, per-hit layer selection, transpose and timing, count-in and arrangement selection. Song start requires a saved USER kit. REC captures MIDI into a looping pattern; structural editing is currently stopped-only. This is an early scheduler, not a validated final implementation; extreme tempo changes and exact boundary timing need further tests. Long-press PLAY restarts the current audition. Power-loss-safe persistence and boundary-edit staging are still pending. GLO > MIXER adds the actual master DJ filter with MIDI CC learn support; GLO > CC MACROS opens the existing editor. No installer or deployment is authorized.

## Second UI iteration
ENV owns PAD MAP plus the three prior pages. SELECT navigates all four song pages and eight GLO pages (PRESET selects CC macro rows). EDIT and GLO MIXER use the original FX grid renderer. SAVE combines kit operations and list; SEQ has 10-pixel rows and two single-line controls per row, and resets the cursor on pattern changes. SEL has 16 one-based pattern assignments, live BPM/level/DJ/transpose, and independent MIDI mappings (defaults CH16 notes36–51). Hold SEL to arm; white-key or matching MIDI note starts/queues; SEL stops at the pattern boundary. Duplicate MIDI mappings are rejected. The current kit is retained, nonmatching MIDI notes remain playable. Live tempo changes apply at the next pattern boundary, level/transpose on new hits, filter immediately. Negative timing on live step one is clamped to the boundary to permit a last-moment launch or stop. All live configuration is volatile in this preview. The final storage layer is not implemented.

## Third UI iteration
SEL 1/3 shows every key in two fixed columns (01–08 and 09–16). SEQ, EDIT and LFO identify the selected pattern or song and page in the standard bottom breadcrumb. The K1 ring is OFF → ON → explicit 1–127 → OFF; clockwise increases velocity and acceleration never skips OFF/ON. The ON encoding is unchanged and still triggers velocity 100. No storage changes.

## Fourth UI iteration
All SEL page titles share the same centered top position. LIVE PERFORMANCE shows the one-based current repetition counter at the right of the active pattern name, increments at each completed loop and resets when a different pattern starts (same pattern ID on another key continues the count). The displayed counter saturates at x999999+. LFO arrangement displays ten rows and SEQ-style inline knobs. SEQ hint line moved down five pixels. No changes to flash layout.

## Fifth UI iteration
Removed the duplicate selected-pattern name under the SEL 1/3 title, retaining every other element at its existing position. LFO (all four pages) and EDIT now use the same five-pixel-lowered instruction line as SEQ. REC is unchanged. No functional or storage changes.

## Starter collection
Sixteen original synthesized one-shots, generated deterministically by tools/gen_sequencer_starter.py. The factory collection is in the first 34 physical sample sectors (0x71000–0x92FFF), inside the existing loader write range; no additional app audio arrays. The rest of the 96-sector bank remains usable. Every install replaces the sample directory and starter audio; backup and restore user samples with Web Library. Fresh layout 12 seeds one normal editable USER 001 STARTER KIT with sample slots 1–16 on layer A, layer B off and shared hi-hat choke. Slots 2–8 are empty. This is not a hardware-tested installer release.

## Song playback follow
LFO 1/4 highlights the actual playing arrangement entry in cyan and scrolls it into view. Randomized playback highlights the source entry chosen by the scheduler, even when duplicate patterns occur. During count-in no arrangement row is highlighted; COUNT-IN is shown instead. The edit cursor is preserved and returns on stop. No storage or timing changes.

## 32-step patterns
EDIT length 1–32 (new patterns still 16); SELECT traverses both 16-column pages in either direction, with 1/2 and 2/2 breadcrumbs. Shortening hides but preserves hits; extending restores them. A 16-step or shorter pattern retains the existing one-page editor. Live progress bar scales to 32 steps. Scheduler and MIDI capture use the expanded grid. Adaptive pattern codec selects the smallest sparse/bitmap format and is used by duplicate, tested natively and in WASM. Permanent object store remains pending; no flash writes to the reserved song area.

## Hardware-test candidate
Patterns, songs and LIVE configuration now use the indexed 96 KiB NOR object
store. Pattern IDs and arrangement rows are 16-bit. Sixteen decoded cache
entries are a working set, not a catalog limit. Unsaved dirty patterns cannot
be evicted; save to free cache entries. Save songs before switching away or
when the 128-operation edit journal fills. Playback resolves the next row
and pattern in foreground, not in the audio callback. Physical writes are
enabled only in the explicitly gated hardware-test build.
Every install replaces the entire object partition and sample directory.
Pattern/song/LIVE Web Library backup is not yet available. Use disposable
test data. Power-cycle, rather than reflash, to test persistence.

## LIVE banks

PRESET selects banks 01–16 on SEL and in LIVE PERFORMANCE. Each bank has 16 independent pattern and MIDI note/channel assignments. SAVE while stopped stores the selected bank and shared BPM, LEVEL, DJ FILTER and TRANSPOSE. An unsaved mapping must be saved before switching banks; a change to shared controls does not block switching. Bank 01 is selected on boot. Selecting a bank never starts or stops a pattern; the already playing and queued patterns retain their stable IDs. The next key or MIDI note launches from the newly selected bank at the next boundary. Empty banks are selectable and do not stop playback. The incoming bank is predecoded in foreground; the cache holds 18 patterns so two outgoing IDs can remain pinned. Launch input is gated during the short synchronous bank preload. Physical latency must be measured on hardware. Storage costs 92 bytes per bank plus one shared 92-byte control record (1,564 bytes for all 16). Each save is two separate verified records, not a single atomic transaction; a power cut between records can retain old global settings with a new bank map.

The hardware audit requires at least 8 KiB free in the memory pool. To accommodate the 18-entry cache, decoded hit RAM now uses three bytes (velocity, timing, and a shared pitch/layer byte) rather than four, saving 9,216 bytes across all 18 cache entries. Pitch, timing, velocity and layer ranges, and the serialized NOR format, are unchanged. This relies on a compile-time size assertion and the existing codec and playback regression tests.

## EDIT 2/2 — Pattern browser

SELECT switches between existing EDIT 1/2 and the new browser. Sixteen saved patterns are displayed in two columns of eight; names are case-insensitive alphabetical with ID tie-break, or numeric ID order. ALGORITHM selects ID, A-Z (all alphabetical), letters A-Z, 0-9, #, skipping empty character categories under current length/pad filters. PRESET moves one entry; K1 jumps 16 entries; K2 jumps first/last; K3 selects ALL or exact length 1-32; K4 selects ALL or exact distinct active pad count 0-16, ignoring retained hits beyond current length. Filters combine and are remembered until reboot. OCT+ selects and returns to SEQ, PLAY auditions with the current kit and record disarmed (stops a playing transport on first press), OCT- requests deletion with confirm/cancel; deletion is blocked during transport or if referenced by any saved song/LIVE bank or current unsaved configuration. Saved patterns only appear; unsaved edits to a saved pattern are reflected. On deletion retain filter and next row or preceding final row. No pattern storage format changes, kit association, or full in-RAM catalog. Only one 16-entry ordered window is held; physical scan latency needs hardware testing.

## External MIDI synchronization and sequenced MIDI output

GLO 9/10 SYNC: CLOCK IN INT/USB/TRS/BT1/BT2; CLOCK OUT OFF/USB; TRANSPORT RX and TX independent ON/OFF. External clock has priority over pattern/song/row/LIVE BPM. Playback uses six F8 pulses per sixteenth, interpolates timing offsets within a pulse, and never advances across a missing clock edge. Local PLAY or first LIVE launch waits for the next six-pulse boundary. With RX on, START restarts a selected pattern or active LIVE pattern; a song START restarts an already prepared (locally armed or playing, first pattern cached) song on the first F8; otherwise it prepares its kit and first pattern in foreground and joins the next step boundary; CONTINUE resumes a paused transport, STOP pauses until CONTINUE or local PLAY stops. If clock disappears for 500 ms or a selected BLE source disconnects, transport stops. Clock and transport TX are USB only, internal clock only, and no echo/THRU; F8 runs while stopped. For clock-only master operation (TX OFF), PLAY joins the next six-pulse boundary without inserting an extra clock or transport event. GLO 10/10 MIDI OUT: OFF/USB, global MIDI channel 1–16, LOCAL AUDIO ON/OFF for sequenced hits, NOTE GATE 5–200 ms. Sends one note per pattern hit using current kit pad note mapping, velocity and hit timing; synth-specific pitch/layer are not encoded. Retrigger sends note-off first; notes expire in real audio time and flush on stop/panic. Settings editable stopped, SAVE on either page stores one global record. Existing data format and Bluetooth pairing roles unchanged. Physical timing, host routing and USB saturation must be tested.
## Complete Web Library

The matching library reads, validates and restores saved pattern/song/LIVE/MIDI objects by stable ID. Song rows are streamed to an inactive chunk bank and published by the existing manifest commit. Whole-collection restores are not atomic. The backup contains kits, current performance and sample audio as well as sequence data. Device-specific pairings/preferences are excluded. Prior preview builds cannot export sequences. See the current user manual for instructions.
