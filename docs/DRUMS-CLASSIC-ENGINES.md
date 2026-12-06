# DRUM-808 / DRUM-909 source investigation

Experimental branch based on the verified 32 USER + 32 LIBRARY architecture. Do not reduce preset capacity, change storage, or publish a physical installer.

## Pinned source

[X0X by Charles Vestal](https://github.com/charlesvestal/fm1-x0x/tree/37dbb026c7445a04f01b1c77e23fbdf8d362450e) is a Felucca-based firmware for exactly the FM1 hardware. Its GPL-3.0-only C99 DSP implements all 16 808 sounds (8W8, athousanddetails and Gustavo Lima; rim after sc808, Yoshinosuke Horiuchi / Sam Aaron, MIT) and 11 909 sounds (9W9, athousanddetails, after ER-99, Matthew Cieplak). The 909's hi-hat, ride and crash samples are supplied in the upstream repository under GPL-3.0 per its LICENSING.md and assets/909/README.txt. Preserve all upstream copyright and license notices, including applicable MIT notice, in any derived distribution.

Optimist also ports the same kernels to a lane-level API, but uses one shared machine state per model. It is a useful reference for integer-to-float boundaries and per-lane mixing, not a drop-in polyphonic solution.

## Architecture and constraints

- X0X's public API owns a whole drum machine and monophonic instrument lanes, whereas MASHINA DRUMS allocates independent hits in one global pool across four tracks, sixteen pads, and two layers.
- Start with the 808 and 909 upstream kernels; extract only the selected instrument's state and parameter logic. Do not allocate one full upstream machine per pad, layer or active hit. Keep all existing choke, velocity, level/pan, offsets, fade tails and send routing. Never share mutable voice state across cores.
- Keep original timbres and sample rates initially. X0X's 909 uses flash-resident mu-law sample buffers and lookup tables; no RAM copy of a complete sample bank.
- Resolve FPU ABI and target compilation independently; target and physical polyphony have not yet been validated. The existing production firmware uses integer drum kernels.
- Existing kit geometry can remain if compact new parameter bytes fit the patch union; check wire validation, engine IDs, UI mappings, backup compatibility and layout policy before enabling any new persistent engine.
- Existing four engines, GLO, SAVE and current project handling must remain unchanged.

## Initial probe

The new host workflow checks out the pinned upstream code, generates the original compressed cymbal arrays, builds both engines, reports host object and state sizes, and renders all 27 sounds with separate silent instances as an isolation check. This is a source-validation baseline, not an FM1 port or a device build. It must pass before adapting the per-hit kernels and measuring target resource cost.

## Compact independent voice prototype

Both engines now expose 16 sound types in the host prototype. 808 retains all original instruments; 909 retains all 11 originals plus BOOM KICK, BRIGHT SNARE, PEDAL HAT, RIDE BELL (a pitched/shortened ride), and SPLASH (a pitched/shortened crash). The latter two are derived variants, not separately recorded cymbals. Each hit carries only its selected voice kernel and resolved state. No shared mutable render state is used by the adapter. The whole-machine setup scratch remains a prototype overhead to eliminate before real-time target integration.

## Uniform eight-control EDIT patch

Both models and all 16 sounds use TUNE, DECAY, ATTACK, TONE, BODY, SNAP, DRIVE, GRAIN, in that order. TUNE and DECAY change native source parameters, not output pitch effects; ATTACK adds a soft onset; TONE adjusts upper mids/treble; BODY adjusts low/low-mid content; SNAP changes the initial transient and additionally changes native attack/snappy/spread controls on appropriate circuits; DRIVE adds saturation; GRAIN changes bit depth and sample hold. Defaults 64,64,0,64,64,64,0,0 preserve original sounds bit-for-bit. No UI or storage integration yet. The patch is eight bytes, fitting the current 21-byte union without enlarging kit records. Host tests check all 256 sound/control pairs for finite, non-silent, measurably distinct output at extremes; this is not subjective listening or physical CPU validation.
