# USB bank switching during normal operation

Hardware report: the existing startup loader has successfully loaded an SMP bank from a FAT32 stick through an externally powered USB-C multiport adapter. This does not establish compatibility with every stick or hub.

## Phase 1: startup handoff (this branch)

Retain OCT+ at boot, using only the new named bank directory. Retry enumeration up to three times, with the controller powered down between failed attempts. After success, cancellation or error, close the transfer, disable host mode, prompt the user to unplug the adapter, and require OCT- before continuing the ordinary boot initialization. Do not power-cycle. One OCT+ press on a selected bank authorizes replacement of all 16 sample slots without a second confirmation. Validate the complete SMP3 header first, then stream the payload in one pass (no full USB preflight). The existing writer verifies payload CRC and flash readback before publishing the header. Flash ownership guards are unchanged. Failure after erasing the only bank may leave the sample pool empty; keep a backup. No automatic retry of destructive writes. The unplug prompt is manual acknowledgement, not physical disconnect detection.

Acceptance: test success, cancel, absent drive, invalid bank, and interrupted transfer; after each exit verify local keys, TRS, USB MIDI, Bluetooth and two-core audio, and confirm the newly loaded bank survives reboot. Native storage and emulator checks plus a production-size firmware audit must pass before hardware flashing.

## Phase 2: named bank catalog

Implemented in the startup browser: root folder MASHINA-SEQUENCER with case-insensitive .SMP files, name ordering, FAT long and short names, fragmented files, and exact cluster/size selection. Names are displayed uppercase without the extension, with up to 23 characters; use distinct short names for easy visual selection. Catalog capacity is the existing transfer scratch size divided by 32 bytes; no new persistent allocation. No numbered folder compatibility; missing MASHINA-SEQUENCER reports NO BANK FOLDER. Native FAT regression and hardware compile are required. No individual WAV import.

## Phase 3: GLO USB STORAGE

Request entry from the main loop (not interrupt/UI draw). Stop transport and notes, inhibit new MIDI triggers, close conflicting transfer sessions, quiesce USB device poll before host controller writes, coordinate audio and secondary core with existing flash guards. Preserve active song/pattern/kit edits in RAM. Use the same single-pass sample transaction without a second confirmation, then close it on every exit. Measure selection-to-ready time for small, medium and full banks on hardware. The manual must explicitly warn that every load replaces all slots, and failure after erase can leave an empty bank. Require disconnect before restoring device mode; recover USB MIDI, TRS, Bluetooth, audio and UI. Do not clear panic without confirming silence in the runtime path. Do not auto-resume playback. Validate failed/cancelled loads as well as repeated successful loads. A single-bank write cannot guarantee rollback after erase.

No streaming, no individual-sample import, no new sample format. Do not change main until compiled tests and physical acceptance pass.

### Runtime candidate
GLO USB STORAGE (11/11) launches the existing named bank browser with OCT+. The main-loop modal stops transport/disarms recording, blocks MIDI/local triggers, mutes audio, waits for ISR panic, detaches USB device mode and reuses the single-pass writer. The runtime host session persists after loading or cancelling, and the result appears on GLO USB STORAGE without requiring another press. OCT+ reopens the browser, testing readiness and remounting on failure. OCT- on the GLO page exits host mode: unplug the powered adapter and press OCT- again to restore USB device mode. USB MIDI/audio to a computer is unavailable while the stick owns the port; local audio, TRS and BLE are intended to work normally outside transfers. The startup path still requires adapter removal before normal boot. Do not hold keys/buttons during writes. Compile and physical role-switch acceptance are mandatory. Main remains unchanged.

Persistent-host acceptance: load bank A, play a pattern with local keys/TRS/BLE, reopen the browser with the stick still attached, load B, repeat. Verify playback after cancellation, invalid header and failed mid-transfer; disconnect/reconnect stick then reopen. Explicitly exit host mode and verify USB MIDI re-enumeration. Measure selection-to-ready time and repeated loads. No new permanent sample bank or full catalog buffer.
