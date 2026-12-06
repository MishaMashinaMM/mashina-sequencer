# Sequencer storage design (proposal, not implemented)

## Baseline
Sampler-only target measurement: 298672 bytes in a 510608-byte application slot; 211936 bytes remaining. Main RAM free 21204 bytes, pool free 25824 bytes. Existing sample bank: 56 physical sectors, 224 KiB, 16 slots (228864 PCM bytes). Do not change that bank.

## Proposed dedicated data region
Reserve 160 KiB (40 4-KiB sectors) by moving the encrypted application boundary from 0x81000 to 0x59000. Reduce the application slot from 0x7CA90 to 0x54A90 (346768 bytes). Current application then has 48096 bytes free for sequencer executable code and growth. Proposed executable budget: 20–32 KiB, with 15–27 KiB remaining margin. Not an implemented partition change: validate the encryption boundary, JLFS image, loader sector ownership, update preservation, and power-cut behavior before use.

## Pattern
16 steps. One pattern covers the current four tracks, sixteen pad lanes each; a hit triggers the selected pad's existing A/B logic. Store a 16-bit step mask per lane (128 bytes total), with an illustrative 8-byte record header (ID, format/flags, default velocity, CRC etc.; final header TBD). 600 records: 81600 bytes (79.69 KiB). Optional per-lane velocity adds 64 bytes/pattern (120000 bytes for 600 records including header). Optional per-hit velocity needs a sparse override stream or quantized encoding; no promise of 600 fully dense velocity-rich records. No preallocated pattern slots required.

## Song
Variable-length name/header + ordered list of 16-bit stable pattern IDs and 16-bit repeat counts (4 bytes/entry). A pattern is stored once and referenced wherever needed, inspired by the Q-80 motif mechanism. No fixed number of songs or arrangement steps: actual maximum is finite and constrained by available space. Edit an existing pattern to change all references; clone to edit independently. Prevent deletion of referenced patterns or require explicit replacement.

## Persistence
Use a shared, sector-aware variable-length record store with CRC, commit markers, reclaim/compaction, and reserved spare sectors. Reserve provisionally 16 KiB for metadata/GC; actual worst-case overhead requires implementation and tests. Keep active/next pattern in RAM, stream arrangements from flash; avoid loading all patterns into RAM. Do not erase/program flash during audio playback without a validated non-blocking or stopped-transport write path.

For 160 KiB shared storage, after 600 basic patterns and a 16 KiB reserve: 65856 bytes remain for song data and optional parameters; approximately 16464 four-byte references before song headers. With 600 patterns including per-lane velocity, 27456 bytes remain (6864 references before headers). No new sequencing code or storage-sector writes yet.
