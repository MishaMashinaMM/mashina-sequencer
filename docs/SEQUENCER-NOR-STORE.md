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
chunks, and reclaim behaviour. Song chunk transactions and stable object
directory semantics are not implemented here.

Native tests run with small exhaustive byte-level fault injection and with
production geometry (sampled cuts, boundary cuts, and capacity check).
The store is intentionally not linked into the audio runtime yet. Foreground
catalog access, active/next pattern caching, atomic song manifest publication,
safe HAL integration, installer initialization and target timing remain
separate integration work. In particular, GC scans are not suitable for an
audio callback and NOR erase/program may stall XIP; no write while playing.

Limitations: the model covers interrupted NOR writes and sector erases, not
arbitrary post-commit bit rot. CRC-invalid tails are quarantined from further
append. No multi-record transaction is promised by this single-record API.
