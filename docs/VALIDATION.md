# Validation — 0.1.0

Local build: Apple Clang 17, macOS SDK 14.5, CMake 3.31.6, JUCE 8.0.12. Universal `x86_64;arm64`, deployment target macOS 11.0. This machine's mixed Command Line Tools headers required using its installed 14.5 SDK; the 15.5 CoreMIDI source path used an unsupported standard-library deduction guide. No JUCE dependency code was modified.

- CTest: 2/2 targets pass. Engine target includes 10 suites. Processor integration covers reference defaults, valid/invalid bus layouts, parameter/program state roundtrip, malformed state, host Rider Read and enabled/disabled music sidechain.
- Tracktion pluginval 1.0.4: VST3 passes strictness 5, including editor opening during processing, state, automation, available/enabled/disabled buses, and 44.1/48/96 kHz at 64–1024 sample blocks. The optional Steinberg standalone validator was not configured. Logs in `evidence/pluginval/`.
- Engine tests additionally cover 192 kHz, single-sample/mixed block partitions, anti-phase stereo, silence, bypass, response speed, sidechain influence and invalid sample recovery.
- Native UI rendered and inspected at 1440×1020 from the 960×680 editor. Original Inter fonts are embedded. Preview file: `design/VoxSurfer-native.png`.
- Universal installer expanded and inspected without installing. All three bundles contain both architectures and pass ad-hoc signature verification. Package itself is unsigned. Details in `evidence/installer-validation.json`.
- Direct AU path scanning by pluginval found zero types because the AU is not installed/registered with macOS. This scan does not validate the AU. No system plugin folders were changed.
- Figma structural verification passed; Figma screenshot export was blocked by the connected account's MCP quota.

Windows CI build is pending. No Windows runtime or DAW-specific automation recording test has been completed locally. The reference Waves plugin was not measured against VoxSurfer; sonic equivalence is unverified.
