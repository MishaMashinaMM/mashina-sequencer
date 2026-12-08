# MASHINA SEQUENCER — FM1 sample sequencer

Turn the M-VAVE FM1 into a sample-based drum machine, live pattern launcher and MIDI sequencer. Build rhythms from your own samples, arrange songs, and synchronize with other instruments or a computer.

![MASHINA SEQUENCER: pattern and LIVE workflow](docs/sequencer-overview.svg)

## Features

- One instrument track, 16 pads with two independent sample layers, 16 shared sample slots and eight USER kits.
- Patterns of 1–32 steps with per-hit velocity, timing, pitch and layer selection. Patterns are independent of kits.
- Explicit NEW, OVERWRITE and SAVE AS NEW operations; browse existing patterns and songs only, reuse the lowest available ID, and SAVE/DISCARD/CANCEL prompts for unsaved song changes.
- Pattern browser: 16 entries on screen, numerical or alphabetical sorting, character, length and used-pad filters.
- Song arrangements with pattern repetitions, tempo changes, kit selection, count-in and random playback.
- LIVE PERFORMANCE: 16 banks of 16 assignable patterns, independent MIDI launch mappings and boundary-quantized switching. Global BPM, LEVEL, DJ FILTER and TRANSPOSE.
- Record hits from the FM1 keys, a keyboard or a pad controller; two simultaneous Bluetooth MIDI controller connections are supported.
- **MIDI Clock sync:** follow a computer, hardware sequencer, or clock-capable controller over USB, TRS or Bluetooth. Send clock and transport over USB. Choose whether external Start/Stop controls playback.
- **MIDI note output:** sequence a connected synthesizer or drum machine over USB, with adjustable MIDI channel, note gate and optional internal sample playback.
- Save patterns, songs and LIVE banks on the FM1. **Web Library:** complete JSON backup/restore of saved sequences, LIVE, MIDI settings, kits, current performance and sample audio; searchable sequence collections, rename, selective export with pattern dependencies and merge by stable ID.

## Android Web Library

The Web Library is designed for Chrome on Android over HTTPS with a USB data/OTG connection. Touch controls support sample replacement, kit management and complete JSON backups without drag-and-drop. Screen wake lock is requested during transfers. Mobile browser tests simulate Android-sized screens and use the real firmware emulator; actual Android USB-host/SysEx communication still requires hardware testing. See the user manual for instructions.

## Guides

[English](docs/MASHINA_MANUAL.md) · [Español](docs/MASHINA_MANUAL.es.md) · [日本語](docs/MASHINA_MANUAL.ja.md) · [Русский](docs/MASHINA_MANUAL.ru.md) · [Српски](docs/MASHINA_MANUAL.sr.md) · [हिन्दी](docs/MASHINA_MANUAL.hi.md)

The [MIDI and synchronization chapter](docs/MASHINA_MANUAL.md#6-midi-clock-and-midi-output) includes examples for a DAW, two FM1s, a hardware sequencer, a keyboard and a pad controller. The hardware-test installer includes the matching Web Library, browsable six-language manuals and Web Library guide.

## Web tools (HTTPS)

[Web Installer](https://mishamashinamm.github.io/mashina-sequencer/webapp/installer/) · [Web Library](https://mishamashinamm.github.io/mashina-sequencer/web-library/) · [Web Emulator](https://mishamashinamm.github.io/mashina-sequencer/emu/) · [User manual](https://mishamashinamm.github.io/mashina-sequencer/manual/)

The main-branch build publishes all three matching tools only after automated validation. The USB sample-bank loader remains experimental; see [USB preparation and limitations](docs/USB-SAMPLE-BANK-EXPERIMENT.md). The Web Library's Export USB sample bank feature prepares named .SMP files for the MASHINA-SEQUENCER folder in the root of a FAT32 stick.

## Try the hardware-test candidate

[Sequencer test builds and emulator artifacts](https://github.com/MishaMashinaMM/mashina-sequencer/actions/workflows/emulator.yml) — select a successful run on `main`. Download the hardware-test web installer, emulator or matching starter Web Library artifact. Extract the entire archive and serve it locally (for example, `py -m http.server 8000` on Windows; open http://localhost:8000 in Chrome or Edge).

This is a publicly accessible v0.1 hardware-test candidate, not a final release. Basic physical FM1 operation has been tested; USB-stick loading, Android transfers, synchronization and comprehensive peripheral testing remain outstanding.

**Every firmware installation replaces your samples and erases saved patterns, songs, LIVE assignments and their global sequencer settings.** Before every install, save a complete JSON backup in Web Library and restore it afterward. User samples will NOT be retained. Previous builds without the sequence backup protocol can only back up kits and samples; use disposable test sequences when upgrading from those builds. Hardware backup/restore testing remains outstanding. Back up other firmware using its matching tools. Do not reflash to test saving; power-cycle instead.

## Credits

Based on [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw), [JIANT](https://github.com/juanjiant-bit/JIANT), and [Felucca](https://github.com/hugelton/Felucca). See repository licensing and original source notices.
