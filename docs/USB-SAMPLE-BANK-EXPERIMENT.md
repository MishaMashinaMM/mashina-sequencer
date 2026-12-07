# Experimental USB sample bank loader

Branch usb-sample-bank only. Not released or hardware-tested. USB host transport adapted from GPL-3.0-only PHREAK at a5b32b3c1ed9b4618fc6dfc0089ddec3646a615d; sample bank stays our SMP3 signed 8-bit PCM, not PHREAK ADPCM.

Prepare all 16 slots in Web Library SAMPLES, choose Export USB sample bank. Create a directory mashina-sequencer-N at the root of a FAT32 drive (N: 0–2147483647). Copy the downloaded BANK.SMP into it; preserve its exact filename. Export preserves empty slots, names, rates and ordering; no WAV decoding on the FM1. Up to 512 distinct collection IDs, sorted numerically. Duplicate IDs rejected. Supported media: direct full-speed bulk-only MSC/SCSI device, 512-byte sectors, FAT32 superfloppy or first MBR partition. USB-C OTG adapter with external power needed; no hub enumeration, GPT or exFAT. Do not attach a computer/phone in host mode.

With the stick and adapter connected, hold OCT+ alone at power-on. PRESET selects the ID; OCT+ selects and again confirms; OCT− cancels. Power-cycle after the result. No regular USB, audio or Bluetooth in this exclusive mode. The bank is fully preflighted before erasing, then streamed through the existing Web Library sample transaction (same sample-only flash guards), verified, and its header published last. Kits, pattern/song/LIVE and MIDI settings are not targeted. Only one sample bank exists: an interruption after erase can lose it. Keep the original collection on the stick or in JSON. This is an experiment; do not flash until the compiled memory audit and tests pass.

This branch inherits the Android browser test failure from sequencer-ui; the experimental measurement is independent. The production branch remains unchanged.

First full-size cross-compile overflowed the app slot by 2944 bytes. Native FAT32 / SMP3 transaction reference test passed. The current revision removes the duplicated on-device commit path and is subject to a new size audit. Native reference tests exercise the bank format and storage commit reference, not the physical USB transport or exact firmware Web Library path.
