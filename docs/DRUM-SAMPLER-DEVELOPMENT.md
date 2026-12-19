# MASHINA DRUM SAMPLER — experimental branch

This branch starts from the hardware-tested MASHINA SEQUENCER v1.0 main at 8e7e5211583f97daeba2f8a7ffbe0a856bde5532. It must not deploy to main or the existing SEQUENCER website. Do not install this checkpoint: the installer, Web Library, emulator and portable bank/kit formats must be adapted and validated first.

## Stage 1: remove sequence transport and measure

Remove runtime pattern/song/LIVE launch and their cache, record store, SysEx commands, synchronization and MIDI OUT pages from the hardware application. Direct pad input, BT/TRS/USB MIDI receive, source-scoped panic, A/B layer sound processing, existing FX and EQ, USER kit storage, and USB sample loading remain. Preserve the storage and dual-core guard logic.

The former 24 pattern/song sectors at 0x59000..0x70FFF join the sample bank after the original 96 logical sectors; total 120 sectors, 491008 usable PCM bytes with the current 512-byte SMP3 header. Sample writes are authorized only in the sample transaction, and sequence write mode is denied. App boundary unchanged for initial measurement. Layout compatibility marker bumped to 13 (clean install). No installer is produced.

64 configurable MIDI CC macro rows, channel-specific, existing 7-byte row format for now; current-performance storage grows by 224 bytes, still inside its reserved A/B geometry. SAMPLE selector is now learnable, with the present sample-slot range. Existing sequencer backup is not a compatible performance record for this checkpoint.

## Subsequent stages

- Measure and shrink app partition only after the production-size link and RAM report; do not consume app/config or protected flash.
- Define the sampler-specific portable bank and kit encoding for 32 sample slots and 32 independent pads with A/B layers. Preserve sample format validation and consider the Q19.13 cursor limit when expanding beyond 128 sectors.
- Route two controllers simultaneously by independent MIDI channel/note mappings; map both 16-pad banks, make the local keyboard bank selectable. Retain choke groups and source-scoped panic; simultaneous voices are a separate measured limit.
- Extend macro addressing to all 32 pads/layers; 64 configurable macros total. Add sample selection, remote kit recall, pad selection, mute/solo and a fixed common CC map without collisions.
- Update Web Library, USB .SMP handling, starter kit, emulator, manuals and installer after layout/protocol tests pass. Test both cores at 320 MHz, two BLE controllers, external CCs and repeated storage transactions. Only then package a separate firmware/repo.

## Stage 2: two groups and 32-slot bank

SMP4: 1024-byte header and 490496 PCM bytes, 32 descriptors. UDK8 kit: two UDG1 groups, each containing 16 independently mapped A/B pads, in the existing 1164-byte USER record; eight USER kits remain. Firmware defaults to separate group receive channels 1 and 2; group MIX/tuning/sends and macro addresses are separate. Both groups are validated before recalling a kit. Current performance format and layout compatibility bumped; old banks and kits cannot be loaded directly. SEL switches groups, REC opens macros. Web bank codec updated; full web UI, emulator, sample browser and pad overview still pending. No installable package yet.

## Stage 3: panel navigation

SEQ lists the 32 shared samples, six at a time. SELECT or PRESET selects a slot; PLAY starts/stops a dry audition using the normal voice budget, independent of pad mapping. Size, rate, duration, enabled layer uses in the current kit and total PCM use are displayed. LFO opens the 4×4 current group pad overview and toggles groups on repeat press; ALGORITHM switches the displayed layer, PRESET selects a pad. Active pads briefly highlight. SEL switches groups globally, retaining pad/layer selection and the current page. REC opens CC macros. No panel hardware verification yet.

## Stage 4: adaptive 60-voice pool

Adopted the successful 28/32/48/60-voice matrix from the polyphony probe (run 50492720359). The sampler defaults to an adaptive maximum of 60 layer voices and 4 independent fade slots, starts at 16, retains one-core/ECO limits and weighted FX accounting. On the 60-voice build, native admission tests reached 60 dry / 48 distortion / 40 distortion + three sends. Native split parity, high fade slots, source-scoped release, simulated core failure and coherent peak master-gain safety passed. No kit, sample or layout changes. Host tests do not establish a physical real-time voice count.
