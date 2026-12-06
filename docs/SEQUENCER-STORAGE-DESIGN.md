# Sequencer storage design (proposal, not implemented)

## Baseline and new partition
Prior single-track build: 298360 bytes in 510608-byte slot. New application slot: 346768 bytes (0x54A90). Encrypted application/config ends by 0x59000. 96 KiB song region 0x59000–0x70FFF (reserved, write-disabled); sample tail 0x71000–0x92FFF. Eight USER kits use 3 A/B banks at A0000–A5FFF; no library or legacy project sections. Reclaimed kit sectors A6000–B5FFF (64 KiB) and project sectors D0000–D5FFF/D8000–D9FFF (32 KiB), plus 64 KiB formerly encrypted, expand the bank to 96 sectors (384 KiB), 392704 PCM bytes. The old 56-sector prefix order is retained. Q19.13 playback covers the entire bank. New layout marker 11. Installer preservation requires physical validation and backups.

## Pattern
16 steps, one sampler track, 16 pads (each triggers its existing A/B layer logic). A 16-bit step mask per pad = 32 bytes per pattern; provisional 8-byte record header = 40 bytes. 600 basic patterns cost 24000 bytes (23.4375 KiB). Optional per-pad velocity adds 16 bytes, total 56 bytes/pattern (32.8125 KiB for 600). Dense per-hit 7-bit velocity with zero as off: 256 bytes + header = 264 bytes/pattern (154.6875 KiB for 600). Sparse velocity overrides can retain compact patterns.

MIDI RX is ANY/1–16, independently configured for the single sampler track. Internal step triggers address pads directly; external MIDI output routing is a separate future sequencer design issue.

## Song
Variable-length name/header + ordered list of 16-bit stable pattern IDs and 16-bit repeat counts (4 bytes/entry). A pattern is stored once and referenced wherever needed, inspired by the Q-80 motif mechanism. No fixed number of songs or arrangement steps: actual maximum is finite and constrained by available space. Edit an existing pattern to change all references; clone to edit independently. Prevent deletion of referenced patterns or require explicit replacement.

## Persistence
Use a shared, sector-aware variable-length record store with CRC, commit markers, reclaim/compaction, and reserved spare sectors. Reserve provisionally 16 KiB for metadata/GC; actual worst-case overhead requires implementation and tests. Keep active/next pattern in RAM, stream arrangements from flash; avoid loading all patterns into RAM. Do not erase/program flash during audio playback without a validated non-blocking or stopped-transport write path.

For 96 KiB shared storage with a provisional 16 KiB reserve, 600 basic patterns leave 57920 bytes (56.56 KiB) for songs and optional data, or 14480 four-byte arrangement references before song headers. With per-pad velocity, 48320 bytes (47.19 KiB) remain. No sequencing code or song-sector writes yet.
