# Reference evidence and implementation boundary

Reference inspected: `/Applications/Waves/Plug-Ins V16/Vocal Rider.bundle`, version 16.7.33.189, Build 240191. Public product: https://www.waves.com/plugins/vocal-rider . Manual: https://assets.wavescdn.com/pdf/plugins/vocal-rider.pdf .

## Observed

REA resource evidence `ev_9909740ad5861f8161d9f9da13bd61704bd9450f5d1e542a07fe0d704e8dfd37` identifies the shipped bundle and version. It has resource-root provenance and no executable digest. The original record is saved in `evidence/rea-resource-evidence.json`.

REA Mach-O evidence `ev_8aea3ca654da575fc01894fa9eeb06501ec1bda4e8ca79ab734b4980bc36ac82` and summary `ev_67028e9dc9eeb9570f7f4d143e0bb540aee1dfc6ddfee91e1dfd905aab87a570` identify a universal executable with two architectures. SHA-256: `cc3bb960a000f2128b3eff20febaebc611e35b7ace638705f28439d4f0209a05`. The arm64 slice exposes 105 export rows and 684 import rows; the native tools explicitly do not establish exhaustive symbol coverage. Saved in `evidence/rea-native-evidence.json`. These records establish structure, not DSP execution.

`evidence/reference-parameters.json` is a separate Python XML observation, not a REA decompilation. It records SHA-256 hashes of the inspected parameter/layout/process resources and a normalized parameter inventory. The source XML and original assets are not copied into this repository. Layout XML confirms separate Target, Sensitivity, Range, Rider and Output controls. Process XML defines mono/stereo and music sidechain variants.

| Control | Observed range | Default | VoxSurfer |
|---|---|---|---|
| Target | -42 to 0 dB | -21 | Same |
| Vocal sensitivity | -12 to +12 dB | 0 | Same |
| Music sensitivity | -12.1 to +12 dB (manual: -12 to +12) | 0 | -12 to +12 |
| Range min | -12 to +11 dB | -6 | Same |
| Range max | -11 to +12 dB | +6 | Same, at least 1 dB separation |
| Rider | -12 to +12 dB | 0 | Same |
| Output | -12 to +12 dB | 0 | Same |
| Idle | -12 to +12 dB effective | 0 | Same |
| Spill (Live) | -48 to -12 dB | -48 | Included in main interface |
| Response | Slow/Fast | Slow | Same choices |
| Automation | Off/Write/Read | Off | Same modes, Write sampled at 50 Hz |

Detector resource defaults include 100 Hz/6500 Hz weighting frequencies, 10/1009 ms vocal RMS attack/release, 105/2013 ms music attack/release, 50 ms parking hold and 1205 ms parking time. These are declarations. Their exact topology, gain laws, mode mapping and effective runtime behavior remain unknown.

## Independent design decisions

VoxSurfer uses a first-order band-limited linked power detector, asymmetric envelope smoothing, sensitivity-adjusted absolute voice threshold, 50 ms activity hold, smoothed bounded gain correction and 1205 ms idle parking. Music adaptation compares its envelope with a slowly adapting baseline and weights the offset by Music sensitivity. Fast and Slow use independent chosen smoothing times. Only the gain multiplies audible samples; filters operate in the detector. Mono and stereo share the same algorithm. Invalid samples are sanitized; finite bypass samples remain bit exact.

The Figma interface uses original vector layers, tokenized graphite surfaces, raised knobs/faders and mint indicators. It preserves functional control groupings in a 960×680 landscape layout instead of copying the original portrait skin or distributing Waves artwork.

## Unresolved equivalence

- DSP decompilation was not completed: Ghidra is not configured; no recovery of the proprietary riding algorithm is claimed.
- No controlled reference audio captures, DAW automation recordings, or null/comparison tests against Waves were performed.
- Sensitivity, weighting, transient timing, idle behavior and music adaptation can differ audibly from the reference.
- No original preset set, WaveShell integration, SoundGrid, AAX or copy protection is implemented.
- Figma structural readback passed; its screenshot export was blocked by the connected account's MCP quota.
- macOS and Windows installers are development builds without distribution certificates. Windows and DAW validation status is recorded in `docs/VALIDATION.md`.

This is a working independent vocal rider, not a verified like-for-like or sample-identical reconstruction. Future parity work should use the licensed reference in a DAW with controlled speech, silence, bursts, changing music and automation, measuring gain curves at identical settings.
