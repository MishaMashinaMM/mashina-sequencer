# MASHINA SEQUENCER — User manual

A sample-based drum machine and MIDI sequencer for the M-VAVE FM1. One track, 16 pads, two sample layers per pad, 16 shared sample slots and eight USER kits. This guide describes v1.0; timing and peripheral compatibility can vary.

## 1. Getting started

**Before installing:** every firmware installation replaces all sample audio and erases patterns, songs, LIVE assignments and sequencer settings. Before every update, use Web Library > BACKUP > Read and save complete backup, then restore it after installing. User samples will NOT be kept by flashing. If coming from a firmware without sequence backup support, use disposable sequences and its matching backup tools.

For the first rhythm, load USER 01 STARTER KIT, press SEQ, select pad 1 with ALGORITHM, select step 1 with SELECT, and turn K1 from OFF to ON. Add hits on steps 5, 9 and 13; choose another pad and add hits. Press PLAY to hear the loop. Press PLAY again to stop. SAVE opens the name dialog; SELECT moves the character cursor, K1 changes the character, OCT+ confirms, OCT− cancels.

| Button | Purpose |
| --- | --- |
| ENV | Pad mapping, sample selection, layer mix, velocity and performance |
| FX / ARP | Effects / humanize, alternate and layer banks |
| SEQ | Step editor |
| EDIT | Pattern tools and browser |
| LFO | Song arrangement and settings |
| REC | Tap to arm recording; hold for settings |
| SEL | LIVE bank assignments; hold to enter performance |
| GLO | Mixer, system, Bluetooth, macros, SYNC, MIDI OUT and USB STORAGE |
| PLAY | Start/stop; hold to restart during playback |
| SAVE | Save the object associated with the current page |
| HOME | System settings |

GLO + OCT− is panic. Stop playback before structural edits, saving or changing synchronization settings.

## 2. Samples and kits

ENV has four pages (SELECT). PRESET selects one of 16 pads and ALGORITHM selects layer A/B. PAD MAP sets MIDI NOTE, PAD ON and SAMPLE; MIX sets LAYER ON, LEVEL, PAN and PITCH; VELOCITY sets minimum/maximum velocity, curve and timing offset; PERFORMANCE contains retrigger and choke controls. A kit maps pad numbers to sounds and MIDI notes. Patterns refer only to pad numbers, so the same rhythm can use different kits.

GLO MIXER sets MIDI RX (ANY or CH1–16), level, pan and DJ filter. GLO BLUETOOTH scans and connects up to two compatible Bluetooth MIDI controllers. ENV's note mapping and GLO MIDI RX determine which incoming notes play the pads.

To save/load a kit, leave the sequencer/LIVE pages (for example press ENV), then press SAVE. On USER, choose a slot with PRESET or K1, turn K4 to select SAVE or K2 to select LOAD, and press OCT+. Follow the naming/confirmation dialog. K3 selects ERASE. Keep the sample slots consistent when moving kits between devices.

## 3. Patterns, recording and browsing

SEQ: PRESET selects the pattern, ALGORITHM the pad, SELECT the step. K1 cycles OFF, ON (velocity 100), and explicit velocities 1–127. K2 sets timing offset (−50% to +50% of a step), K3 pitch (−24 to +24 semitones), K4 layer (BOTH/A/B). EDIT 1/2 K1 sets length 1–32. SELECT in SEQ moves through both halves of longer patterns. Shortening a pattern hides, but does not erase, its later hits.

EDIT 1/2: turn K2 to select DUPLICATE, K3 CLEAR or K4 DELETE, then OCT+; confirm where prompted. Save the pattern with SAVE. Tap REC to arm/disarm live capture; hold REC for quantize, fixed velocity (INPUT or 1–127), OVERDUB/REPLACE and layer. Play the FM1 keys or a mapped MIDI controller while the pattern runs. REPLACE clears hits when starting a new recording; confirm the prompt.

