#!/bin/bash
set -euo pipefail

# Run after a Release build. Creates an unsigned installer; does not install it.
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build}"
VERSION="${2:-0.1.0}"
OUTPUT_DIR="${3:-$ROOT/dist}"
ARTEFACTS="$BUILD_DIR/VoxSurfer_artefacts/Release"
STAGING="$(mktemp -d "${TMPDIR:-/tmp}/voxsurfer-package.XXXXXX")"
trap 'rm -rf "$STAGING"' EXIT

if [[ "$(uname -s)" != Darwin ]]; then
    echo "macOS packaging requires macOS and its pkgbuild/productbuild utilities." >&2
    exit 1
fi
for tool in pkgbuild productbuild codesign python3; do
    command -v "$tool" >/dev/null || { echo "Missing packaging tool: $tool" >&2; exit 1; }
done
for bundle in "VST3/VoxSurfer.vst3" "AU/VoxSurfer.component" "Standalone/VoxSurfer.app"; do
    [[ -d "$ARTEFACTS/$bundle" ]] || { echo "Missing Release bundle: $ARTEFACTS/$bundle" >&2; exit 1; }
done

mkdir -p "$OUTPUT_DIR" "$STAGING/root/Applications" \
    "$STAGING/root/Library/Audio/Plug-Ins/VST3" \
    "$STAGING/root/Library/Audio/Plug-Ins/Components" "$STAGING/packages"
ditto "$ARTEFACTS/VST3/VoxSurfer.vst3" "$STAGING/root/Library/Audio/Plug-Ins/VST3/VoxSurfer.vst3"
ditto "$ARTEFACTS/AU/VoxSurfer.component" "$STAGING/root/Library/Audio/Plug-Ins/Components/VoxSurfer.component"
ditto "$ARTEFACTS/Standalone/VoxSurfer.app" "$STAGING/root/Applications/VoxSurfer.app"
mkdir -p "$STAGING/root/Library/Application Support/VoxSurfer"
cp "$ROOT/THIRD_PARTY_NOTICES.md" "$STAGING/root/Library/Application Support/VoxSurfer/THIRD_PARTY_NOTICES.md"
cp "$ROOT/Assets/Inter-LICENSE.txt" "$STAGING/root/Library/Application Support/VoxSurfer/Inter-LICENSE.txt"

for bundle in \
    "$STAGING/root/Applications/VoxSurfer.app" \
    "$STAGING/root/Library/Audio/Plug-Ins/VST3/VoxSurfer.vst3" \
    "$STAGING/root/Library/Audio/Plug-Ins/Components/VoxSurfer.component"; do
    executable="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$bundle/Contents/Info.plist")"
    architectures="$(lipo -archs "$bundle/Contents/MacOS/$executable")"
    echo "$(basename "$bundle"): $architectures"
    if [[ "${VOXSURFER_REQUIRE_UNIVERSAL:-0}" == 1 ]]; then
        [[ "$architectures" == *arm64* && "$architectures" == *x86_64* ]] || {
            echo "A universal installer requires arm64 and x86_64 in every bundle." >&2
            exit 1
        }
    fi
    # Ad-hoc bundle signing permits local development loading on Apple Silicon.
    # This is not a Developer ID signature and does not notarize the installer.
    codesign --force --deep --sign - "$bundle"
    codesign --verify --deep --strict "$bundle"
done

pkgbuild --analyze --root "$STAGING/root" "$STAGING/components.plist"
python3 - "$STAGING/components.plist" <<'PY'
import plistlib, sys
path = sys.argv[1]
with open(path, 'rb') as stream:
    components = plistlib.load(stream)
for component in components:
    component['BundleIsRelocatable'] = False
    component['BundleOverwriteAction'] = 'upgrade'
with open(path, 'wb') as stream:
    plistlib.dump(components, stream)
PY
pkgbuild --root "$STAGING/root" --component-plist "$STAGING/components.plist" \
    --identifier com.voxsurfer.audio --version "$VERSION" --ownership recommended \
    --install-location / "$STAGING/packages/VoxSurfer-components.pkg"
productbuild --distribution "$ROOT/packaging/macos/distribution.xml" \
    --package-path "$STAGING/packages" --resources "$ROOT/packaging/macos" \
    "$OUTPUT_DIR/VoxSurfer-$VERSION-macOS.pkg"
echo "Created: $OUTPUT_DIR/VoxSurfer-$VERSION-macOS.pkg"
