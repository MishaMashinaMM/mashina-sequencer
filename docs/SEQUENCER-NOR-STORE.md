# Sequencer NOR store — transaction foundation

This change does not yet enable writes on the FM1. The HAL range remains
write-disabled, and the existing eight-pattern/four-song preview continues
to operate in RAM. Do not flash a device on the basis of this test alone.

The generic foreground store implements 24 × 4096-byte sectors, a four-sector
normal-allocation reserve, nonzero 32-bit keys, monotonically increasing
32-bit generations, CRC-32, readback, and a separately programmed commit byte.
A zero-length record is a tombstone. It preserves the latest value/tombstone
when reclaiming a sector. A torn tail is never appended to; after any failed
mutation the caller must remount. GC copies and verifies live records before
erasing the victim. Duplicate generations are identical and may be resolved
by address. No decoded pattern or arrangement catalog resides in this core.

A 98-byte pattern payload occupies 116 bytes including the record envelope
and alignment. A 505-pattern example uses at least 58,580 bytes, plus sector
tail fragmentation. The earlier 8,107-song-entry estimate excluded this
envelope; the final capacity must be measured with actual song manifests,
chunks, and reclaim behaviour. The separate object layer now implements stable 16-bit pattern, song and LIVE IDs, four-byte song rows, and copy-on-write chunked songs (256 entries per chunk). A manifest publishes the active chunk bank only after every chunk commits. Orphan cleanup is explicit, and referenced pattern deletion is blocked. The compact runtime directory and playback caches are still pending.

Native tests run with small exhaustive byte-level fault injection and with
production geometry (sampled cuts, boundary cuts, and capacity check).
The store is intentionally not linked into the audio runtime yet. Foreground
catalog access, active/next pattern caching, safe HAL integration, installer initialization and target timing remain
separate integration work. In particular, GC scans are not suitable for an
audio callback and NOR erase/program may stall XIP; no write while playing.

Limitations: the model covers interrupted NOR writes and sector erases, not
arbitrary post-commit bit rot. CRC-invalid tails are quarantined from further
append. No multi-record transaction is promised by this single-record API.

Tombstones may use reserved sectors down to one erased sector so deletion can begin even at normal allocation capacity. Multi-chunk song replacement temporarily needs room for both versions; a failed replacement never changes the published manifest. Tombstones are retained conservatively; efficient orphan/tombstone reclamation and near-full replacement behavior require further tests before enabling device writes.

## Compact directory

An optional sorted directory stores one 16-bit, four-byte-aligned NOR offset per distinct key (including tombstones), without a separate key or generation array. With production geometry the worst-case allocation is 4,896 offsets, or 9,792 bytes. It is rebuilt from CRC-validated committed records at mount. Lookup is binary search through headers, and key-order enumeration skips deleted entries. GC repoints the directory to each verified relocated record before erasing its old sector. The linear implementation remains a test oracle. Native fault/capacity tests run against both modes; object tests use the indexed mode. Directory calls are foreground-only; this is not authorization to scan flash in audio IRQ.

## First persistent panel integration

Emulator SAVE on SEQ/EDIT commits the selected named pattern; SAVE on LFO commits the selected song; SAVE on idle LIVE commits its map/settings. Existing preview arrays are restored from their stable IDs after boot. SAVE is queued through the existing panic/quiet foreground storage service, never from the audio callback; DELETE also uses the store and checks references. The current eight/four/24 workspace limits are still present and deliberately **not** final capacity limits. This step validates the panel-to-NOR integration and restart semantics before replacing the runtime working set. Physical NOR writes remain denied by the hardware and upper-layer gates. This is not an installer.

## Streamed song working copy

The song editor abstraction uses a flash manifest plus a 128-operation RAM journal. Insert, delete, replace, move, clear and duplicate work by mapping row positions back to the immutable base; SAVE streams the result through the existing atomic chunk writer. Adjacent knob edits coalesce. The 128-operation limit applies only to unsaved edits, not song length; when full the caller must SAVE before continuing. It is covered by randomized native tests against an independent row model and will replace the preview's fixed 24-row array.

## Dynamic pattern working set

Stable 16-bit IDs replace pattern array indices in the panel, arrangements and LIVE map. Sixteen decoded cache entries (seven in main RAM, nine in the pool) retain dirty drafts and pin selected/playing/upcoming patterns. The persistent index moves to main RAM. Pattern browsing merges stored IDs with cached drafts and creates one new draft beyond the last ID. Song and pattern playback use only published decoded cache entries; the foreground prefetches the next ID. Missing prefetch stops transport rather than decoding in the audio callback. LIVE arms only after all assigned patterns have been decoded. This removes the eight-pattern total limit; the temporary four-song/24-row UI remains until the streamed editor integration. Physical writes remain disabled pending the full audit.

## Dynamic song transport

The panel now uses the streamed working copy rather than four fixed song slots and 24-row arrays. Song IDs and arrangement positions are 16-bit. Structural edits use the journal; the user saves before switching a dirty song or when the journal fills. During song playback the arrangement is frozen. The audio callback advances logical row/repeat/count-in state and requests the next row; foreground resolves it and preloads its decoded pattern. No row I/O, pattern decode or NOR mutation occurs in audio callbacks. Random choices use bounded rejection and a precomputed distinct-pattern fallback rather than scanning the song in audio IRQ. An unavailable next row/pattern stops transport with a prefetch diagnostic. Target writes are still disabled.