EDIT 2/2 is the saved-pattern browser. SELECT changes EDIT pages; PRESET scrolls one entry at a time through two columns of eight. ALGORITHM chooses ID (numerical order), A–Z (all alphabetically), individual letters, 0–9 or # (special characters). Empty character categories are skipped. K1 jumps ±16 entries; K2 jumps to first/last; K3 filters ALL or exact length 1–32; K4 filters ALL or exact number of distinct used pads 0–16. Filters combine: C / 16 / 2 shows 16-step C patterns with hits on exactly two pads. Hits beyond the current length do not count. PLAY auditions; OCT+ selects and returns to SEQ; OCT− requests deletion (OCT+ confirm, OCT− cancel). Referenced patterns cannot be deleted. Only saved patterns appear; save new ones first.

## 4. Songs

Press LFO and use SELECT to access four pages. PRESET browses existing songs only. SAVE opens the naming dialog: K2 selects OVERWRITE, SAVE AS NEW or NEW; SELECT moves the character cursor, K1 changes the character, OCT+ confirms, OCT− cancels. New objects use the lowest available ID. When switching songs or creating a NEW song with unsaved edits, choose SAVE, DISCARD or CANCEL with K2 and confirm with OCT+. SAVE writes the current song before continuing; DISCARD leaves its last saved version intact; CANCEL keeps editing. OCT− also cancels.

| Page | K1 / K2 / K3 / K4 |
| --- | --- |
| 1/4 ARRANGE | Pattern / repeat / BPM (DEF uses song BPM) / move row |
| 2/4 SETTINGS | Default BPM / USER KIT / song repeat (including LOOP) / level |
| 3/4 TOOLS | Duplicate / clear / delete / — |
| 4/4 PERFORMANCE | Transpose / count-in repeats / count-in pattern / random |

On ARRANGE use ALGORITHM to choose a row, OCT+ to insert the current SEQ pattern, OCT− to remove a row with confirmation. Assign a saved USER kit in SETTINGS; save referenced patterns before saving the song. PLAY starts the arrangement; the cyan row follows actual playback, including random choices. Count-in plays the chosen count-in pattern before the arrangement. Under external clock, per-row and song BPM overrides do not change playback tempo.

### Song-specific sound settings

SAVE on LFO stores the song's arrangement and settings **together with its current sound configuration**: global EQ and its on/off state, FX parameters and sends, track/pad mixer, tuning, configured MIDI RX channel and CC88 override, and layer bank (off, neutral, A or B). OVERWRITE, SAVE AS NEW and NEW all capture these settings. Save the USER kit separately if its pad/layer sound definitions have changed; the song references the kit and does not duplicate it or its sample audio.

Selecting a saved song recalls its assigned kit and saved sound configuration. The first song start after power-on or pattern/LIVE playback also recalls them. Repeated PLAY of the same song retains live mixer/FX changes until another recall; save the song to make those changes permanent. Stop playback before switching songs. Older songs without a saved sound configuration leave the current sound settings unchanged until saved again. SYNC, MIDI OUT, Bluetooth, CPU/system settings, CC macros and shared LIVE controls (including DJ FILTER) remain global.

For example, assign USER 01 to two songs. Save the first with flat EQ and little delay; save the second with boosted bass and heavy delay. Switching between them with PRESET on LFO recalls each sound configuration even though both use the same kit and sample bank.

## 5. LIVE PERFORMANCE

Press SEL. SELECT chooses PATTERNS, SETTINGS or MIDI MAP. PRESET chooses Bank 01–16; ALGORITHM chooses one of 16 keys. PATTERNS K1 assigns a saved pattern, K2 moves assignments, OCT− clears the selected assignment. MIDI MAP K1 sets channel, K2 note (defaults CH16 notes 36–51); duplicate channel/note pairs are rejected. SETTINGS K1–K4 are BPM, LEVEL, DJ FILTER, TRANSPOSE, shared across all banks. SAVE while stopped stores the current bank and global controls. Save modified assignments before switching banks.

Hold SEL to arm LIVE. Press a white key or send its mapped MIDI note to start/queue a pattern. The current pattern finishes before the queued pattern starts. PRESET changes banks without replacing the current or queued pattern. On stage, use one controller on the normal drum RX channel and another on the LIVE launch channel; nonmatching notes can still play samples. SEL stops at the pattern end (immediately if waiting or paused). With external clock, BPM follows the master. An armed LIVE bank without a playing pattern still needs a key or MIDI launch; external START alone does not choose one.

## 6. MIDI Clock and MIDI output

