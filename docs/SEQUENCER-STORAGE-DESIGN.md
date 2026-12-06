# Sequencer storage design (adaptive codec implemented; persistent store pending)

## Partition
Application slot 346768 B, encrypted application/config ends by 0x59000. Reserved pattern/song region 0x59000–0x70FFF (96 KiB, write-disabled). Sample bank remains 96 sectors / 392704 usable PCM bytes; loader-written tail first, layout 12. Eight USER kits unchanged.

## Adaptive pattern format v1
One sampler track, 16 pads, 1–32 active steps (default 16). The codec preserves all 512 potential hit positions, including hits hidden by shortening. Eight-byte portable header: SQ magic, version, length, name length, encoding, little-endian count; 1–16 ASCII name bytes. No C struct padding on disk. Stable object ID, CRC, commit and generation belong to the future outer store.

Choose the smaller of:
- Sparse: four bytes per active hit (9-bit position, 8-bit velocity including ON=128, 7-bit timing -50..50, 6-bit transpose -24..24, 2-bit layer). Distinct explicit velocity 100 is preserved.
- Bitmap: 16 pad masks of 16 or 32 bits (32 or 64 bytes), plus four bytes per customized hit. Default ON has velocity 100 at playback, zero timing/transpose, BOTH layers. 32-bit masks if length exceeds 16 or hidden hits occupy the second half.

With 10-character names, 20 customized hits encode to 98 bytes. 505 such patterns occupy 49490 bytes; 32430 bytes remain from the provisional 81920-byte usable budget, or 8107 four-byte song entries before outer object overhead. A dense 32-step default pattern is 82 bytes; dense 16-step default pattern 50 bytes. Sparse wins ties. Measured by the native codec tests, not a final store capacity claim.

MIDI RX ANY/1–16; internal hits address pads. External MIDI output is a separate future issue.

## Song and persistence
Variable-length song header/name and ordered references to stable 16-bit pattern IDs, repeat counts and optional BPM override. Target packed four-byte references (16-bit ID, 7-bit repeat, 9-bit tempo code); never copy patterns into songs. No count limit other than memory/addressability. Prevent referenced pattern deletion. Shared variable-length sector-aware store with CRC, commit markers and reclaim/compaction; provisionally 16 KiB reserved for GC/metadata. Active/next pattern decoded in RAM; stream arrangements. No writes to this region yet. Current eight RAM-only pattern slots are an emulator/runtime preview, not the final maximum. Real codec is exercised on pattern duplication and native tests; persistent IDs, storage allocation, song/live objects, and power-fail recovery remain to implement.
