# MASHINA DRUMS storage compatibility

**Compatibility determines preservation, not the presence of existing data.**

- First installation from stock, Jiant, MASHINA or any other incompatible firmware: clean initialization. No migration.
- MASHINA DRUMS updates with the same persistent-data ABI: retain USER/LIBRARY kits, project sections, current kit and compatible global settings, including Bluetooth pairings.
- Incompatible MASHINA DRUMS updates: initialize the new layout from scratch. Web Library backups are the independent way to retain portable content.

A CRC-valid matching UDM1 marker in either D6000/D7000 sector is the authoritative compatibility check. The compatibility version must be changed when persistent semantics/ABI become incompatible, even if sizes remain unchanged. Without a matching marker the firmware resets only its exact owned sectors, including current-kit and settings A/B. Recognizable legacy or prototype records do not override the compatibility check. Loss of both markers also triggers clean initialization; one valid matching marker protects existing data.

The commit markers are written only after all resets have verified. Read errors abort before erase; interrupted initialization can restart. This does not erase firmware, OTA staging, loader, calibration or unowned reserved areas. Ordinary writes retain A/B transactional protection and fail closed on corrupt records.

Factory content remains a separate development task. No physical installer is published until emulator and hardware verification are complete.

Compatibility version 2 adds UDK3 pad metadata (MIDI channel 0=OMNI, 1–16; choke group 0=OFF, 1–7). It retains the existing 1164-byte kit wire and 1184-byte slot record geometry. Older portable UDK1/UDK2 kits are accepted with OMNI/OFF defaults; no implicit flash migration. The previous preview layout marker (version 1) triggers clean initialization. Protocol capability version 2 identifies UDK3 support.

Compatibility version 3 reserves CC000–CFFFF for redundant complete-current-performance snapshots (two 8 KiB banks). The 32 USER / 32 LIBRARY kit slots and portable kit format are unchanged. The old DA000–DBFFF current-kit sectors are retired but remain owned and cleared on incompatible installation. Project format remains unchanged in this intermediate build.

Compatibility version 4 adds 152-byte section records (four kit references and four independent track settings). Projects 1–4 use the existing D8000/D9000 pair; projects 5–8 use D0000/D1000. Protocol version 3 supports complete four-track current-performance snapshots (4792 bytes) and the new project records. The kit limit and wire format remain unchanged.

Compatibility version 5 (protocol 4) persists the current track-to-kit associations in current-performance metadata. Current-performance snapshots retain all four edited kits, independent of the referenced library records. Project capture rejects unassigned or edited kits rather than silently discarding edits; save those kits explicitly first.

Compatibility version 6 (protocol 5): 32 seven-byte CC macros plus count/padding appended to each project section (380 bytes) and current performance (5020 bytes). Four eight-section A/B banks occupy D8000/D9000, D0000/D1000, D2000/D3000 and D4000/D5000. The formerly reserved D2000–D5FFF region becomes project-owned. Kit count, format, record stride and addresses are unchanged. Incompatible preview data initializes cleanly; no physical installer is produced.

UDK4/UDK5 add retrigger, V>S and layer LFO using spare bits in the same kit record. Earlier kit encodings remain accepted with zero new modulation settings. No incompatible geometry change for existing DRUMS preview data.

UDK6 adds layer bank membership while retaining the exact existing wire and flash geometry; older encodings remain readable. Runtime bank mode starts neutral/off after boot.

UDK7 adds HUMANIZE and ALTERNATE in the same portable kit size and flash geometry. Existing UDK1–6 kits decode with neutral new settings. Humanize and alternate settings persist, but the alternating hit counter resets on kit/project recall.

Project sections now support one to four assigned kits without changing record sizes or bank layout. Reference byte 255 denotes an omitted track; on recall it is silent and unassigned. Existing four-track records remain valid. Assigned edited kits still require explicit kit saving. Zero-reference sections are rejected.

Compatibility version 7: 16 USER / 16 LIBRARY slots, 11 redundant kit banks from A0000 through B5FFF. The released B6000–CBFFF region is preserved by clean initialization. Existing 32+32 device backups must be exported before flashing; the geometry is incompatible and old project slot references cannot be automatically reused. All 32 project sections and current-performance record sizes/addresses remain unchanged. Sample-bank physical writes remain disabled; do not publish an installer until browser and storage validation are complete.

## MASHINA SEQUENCER fork: compatibility version 8

DRUM-AC is retired. Existing numeric engine IDs and kit record sizes are preserved; records using retired model 19 (UDK7 index 2) and its macro target are rejected. Fresh initialization is restricted to the existing owned kit/project/current/settings sectors; DRUM-SMP and its 56-sector bank retain the original physical layout. Back up the DRUMS kits, projects and sample collection before installing a future SEQUENCER build.
