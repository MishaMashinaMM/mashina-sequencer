# MASHINA DRUMS library wire protocol v5

Preview protocol, shared by the dedicated library client and emulator. Physical validation and public installer pending.

Frame: `F0 7D 46 4C 6E <payload> F7`. All payload bytes 7-bit. Every reply begins `op, status`. One active session, token 14-bit, expires after 15 seconds without activity or USB reset. New READ/PREPARE cancels old session. All u14 values little-endian 7-bit groups; CRC32 values in five 7-bit groups (high group <=15). Binary chunks use MSB-mask plus seven low bytes. Maximum 112 raw bytes per chunk.

Object kinds: 0 complete current runtime (id 0, 5020 bytes), 1 kit (id 0–63, 1184 bytes), 2 project section (id 0–31, 380 bytes; project = id/4, section = id%4, A–D). Empty records are entirely zero bytes. Corruption is an error, never an empty record.

| Operation | Request after op | Successful reply after op/status |
|---|---|---|
| 0 CAP | — | DR, version, USER count, LIBRARY count, project count, sections, chunk limit, storage ready, kit size u14, current size u14, project size u14 |
| 1 READ | kind,id | token u14,size u14,CRC32 |
| 2 GET | token u14,offset u14,count | token u14,offset u14,count,packed bytes |
| 3 PREPARE | kind,id,allow referenced replacement,expected CRC32,new CRC32 | token u14,size u14 |
| 4 PUT | token u14,offset u14,count,packed bytes | token u14,next offset u14 |
| 5 COMMIT | token u14,0x59 | verified CRC32 |
| 6 ABORT | token u14 | — |

Statuses: 0 OK, 1 invalid, 2 I/O, 3 empty target, 4 referenced, 5 foreign, 6 locked/busy, 7 stale, 8 session invalid, 9 checksum/incomplete.

Writes require a verified original record, explicit prepare and commit; upload in strictly consecutive chunks. Commit rechecks target CRC before changing it, validates record and project references, then reads back exact bytes. A failed commit consumes the session. Never blindly retry. Device-side flash writes require silence and initialized layout. Current runtime restore is RAM only; SAVE persists the complete current performance separately. Performance includes load mode and global EQ; Bluetooth pairings and unrelated system settings are not exposed. The browser must independently read back and verify every write.

Current format: four consecutive 1164-byte UDK2–UDK7 kits followed individually by 32-byte track settings, then eight bytes of performance-global metadata and additional macro/FX data (see protocol 5 below). Project format: used byte, four zero-based kit references, three reserved zero bytes, 16-byte name, four 32-byte track settings. Track settings: RX, level, delay, signed pan/transpose/fine, four FX bytes, sixteen pad levels, six reserved zero bytes.

No whole-backup atomicity: a sequence of verified record operations is not one flash transaction. A future restore UI must preflight all records/references and report precisely what committed if interrupted.

Current metadata byte 26 carries the associated kit reference (0 unassigned, 1–64 corresponding to slot 0–63); project track metadata keeps this byte zero because the four references are explicit in the project header. Current kits remain complete snapshots, including unsaved edits.

Protocol 5 supersedes version 4: current record 5020 bytes; project record 380 bytes; kit record 1184 bytes unchanged. Appended 228 bytes consist of count, 32 seven-byte macro rows and three zero bytes.

UDK4 retains the existing 72-byte pad stride and 1164-byte kit size. The high seven bits of each layer's enable byte encode velocity-to-sound depth (0–127); bit 2 of layer A's velocity curve byte encodes pad retrigger (0 overlap, 1 restart). Earlier UDK1–3 kits default to zero depth and overlap; kits without these new settings retain their earlier canonical encoding.

UDK5 extends UDK4 without increasing kit size. Each 35-byte layer encodes 20 LFO bits: destination (3), waveform/mode (4), rate index (6), depth (7). These occupy model bits 5–7, kind bits 4–7, curve bits 3–7, and bit 7 of level, delay, velocity min/max and the four FX bytes. Older UDK1–4 decode with LFO depth zero. LFO rate is 0.1–4 Hz in 0.1 Hz increments, then 4.5–16 Hz in 0.5 Hz increments. Classic-engine pitch is sampled at onset; other LFO destinations modulate during rendering. No change to slot geometry or project size.

UDK6 adds three independent layer bank membership bits without changing the kit stride. When any layer has bank settings, every layer encodes signed pitch as pitch+24 in bits 0–5 of byte 5, MODE and BANK A in bits 6–7, and BANK B in bit 7 of byte 11 (patch byte 1, previously constrained to 0–127). UDK1–5 remain readable with bank membership disabled. Global live PLAY/bank selection is volatile, not part of the saved kit or project.

UDK7 retains the 72-byte pad stride and 1164-byte kit size with a 280-bit layer encoding. It stores HUMANIZE on/target/depth (10 bits) and both hit gain percentages (7 bits each), in addition to all previous controls. Pan/pitch and ordered velocity range are jointly encoded; the remaining patch and parameter fields use their bounded bit widths. The final bit of layer A is retrigger, layer B final bit is zero. Earlier formats initialize HUMANIZE OFF, depth 25%, target ALL and both hit gains 100%. UDK7 is used only when at least one new control differs from its default. Runtime alternation phase is not persisted; kit/project recall resets to hit 1.

A populated project section may reference one to four kits: header bytes 1–4 are zero-based slot IDs 0–63, or 255 for an unassigned track. At least one valid reference is required. Omitted tracks recall silent and editable; legacy four-reference sections are unchanged. No record size or bank layout change.

DRUM-X sound selection now exposes eight distinct instruments. Legacy kind IDs 8–11 remain valid on the wire and in storage; they display and render as KICK, SNARE, O-HAT and TOM respectively. All patch and performance parameters and the original stored IDs are retained on round-trip, so existing project kit comparisons remain byte-exact. No protocol or record format change.
