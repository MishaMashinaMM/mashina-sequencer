# Sequencer storage design (proposal, not implemented)

## Baseline
Sampler-only target measurement: 298672 bytes in a 510608-byte application slot; 211936 bytes remaining. Main RAM free 21204 bytes, pool free 25824 bytes. Existing sample bank: 56 physical sectors, 224 KiB, 16 slots (228864 PCM bytes). Do not change that bank.

## Proposed dedicated data region
Reserve 160 KiB (40 4-KiB sectors) by moving the encrypted application boundary from 0x81000 to 0x59000. Reduce the application slot from 0x7CA90 to 0x54A90 (346768 bytes). Current application then has 48096 bytes free for sequencer executable code and growth. Proposed executable budget: 20–32 KiB, with 15–27 KiB remaining margin. Not an implemented partition change: validate the encryption boundary, JLFS image, loader sector ownership, update preservation, and power-cut behavior before use.

## Pattern
16 steps, one sampler track, 16 pads (each triggers its existing A/B layer logic). A 16-bit step mask per pad = 32 bytes per pattern; provisional 8-byte record header = 40 bytes. 600 basic patterns cost 24000 bytes (23.4375 KiB). Optional per-pad velocity adds 16 bytes, total 56 bytes/pattern (32.8125 KiB for 600). Dense per-hit 7-bit velocity with zero as off: 256 bytes + header = 264 bytes/pattern (154.6875 KiB for 600). Sparse velocity overrides can retain compact patterns.

MIDI RX is ANY/1–16, independently configured for the single sampler track. Internal step triggers address pads directly; external MIDI output routing is a separate future sequencer design issue.

## Song
Variable-length name/header + ordered list of 16-bit stable pattern IDs and 16-bit repeat counts (4 bytes/entry). A pattern is stored once and referenced wherever needed, inspired by the Q-80 motif mechanism. No fixed number of songs or arrangement steps: actual maximum is finite and constrained by available space. Edit an existing pattern to change all references; clone to edit independently. Prevent deletion of referenced patterns or require explicit replacement.

## Persistence
Use a shared, sector-aware variable-length record store with CRC, commit markers, reclaim/compaction, and reserved spare sectors. Reserve provisionally 16 KiB for metadata/GC; actual worst-case overhead requires implementation and tests. Keep active/next pattern in RAM, stream arrangements from flash; avoid loading all patterns into RAM. Do not erase/program flash during audio playback without a validated non-blocking or stopped-transport write path.

For 160 KiB shared storage with a 16 KiB provisional reserve, 600 basic 40-byte patterns leave 123456 bytes (120.56 KiB) for song data and optional parameters: 30864 four-byte references before song headers. 600 patterns with per-pad velocity leave 113856 bytes (111.19 KiB). No sequencing code or storage-sector writes yet.
