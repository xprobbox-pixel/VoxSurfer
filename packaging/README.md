# VoxSurfer installers

Build the project in Release configuration and run the matching script:

```sh
bash scripts/package-macos.sh "$PWD/build" 0.1.0 "$PWD/dist"
```

```powershell
./scripts/package-windows.ps1 -BuildDir ./build -Version 0.1.0 -OutputDir ./dist
```

macOS packaging requires Apple's Command Line Tools. The installer includes AU,
VST3 and the standalone application. Build with
`-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"` and set
`VOXSURFER_REQUIRE_UNIVERSAL=1` when packaging to enforce a universal binary in
every bundle. Bundles receive a local ad-hoc signature; the `.pkg` is unsigned
and is not notarized.

Windows packaging requires Inno Setup 6.3 or newer and an x64 build. The installer
includes the standalone application and a VST3 bundle in the standard 64-bit
Common Files VST3 directory. It also registers a normal Windows uninstaller.

Quit DAWs before installing and rescan plug-ins afterwards. Installers request
administrator access because they install plug-ins for all users. The scripts
create installers without installing anything on the build machine.

The GitHub Actions workflow builds and tests both platforms, then uploads the
unsigned installers as workflow artifacts. It does not publish a GitHub release.
Public distribution still requires the maintainer's Developer ID signing and
notarization on macOS, and Authenticode signing on Windows.