Three different jobs: **clock** keeps devices on the same rhythmic grid; **transport** controls Start/Stop/Continue; **notes** tell another instrument what to play. These are independent. A controller that sends only notes/CCs does not provide clock synchronization.

Press GLO, turn SELECT to 9/11 SYNC (continue past CC MACROS). Stop transport before changing settings.

| Knob | Setting | Meaning |
| --- | --- | --- |
| K1 | CLOCK IN: INT / USB / TRS / BT1 / BT2 | Internal clock or one selected external source (BT1/BT2 are the paired slots). |
| K2 | CLOCK OUT: OFF / USB | Send continuous 24-PPQN clock through USB when INT is selected, including while stopped. Inactive when following external clock; no clock forwarding. |
| K3 | TRANSPORT RX: OFF / ON | Follow Start, Stop and Continue from the selected external source when ON; otherwise local playback is independent. |
| K4 | TRANSPORT TX: OFF / ON | Send Start/Stop on USB in INT mode. Hold PLAY while running to send a fresh Start. Works independently of note output. |

External clock overrides all local BPMs. Local PLAY or the first LIVE launch waits for the next six-clock step boundary. With RX ON, external START begins/restarts the selected pattern; STOP pauses it, CONTINUE resumes on the next pulse. Local PLAY stops the paused transport. A locally prepared song can start on the first pulse; for a song not prepared in advance, kit/pattern loading may defer entry to the next step boundary. For exact song starts, select the song in LFO, press PLAY to prepare it, then start the master. If clock disappears for about half a second, or the selected Bluetooth link disconnects, playback stops. After reconnecting, start again.

GLO 10/11 MIDI OUT:

| Knob | Setting | Meaning |
| --- | --- | --- |
| K1 | OUTPUT: OFF / USB | Send sequenced pad hits as MIDI notes, independently of CLOCK OUT. |
| K2 | CHANNEL: 1–16 | Output channel for all sequenced notes. |
| K3 | LOCAL AUDIO: OFF / ON | Disable/enable internal samples for sequenced hits (manual pad playing is separate). |
| K4 | NOTE GATE: 5–200 ms | Duration until note-off; shorter for drum triggers, longer for synth notes. |

Output uses the active kit's MIDI NOTE for each pad, the hit velocity (ON = 100) and its sequenced timing. One hit sends one note, even with two layers; per-hit synthesis pitch, layer selection and internal effects are not sent as separate MIDI data. A repeated note sends note-off before retrigger; stopping/panic clears outgoing notes. MIDI OUT does not echo incoming keyboard/controller notes. SAVE on either SYNC or MIDI OUT stores both global pages; not per song or kit. Defaults: INT, CLOCK OUT OFF, RX ON, TX OFF, OUTPUT OFF, CH10, LOCAL AUDIO ON, GATE 20ms.

### Example A — FM1 follows a computer (DAW)

Connect FM1 to a computer by USB data cable. In your DAW, enable MIDI clock and transport output to the FM1 port (not merely a MIDI note track). Set CLOCK IN USB, CLOCK OUT OFF, RX ON, TX OFF. Choose a pattern on SEQ, or prepare a saved song in LFO. Start the DAW at 120 BPM: FM1 follows its tempo and starts. Stop pauses FM1; Continue resumes where supported. Audio still needs its own audio connection/routing.

For independent live launches, set RX OFF, start the DAW clock, and launch patterns with PLAY or SEL white keys. Both stay on the same rhythmic grid without sharing Start/Stop. You can also use a DAW MIDI track to send mapped launch notes to SEL.

### Example B — Two FM1s with one master

Connect both FM1s to a computer or a compatible USB MIDI host/router; they are USB devices, so a direct USB cable between them is not sufficient. Route master MIDI output to follower input in the host, with no return route. On FM1 A set INT, CLOCK OUT USB, TX ON. On FM1 B set CLOCK IN USB, RX ON, CLOCK OUT OFF, TX OFF. Prepare a pattern on each. PLAY on A starts both at its tempo. They can play different kits and pattern lengths. For independent launching, set TX OFF on A and RX OFF on B. B can also follow any external hardware master providing the same clock.

### Example C — Hardware sequencer or drum machine as master

Connect its MIDI OUT to FM1 TRS MIDI IN with the appropriate TRS MIDI wiring/adapter. Enable clock output on the external device; set CLOCK IN TRS, RX ON if you want its transport, or OFF for independent launches. If the hardware sequencer has compatible USB host routing, USB input is another option. The FM1 TRS port is input-only in this firmware.

