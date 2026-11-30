# VoxSurfer

A native vocal level rider for macOS and Windows, built in C++17 with JUCE 8. AU, VST3 and standalone on Mac; VST3 and standalone on Windows. The resizable dark interface includes your supplied surf/lips logo at the top left and was developed in [Figma](https://www.figma.com/design/Zo2ZWn48g0HHSjabTqjNSF?node-id=2-32).

VoxSurfer follows the control model of Vocal Rider: target, vocal/music sensitivity, slow/fast response, upper/lower ride boundaries, idle parking, manual fader override, output trim, and automation Off/Write/Read. It includes a spill threshold, four factory presets, meters and session recall. It processes linked mono/stereo with no lookahead or reported latency. The detector uses the reference-derived shelf weighting and multiplicative envelopes; the audible path applies a smoothed gain only.

This is an independent implementation, not Waves software. REA inspected the locally installed Vocal Rider 16.7.33 Mach-O and bundle identity; parameter/layout XML supplied ranges and detector constants. No Waves code or graphical assets are distributed. The small native DSP kernel was examined at instruction level and its detector/controller equations were independently implemented. Controlled mono/stereo/sidechain kernel comparisons are documented in `docs/KERNEL_ANALYSIS.md`; full Waves wrapper and DAW equivalence remains unverified. The interface is a modern VoxSurfer interpretation, not a pixel-identical Waves skin. See [the evidence and parity report](docs/REFERENCE.md).

## Build

Install CMake 3.22+, a C++17 compiler, and macOS Command Line Tools or Visual Studio C++ Desktop Build Tools. JUCE 8.0.12 downloads automatically with a pinned SHA-256. For an existing checkout, add `-DFETCHCONTENT_SOURCE_DIR_JUCE=/absolute/path/to/JUCE`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
```

For a universal Mac build add `'-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64'`. For Windows configure with `-A x64`. MSVC uses the static runtime. Outputs are under `build/VoxSurfer_artefacts/Release`.

To test the engine without JUCE or any dependency downloads:

```sh
cmake -S . -B build-engine -DVOXSURFER_BUILD_PLUGIN=OFF -DBUILD_TESTING=ON
cmake --build build-engine
ctest --test-dir build-engine --output-on-failure
```

## Installers

```sh
VOXSURFER_REQUIRE_UNIVERSAL=1 bash scripts/package-macos.sh "$PWD/build" 0.1.0 "$PWD/dist"
```

On Windows with Inno Setup 6:

```powershell
./scripts/package-windows.ps1 -BuildDir ./build -Version 0.1.0 -OutputDir ./dist
```

The GitHub Actions workflow builds and tests both platforms and uploads installers as run artifacts. It does not publish a release. Mac installation includes `/Applications/VoxSurfer.app`, `/Library/Audio/Plug-Ins/Components/VoxSurfer.component`, and `/Library/Audio/Plug-Ins/VST3/VoxSurfer.vst3`. Windows installs the standalone app in Program Files and VST3 in the system Common Files VST3 directory.

Development installers are unsigned and not notarized. The Mac bundle copies are ad-hoc signed for local development. Developer ID/notarization and Authenticode certificates must be supplied for trusted public distribution. Installation requires administrator access. Quit and reopen your DAW after installing.

## Use

1. Insert VoxSurfer after vocal processing, before a final safety limiter if needed.
2. Start playback, set Target around the desired vocal level, then adjust sensitivity until vocal detection follows phrases.
3. Set Min and Max ride bounds. Idle sets the parking point between phrases; Spill helps exclude background noise.
4. Optionally route an instrumental bus to the Music sidechain. Music sensitivity controls adaptation to its dynamics. At -12.1 dB (the minimum) it has no influence; without a routed sidechain this control has no effect.
5. Trim Output and watch the latched clip indicator; click it to reset. There is no limiter or saturation.

Drag the Rider fader to override automatic gain until release. Double-click a control to reset. In **Off**, the internal rider ignores incoming Rider automation. In **Write**, Rider values are sent to the host at 50 Hz during real-time playback; arm that parameter in your DAW's write/touch/latch mode. In **Read**, the incoming Rider parameter determines gain. Write requires the message loop and real-time playback, is unavailable during offline bounce, and needs host-specific validation. Switch to Read for an offline render of previously recorded automation. The standalone app has no DAW automation or routed sidechain; it provides device selection and real-time riding.

## Verification and design

`VoxSurferTests` exercises convergence, silence, limits, stereo phase, bypass, manual/read modes, idle, sidechain, response speed, sample rates, block-size independence and invalid samples. The `VoxSurferPreview` app renders an offscreen native editor screenshot to an absolute path passed as its first argument. JUCE integration checks are included in that tool.

`design/tokens.json` and `design/figma-build.js` document the editable Figma design. The Figma account quota prevented a Figma screenshot export after construction; the local native render is used for implementation review.

Drag the lower-right corner to resize from 720×510 to 1920×1360. The interface keeps its aspect ratio and recalls its width with the session.

The project has no telemetry, account system, online audio processing or runtime network dependency.

## Dependency licensing

JUCE is dual licensed under AGPLv3/commercial terms; choose an appropriate license before distributing a derived product. This repository does not assign a license to the user's original work. Inter is bundled under the SIL Open Font License in `Assets/Inter-LICENSE.txt`. Dependency notices are in `THIRD_PARTY_NOTICES.md`.
