# DRUM SAMPLER polyphony probe

Experimental branch from the green 0e2253f checkpoint. The default remains 28 voices and four fade slots. No installer/deployment. Probe compilation covers 28, 32, 48 and 60 simultaneous sample voices. The 28-voice build uses a 32-bit mask; higher builds use 64-bit masks throughout DSP dispatch, core ownership, complement, voice buckets and failover. The governor starts at 16 and admits more only under measured sustained headroom; single-core/ECO caps and effect weighting remain unchanged.

Native tests use actual sample voices and both group channels with real sample descriptors, plus separate split-vs-single PCM/bus comparison, high fade indices and failover. Host measurements are relative only; actual FM1 timing, Bluetooth and FX stress still require physical testing.

No kit/bank ABI or PCM storage changes. Application and RAM measurements for each probe are captured in GitHub Actions. 

High-polyphony coherent peaks can exceed the old 32-bit intermediate master gain before the limiter (especially 60 voices). The probe widens only the exceptional large input, retains the ordinary hot path, and verifies signed coherent peak scaling at the sampler's maximum group and layer levels.

Approved and incorporated into drum-sampler with 60 as the default adaptive ceiling. Matrix run 50492720359 passed all four builds and tests. Physical FM1 validation remains pending.
