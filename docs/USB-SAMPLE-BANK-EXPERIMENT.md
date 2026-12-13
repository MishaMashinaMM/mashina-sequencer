# USB sample banks — MASHINA SEQUENCER v1.0

Runtime bank switching, persistent USB host mode and Bluetooth connection maintenance have been tested on FM1. USB host transport is adapted from GPL-3.0-only PHREAK at a5b32b3c1ed9b4618fc6dfc0089ddec3646a615d; the sample format is SMP3 signed 8-bit PCM.

### USB sample banks — GLO USB STORAGE (11/11)

In Web Library > SAMPLES, prepare all 16 slots and choose **Export USB sample bank**. Copy the .SMP file to the `MASHINA-SEQUENCER` folder at the root of a FAT32 USB stick. Use any distinct filename ending in .SMP (e.g. 808.SMP, INDUSTRIAL.SMP); short names up to 23 characters are easiest to read. No numbered folders.

Connect the stick through a compatible externally powered USB-C OTG adapter. Stop LIVE PERFORMANCE if active; enter GLO, turn SELECT to USB STORAGE (11/11), press OCT+ to browse, use PRESET to select a bank, then OCT+ to load. OCT− cancels browsing. The loader stops transport and silences audio. **Every load replaces all 16 sample slots immediately, including empty slots, without a second confirmation.** Kits, patterns, songs and LIVE assignments are retained; pads refer to sample slots, not filenames. Empty slots are silent. Do not unplug the stick or hold keys during writing. If a transfer fails after erase, the bank may be empty; retain the original .SMP files.

After verification the FM1 returns to GLO without rebooting. Leave the stick connected and repeat for another bank. Tested loads took about 5–8 seconds depending on size. Bluetooth and TRS input are temporarily ignored; connections remain available afterward (external clock transport may need a fresh Start). Playback is not automatically resumed. USB MIDI/audio and Web Library cannot use the same port while in host mode. To return to USB device mode, press OCT− on USB STORAGE, unplug the powered adapter, then press OCT− again. The optional OCT+ startup loader also uses the same folder; unplug and press OCT− to continue boot. Supported media: FAT32, 512-byte sectors, direct USB mass storage; not exFAT, GPT or arbitrary hubs.


## Web Library and supported media

Open collection (JSON / SMP) accepts named .SMP banks from any folder on desktop or Android; Write to FM1 replaces the bank over USB MIDI. Exit USB host mode first. Bluetooth sample transfer is not supported. The serial diagnostic console is disabled; ordinary USB MIDI/audio remain available in device mode. Use a FAT32 superfloppy or first MBR partition and a full-speed bulk-only MSC/SCSI device with 512-byte sectors. Compatibility is not guaranteed for all drives/adapters.

See [User manual](MASHINA_MANUAL.md) and [development record](USB-LIVE-BANK-PLAN.md).
