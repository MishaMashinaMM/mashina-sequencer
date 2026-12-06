# MASHINA SEQUENCER — sampler-only development baseline

This independent FM1 firmware fork retains DRUM-SMP as its sole playable engine. The full 16-slot, 384 KiB sample bank, one track with 16 dual-layer pads and selectable MIDI RX (ANY or CH1–16), mixer, FX, MIDI routing and eight USER kits remain available. Samples are user-supplied; the factory kits are sample assignment templates.

The step sequencer and song arrangement are not implemented yet. See [sequencer storage design](docs/SEQUENCER-STORAGE-DESIGN.md).

## Development status

- Acoustic, X, LAB, IND, 808 and 909 synthesis are removed from active playback. Old synth model IDs are reserved and rejected by the unified kit interface.
- Embedded 909 PCM and classic DSP objects are no longer linked.
- DRUM-SMP bank geometry and the audio file format are unchanged.
- Legacy source/helpers and older documentation remain for cleanup; only the unified sampler path is the intended firmware interface.
- Storage compatibility marker 11 initializes a fresh kit/project/settings area on incompatible installs. Existing DRUMS kits/projects are incompatible. The old project banks and unused kit banks are now sample sectors; no factory library. The 96 KiB song region is reserved, not yet writable by sequencing code. The old sample prefix map is preserved; flashing can still erase audio, so export samples first.
- No installer or hardware release yet. Back up samples and kits before installing a future release.

Based on [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw), [JIANT](https://github.com/juanjiant-bit/JIANT), and [Felucca](https://github.com/hugelton/Felucca). See repository licensing and original source notices.
