# Weighted polyphony experiment

Branch only; not a release. The 28 primary voice slots and four fade slots remain; the one-core and ECO hard ceilings remain. Four estimated units equal one reference voice. Admission and dual-core partition use the same estimated instrument and processing costs. Pending hits and fade tails reserve full cost. The existing actual deadline governor adjusts the cost allowance, with emergency shedding kept independent.

Initial estimates are not hardware measurements. No decay-stage discount is assumed and no synthesis or serialization changes are made.

USB CDC diagnostic on the physical FM1: select one core, use `cost on`, play isolated instruments and representative parameter extremes, `cost off`, then `cost` to export engine, instrument index, stage (0 attack / 1 established), count and min/peak TIMER4 ticks. Repeat at 320 MHz. This measures voice rendering, not immediate hit setup or shared FX; capture existing ABOUT peak-half figures for those. Interrupts can increase peaks. Capture is off by default and does not write flash.

Verify integrated emulator, application compile/memory checks, exact arithmetic and storage tests before hardware installation. Calibrate weights on hardware and stress test dense layers, FX and Bluetooth. Compare voice steals, peak CPU and underruns with build 16. No merge or release without approval.

## Performance storage follow-up

Confirmed panel SAVE, LOAD and ERASE (USER, section, entire project) request the same audio-owner panic before storage. The existing reference and overwrite confirmation guards remain. RESTORE LAST checkpoints the current full performance after ten seconds of silence and stable settings, rate-limited to one automatic save per minute. No additional slots or flash sectors are allocated.

Project sections now capture global EQ enable and all three gains together with the existing global FX parameters. A legacy project with no EQ extension recalls flat EQ enabled. Project records remain 380 bytes, and kit records, layout marker, and Web Library protocol remain unchanged. The updated firmware and Web Library accept older records; nondefault EQ records use previously reserved bytes and cannot be read by older firmware/validators. Back up before updating and do not downgrade without a pre-extension project backup. Use the matching Web Library from this build.

## FX processing and flash compatibility

FX sends use a bounded 32-bit multiplication/division fast path and exact wide fallback. EQ input detection stops at the first nonzero sample, without altering the filters or their histories. The dual-core splitter reserves shared FX work from the existing smoothed timing measurement, normalized by recent core-0 voice render time. It retains the existing deadline thresholds and estimated voice costs. Physical CPU gains are not yet measured.

The flash identification follows upstream Felucca commit [7435517](https://github.com/hugelton/Felucca/commit/743551712c36b3984392eea1dbe13a309907e17a): accept both Puya P25Q80 (0x856014) and UC25HQ80 (0xB36014). The shared SPI commands, loader and storage geometry remain unchanged. Unknown JEDEC IDs keep persistent writes locked. The emulator tests both IDs, cold boot, write/readback and preservation; real UC25HQ80 save, power cycle and update tests are still required.

## HOME > CONTROLS > AUDIO OUT

K2 selects STEREO (default) or MONO. Mono averages the final left and right analog output and sends identical samples to both channels, without doubling peak level. The stereo mix, panning, FX and USB recording remain unchanged. This is a global persistent device preference, not a project parameter. The old LED GLOW setting is fixed to HIGH; old LED settings never imply mono. No record sizes, preset formats or storage allocations change. Use a stereo TRS to dual TS breakout and connect either branch to one mixer input; do not short the other output.

## Release-candidate storage and Web Library hardening

Kit and project banks retain their A/B, CRC and header-last commits. A first-use intent is verified in the spare header page of copy B before copy A is written. This allows retry after a torn first save, including a further interruption while erasing A. The intent is retired after a successful verified commit. Unknown data and committed headers with corrupt payloads are not treated as empty. A valid previous copy is preserved when updating. Performance snapshot selection includes semantic validation in addition to CRC; a malformed new snapshot cannot mask an older valid one. No kit/project/current record size, bank addresses, layout compatibility version, or wire protocol changes. The Web Library restores RAM associations before deleting old USER slots; the device refuses direct USB deletion of live-associated kits. Project EQ/FX preservation is exercised with native validators, JSON collections, remapping and a full browser backup/restore. Fault injection covers interruption before operations and partial byte-prefix erases/programs in simulated NOR; it cannot reproduce all analog flash failure modes or prove actual hardware power-loss behavior. Complete Web Library restore remains a sequence of individually verified writes, not one atomic transaction. Use the matching Web Library and back up before updating.