### Example D — Play an external keyboard, synth or drum machine

Connect FM1 USB to a computer/USB MIDI host and route its MIDI notes to your external instrument (USB or the host's DIN/TRS output). Set MIDI OUT OUTPUT USB, CHANNEL to the receiving instrument's MIDI channel, LOCAL AUDIO OFF to use only the external sound or ON to layer it with the FM1 samples. Set ENV > PAD MAP MIDI NOTE to the receiving drum note or desired keyboard pitch (e.g. 36 for kick, 38 for snare, or 60/64/67 for synth notes). Set NOTE GATE 20ms for drum triggers or 100ms for a longer synth note. Press PLAY. The clock can remain INT, or the FM1 can follow an external clock while transmitting notes. Turn off MIDI echo/Thru back to FM1 to avoid feedback.

### Example E — Keyboard or pad controller (JP-1 / SMC-PAD)

Connect a keyboard's MIDI OUT to FM1 TRS IN, or pair a compatible Bluetooth controller under GLO BLUETOOTH; USB MIDI controllers need a host. Match GLO MIDI RX and ENV pad notes. Record hits with REC, or set controller pads to the SEL MIDI MAP (CH16 notes 36–51 by default) to launch patterns. You can simultaneously receive clock from a DAW over USB and play pads via Bluetooth/TRS. To follow a controller's internal clock, it must actually transmit MIDI Clock (F8) continuously; tap tempo/Note Repeat alone is not proof. If supported, choose its connected source under CLOCK IN (TRS/BT1/BT2 or USB via host). Two FM1s could follow that controller only if it sends the same clock to both over appropriate connections. Stock JP-1/SMC-PAD clock transmission on multiple outputs is not verified. No direct FM1-to-FM1 Bluetooth pairing or Bluetooth clock/note output is provided by this version.

### Troubleshooting

WAITING CLOCK: check the selected input, master clock enable, correct Bluetooth slot or TRS wiring, and host routing. Notes without playback mean that the controller may not be sending clock; use INT for manual operation. If both devices run at the same tempo but start at different times, use a shared START with RX ON and prepare songs first. Avoid two clock masters and feedback routes. If an external synth sustains unexpectedly, stop/panic and check its receive channel, sustain and host routing. Bluetooth/USB jitter and hardware timing require real-device testing.

## 7. Saving, Web Library and installation

Patterns and songs: SAVE on SEQ/EDIT 1/2 or LFO, name with SELECT and K1, confirm OCT+. LIVE and MIDI global settings: SAVE while stopped on SEL or either MIDI page. Kit saving is separate (SAVE from ENV). Save new patterns before referencing them in songs or LIVE; save dirty bank assignments before changing banks. Power-cycle to check persistence, not reflash.

Use Web Library inside the matching v1.0 installer (or the separate sequencer-starter-web-library download). Extract the archive, serve locally, and connect one FM1 with Chrome/Edge via USB.

### SAVE ALL / LOAD ALL

Leave the sequencer/LIVE pages (for example press ENV), press SAVE, and select TOOLS with SELECT. Choose SAVE ALL with K1 or LOAD ALL with K2, then confirm with OCT+. This stores or recalls the current performance: pad/layer settings, kit association, mixer, tuning, EQ, FX parameters/sends, CC macros, configured MIDI RX and CC88 override, and the active A/B layer-bank state. Older performance backups default to configured MIDI RX and layer bank off. These tools do not save or restore individual USER slots, patterns, songs, sample audio, LIVE assignments or SYNC/MIDI OUT settings; save those separately or use a complete Web Library backup. Stop transport before saving/loading; sounding notes are cut and playback is not automatically resumed.

### Complete backup and restore

1. Stop playback and external MIDI sources; exit LIVE PERFORMANCE. Save edited patterns, the current song, modified LIVE banks and global LIVE/SYNC/MIDI OUT settings on FM1.
2. In BACKUP, click **Read and save complete backup**. Wait for the verified read and save the JSON on your computer. It includes all eight USER slots, current performance (including EQ, mixer, tuning, FX, pad settings, CC macros, MIDI RX override and layer bank), all 16 sample slots, saved patterns and songs (including each saved song's sound configuration), saved LIVE banks, shared LIVE controls and saved SYNC/MIDI OUT settings. Empty slots/banks remain empty/default. Bluetooth pairings and device-specific system preferences are excluded.
3. After installing, reconnect the FM1. Click **Open complete backup**, select the JSON and review the summary; click **Write complete backup** and confirm. Omitted sequence objects and samples are removed; matching IDs are preserved. Current performance is saved on the device at the end. If the saved LIVE DJ FILTER differs from the current performance, the saved LIVE setting wins.
4. Wait until verification finishes. Power-cycle and check your sounds and sequences. An interrupted whole-device restore can leave a partially restored collection; the single sample bank can be lost during interruption. Keep the original JSON and reconnect/read before retrying. Stop other devices and never disconnect or operate FM1 during transfer.

### Individual collections

USER manages eight kits with offline collections and staged writes. SAMPLES: Read FM1 → Save collection backs up audio alone. Add audio files, choose 8, 11.025, 16, 22.05 or 32 kHz, check shared memory and slot assignments, then Write to FM1. Use Open collection to load your sample JSON. Samples are mono. Kit and sample slot numbers must match the original setup.

SEQUENCES: Read FM1 reads saved data. Search by name or ID; filter Pattern, Song, LIVE or Settings. Edit names inline, select multiple items, remove them from the staged collection, or Save selected + dependencies to export a song or LIVE bank together with the patterns it uses. Save collection exports everything in the staged sequence collection. Open collection replaces the staged list; Merge collection keeps unrelated IDs and prompts before replacing matching IDs. A replacement pattern at the same ID affects every song and LIVE mapping referencing it. To copy/import a selected song, merge its dependency-inclusive collection; restore the matching kit/sample slots separately. Read FM1 before writing so the actual saved contents are known. **Write sequence collection** reviews and commits changes; omitted objects are deleted. References are protected and incomplete transfers do not publish new songs. Discard changes returns to the last read. Restore can stop if storage is full, so keep backups. No firmware reflash is required.

The lower BACKUP panels still support kit/performance-only backups and offline workspaces. They do not include samples/sequences; current performance restored through those panels is RAM-only until saved using SAVE ALL on FM1.

**Every firmware installation destroys your sample collection and sequence data.** Use the complete backup before every update. Older MASHINA/DRUMS data are incompatible. Download the matching hardware-test installer from a successful sequencer-ui workflow run, extract it completely, start a local HTTP server (Windows: py -m http.server 8000), open http://localhost:8000 in Chrome/Edge and read READ-ME-FIRST.txt. Keep recovery firmware available; connect exactly one known-supported FM1. Physical-device backup/restore still needs testing.

### Android phones and tablets

Open the published HTTPS Web Library in the full Chrome browser. Connect FM1 via USB data/OTG (a powered hub may be needed), allow MIDI/SysEx permission, then tap Connect FM1. For sample replacement, open SAMPLES, Read FM1 first, tap Replace on the desired slot, choose an audio file from Android Files, choose the sample rate before importing, preview if desired, save the collection and Write to FM1. JSON downloads are normally in Downloads. USER uses checkboxes, Rename and destination/queue controls; dragging and keyboard shortcuts are optional. Keep the browser in the foreground and the screen awake; the library requests a screen wake lock during transfers when available. Do not switch apps, unplug USB or lock the screen during writing. Bluetooth sample transfer is unsupported. HTTP LAN addresses are not secure Web MIDI contexts; use HTTPS. Android USB-host/SysEx compatibility varies by device and adapter.

### USB sample banks — GLO USB STORAGE (11/11)

In Web Library > SAMPLES, prepare all 16 slots and choose **Export USB sample bank**. Copy the .SMP file to the `MASHINA-SEQUENCER` folder at the root of a FAT32 USB stick. Use any distinct filename ending in .SMP (e.g. 808.SMP, INDUSTRIAL.SMP); short names up to 23 characters are easiest to read. No numbered folders.

Connect the stick through a compatible externally powered USB-C OTG adapter. Stop LIVE PERFORMANCE if active; enter GLO, turn SELECT to USB STORAGE (11/11), press OCT+ to browse, use PRESET to select a bank, then OCT+ to load. OCT− cancels browsing. The loader stops transport and silences audio. **Every load replaces all 16 sample slots immediately, including empty slots, without a second confirmation.** Kits, patterns, songs and LIVE assignments are retained; pads refer to sample slots, not filenames. Empty slots are silent. Do not unplug the stick or hold keys during writing. If a transfer fails after erase, the bank may be empty; retain the original .SMP files.

After verification the FM1 returns to GLO without rebooting. Leave the stick connected and repeat for another bank. Tested loads took about 5–8 seconds depending on size. Bluetooth and TRS input are temporarily ignored; connections remain available afterward (external clock transport may need a fresh Start). Playback is not automatically resumed. USB MIDI/audio and Web Library cannot use the same port while in host mode. To return to USB device mode, press OCT− on USB STORAGE, unplug the powered adapter, then press OCT− again. The optional OCT+ startup loader also uses the same folder; unplug and press OCT− to continue boot. Supported media: FAT32, 512-byte sectors, direct USB mass storage; not exFAT, GPT or arbitrary hubs.

### Storage capacity and limits

Patterns and songs do not occupy fixed preset slots. They share a 96 KiB flash partition (24 sectors of 4 KiB), with four sectors reserved for safe updates and space recovery. Approximately 80 KiB is normally available for stored records, shared with LIVE banks and MIDI settings. IDs are assigned from the lowest available number; the ID range (1–65535 for patterns and separately for songs) is not a promise of that many saved objects.

Patterns can contain 1–32 steps and 16 pads (up to 512 hits). A hit is one active pad/step, even if both layers play. The adaptive encoder stores whichever is smaller: a sparse list of active hits or a compact pad/step map with individual overrides. Default ON (velocity 100, timing 0, pitch 0, BOTH) is especially efficient. Custom velocity, timing, pitch or layer settings increase storage usage. Names also use a few bytes. Shortening a pattern does not erase hidden hits and therefore may not free space.

| Pattern content | Approximate pattern-only capacity |
| --- | ---: |
| 16 steps, standard ON hits | 1,060 |
| 32 steps, standard ON hits | 740 |
| 20 customized hits | 660 |
| 64 customized hits | 260 |
| 128 customized hits | 140 |
| 512 customized hits | 20 |

These are calculated examples for a fresh store, maximum-length names and no songs or saved LIVE/settings records; sparse patterns can fit more. They are not measured hardware limits.

Songs reference saved patterns by ID, rather than copying them. Each arrangement row stores a pattern reference, repetitions (1–127) and optional BPM override in four bytes. Each newly saved song has a 92-byte name/settings record (including 60 bytes for sound configuration), plus record and arrangement-chunk overhead. Older songs without sound configuration have a 32-byte name/settings record until saved again. The format permits up to 32,768 rows per song, but available flash imposes a much smaller practical limit.

| Rows per song | Approximate song-dominated capacity |
| --- | ---: |
| 16 | 380 |
| 32 | 290 |
| 64 | 190 |
| 100 | 140 |

Song estimates assume that only a few existing patterns are reused, with little space occupied by other objects. As a mixed planning example, around 450 patterns with 20 customized hits each and 50 songs with 32 rows each, plus all 16 LIVE banks (256 assignments), leaves some headroom. Actual capacity varies with record sizes, sector boundaries, editing history and free space needed for saving changes; it is not a guarantee.

**STORAGE FULL:** stop playback and save a complete backup in Web Library. Delete unneeded songs or clear LIVE assignments and save the affected banks before deleting their referenced patterns; count-in references also prevent deletion. The store reclaims obsolete records as needed, but deletion does not always free space immediately. Leave room for new versions of saved objects: editing and saving a long song can require space for both the old and new arrangements until the new one is committed. The song editor also has a 128-operation unsaved edit journal; save periodically during large edits. Use Web Library sequence collections to archive and reload material with its dependencies. Keep the original backups.

Sample audio and USER kits are in separate flash areas; loading a larger SMP bank does not reduce pattern/song capacity. USB sticks store sample banks, not extra directly playable pattern/song storage. LIVE banks and songs share pattern references, so reusing a pattern saves space and editing that pattern changes every arrangement using it.

## 8. Credits

Based on MASHINA DRUMS, Jiant and Felucca. See the source repository for licences and original notices.
