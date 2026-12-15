# MASHINA SEQUENCER v1.0 — FM1 sample sequencer

Turn the M-VAVE FM1 into a sample-based drum machine, live pattern launcher and MIDI sequencer. Build rhythms from your own samples, arrange songs, and synchronize with other instruments or a computer.

![MASHINA SEQUENCER: pattern and LIVE workflow](docs/sequencer-overview.svg)

## Features

- One instrument track, 16 pads with two independent sample layers, 16 shared sample slots and eight USER kits.
- Patterns of 1–32 steps with per-hit velocity, timing, pitch and layer selection. Patterns are independent of kits.
- Explicit NEW, OVERWRITE and SAVE AS NEW operations; browse existing patterns and songs only, reuse the lowest available ID, and SAVE/DISCARD/CANCEL prompts for unsaved song changes.
- Pattern browser: 16 entries on screen, numerical or alphabetical sorting, character, length and used-pad filters.
- Song arrangements with pattern repetitions, tempo changes, kit selection, count-in and random playback. Each saved song recalls its own EQ, FX, mixer, tuning, MIDI RX/CC88 and A/B layer-bank configuration without copying the kit or samples.
- SAVE ALL / LOAD ALL recalls the complete current performance, including MIDI RX override and active layer bank. Songs and LIVE banks retain independent arrangements and assignments.
- LIVE PERFORMANCE: 16 banks of 16 assignable patterns, independent MIDI launch mappings and boundary-quantized switching. Global BPM, LEVEL, DJ FILTER and TRANSPOSE.
- Record hits from the FM1 keys, a keyboard or a pad controller; two simultaneous Bluetooth MIDI controller connections are supported.
- **MIDI Clock sync:** follow a computer, hardware sequencer, or clock-capable controller over USB, TRS or Bluetooth. Send clock and transport over USB. Choose whether external Start/Stop controls playback.
- **MIDI note output:** sequence a connected synthesizer or drum machine over USB, with adjustable MIDI channel, note gate and optional internal sample playback.
- Save patterns, songs and LIVE banks on the FM1 in a shared adaptive 96 KiB flash store (about 80 KiB for records); see the [storage capacity and limits](docs/MASHINA_MANUAL.md#storage-capacity-and-limits) for practical estimates. **Web Library:** complete JSON backup/restore of saved sequences, LIVE, MIDI settings, kits, current performance and sample audio; searchable sequence collections, rename, selective export with pattern dependencies and merge by stable ID.

- **Live USB sample-bank switching:** replace all 16 sample slots from a FAT32 USB stick in GLO > USB STORAGE, without rebooting or unplugging between loads. Hardware-tested at approximately 5–8 seconds depending on bank size, including Bluetooth connection maintenance. Kits, patterns, songs and LIVE assignments remain intact.

## Android Web Library

The Web Library is designed for Chrome on Android over HTTPS with a USB data/OTG connection. Touch controls support sample replacement, kit management and complete JSON backups without drag-and-drop. Screen wake lock is requested during transfers. Mobile browser tests simulate Android-sized screens and use the real firmware emulator; compatibility varies by Android device and adapter. See the user manual for instructions.

## Guides

[English](docs/MASHINA_MANUAL.md) · [Español](docs/MASHINA_MANUAL.es.md) · [日本語](docs/MASHINA_MANUAL.ja.md) · [Русский](docs/MASHINA_MANUAL.ru.md) · [Српски](docs/MASHINA_MANUAL.sr.md) · [हिन्दी](docs/MASHINA_MANUAL.hi.md)

The [MIDI and synchronization chapter](docs/MASHINA_MANUAL.md#6-midi-clock-and-midi-output) includes examples for a DAW, two FM1s, a hardware sequencer, a keyboard and a pad controller. The v1.0 installer includes the matching Web Library, browsable six-language manuals and Web Library guide.

## Web tools (HTTPS)

[Web Installer](https://mishamashinamm.github.io/mashina-sequencer/webapp/installer/) · [Web Library](https://mishamashinamm.github.io/mashina-sequencer/web-library/) · [Web Emulator](https://mishamashinamm.github.io/mashina-sequencer/emu/) · [User manual](https://mishamashinamm.github.io/mashina-sequencer/manual/)

The main-branch build publishes all three matching tools only after automated validation. See [USB preparation and limitations](docs/USB-SAMPLE-BANK-EXPERIMENT.md). Export .SMP banks in Web Library and place them in `MASHINA-SEQUENCER/` on a FAT32 stick.

## Download v1.0 build artifacts

[Sequencer release builds and emulator artifacts](https://github.com/MishaMashinaMM/mashina-sequencer/actions/workflows/emulator.yml) — select a successful run on `main`. Download the web installer, emulator or matching starter Web Library artifact. Extract the entire archive and serve it locally (for example, `py -m http.server 8000` on Windows; open http://localhost:8000 in Chrome or Edge).

v1.0 is the first stable release. Runtime USB bank replacement, repeated loading and Bluetooth connection maintenance have been tested on FM1. Not every USB stick, Android device, adapter or MIDI peripheral is guaranteed compatible.

**Every firmware installation replaces your samples and erases saved patterns, songs, LIVE assignments and their global sequencer settings.** Before every install, save a complete JSON backup in Web Library and restore it afterward. User samples will NOT be retained. Previous builds without the sequence backup protocol can only back up kits and samples; use disposable test sequences when upgrading from those builds. Keep your original backups; a complete restore is not atomic. Back up other firmware using its matching tools. Do not reflash to test saving; power-cycle instead.

## Credits

Based on [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw), [JIANT](https://github.com/juanjiant-bit/JIANT), and [Felucca](https://github.com/hugelton/Felucca). See repository licensing and original source notices.
