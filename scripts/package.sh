#!/usr/bin/env bash
# Packs a finished Release build into the downloads: one archive, on macOS and Windows also an installer, and the
# SHA-256 checksum of each.
#
#   scripts/package.sh <platform-label> [build-dir] [output-dir]
#   scripts/package.sh macOS-universal build dist
#
# GitHub Actions runs exactly this script, so anyone can repeat the packaging locally.
set -euo pipefail

label="${1:?usage: scripts/package.sh <platform-label> [build-dir] [output-dir]}"
build="${2:-build}"
out="${3:-dist}"

root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"

artefacts="$build/Cyberpsychosis_artefacts/Release"
version="$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt" | tr -d '\r')"
[ -n "$version" ] || { echo "Could not read the version from $build/CMakeCache.txt" >&2; exit 1; }

name="Cyberpsychosis-$version-$label"
stage="$out/$name"
rm -rf "$stage" "$out/$name".zip "$out/$name".tar.gz "$out/$name".*.sha256
mkdir -p "$stage/licenses"

# ---- binaries + install notes
case "$label" in
    macOS-*)
        cp -R "$artefacts/VST3/Cyberpsychosis.vst3" "$artefacts/AU/Cyberpsychosis.component" \
              "$artefacts/Standalone/Cyberpsychosis.app" "$stage/"
        for bundle in "$stage"/Cyberpsychosis.*; do
            xattr -cr "$bundle"
            codesign --force --deep --sign - "$bundle"   # ad-hoc: no Apple Developer ID
            codesign --verify --deep --strict "$bundle"
        done
        cat > "$stage/INSTALL.txt" <<'TXT'
CYBERPSYCHOSIS for macOS 11 or newer (Apple Silicon and Intel)

The easy way is Cyberpsychosis-...-macOS-installer.pkg from the same download page. These steps are for
installing by hand.

1. Copy the plugin you need into your user Library:
     Cyberpsychosis.vst3       ->  ~/Library/Audio/Plug-Ins/VST3/
     Cyberpsychosis.component  ->  ~/Library/Audio/Plug-Ins/Components/
   Cyberpsychosis.app is the standalone version. Put it in Applications.

2. This build is not notarized by Apple, so macOS blocks it after a download.
   Verify the download first (see README), then run the line for each file you copied:
     xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Cyberpsychosis.vst3
     xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Cyberpsychosis.component
     xattr -dr com.apple.quarantine /Applications/Cyberpsychosis.app

3. Rescan plugins in your DAW.
TXT
        ;;
    Windows-*)
        cp -R "$artefacts/VST3/Cyberpsychosis.vst3" "$artefacts/Standalone/Cyberpsychosis.exe" "$stage/"
        cat > "$stage/INSTALL.txt" <<'TXT'
CYBERPSYCHOSIS for Windows (64-bit)

1. Copy the Cyberpsychosis.vst3 folder to C:\Program Files\Common Files\VST3\
   Cyberpsychosis.exe is the standalone version and runs from any folder.
2. This build is not code-signed, so Windows may show a SmartScreen warning.
   Verify the download first (see README).
3. Rescan plugins in your DAW.
TXT
        ;;
    Linux-*)
        cp -R "$artefacts/VST3/Cyberpsychosis.vst3" "$artefacts/Standalone/Cyberpsychosis" "$stage/"
        cat > "$stage/INSTALL.txt" <<'TXT'
CYBERPSYCHOSIS for Linux (64-bit)

1. Copy the Cyberpsychosis.vst3 folder to ~/.vst3/
   The Cyberpsychosis file is the standalone version and runs from any folder.
2. Rescan plugins in your DAW.
TXT
        ;;
    *) echo "Unknown platform label: $label" >&2; exit 1 ;;
esac

# ---- licences
[ -f LICENSE ] && cp LICENSE "$stage/LICENSE.txt"
juce="libs/JUCE"; modules="$juce/modules"
cp "$juce/LICENSE.md"                                                      "$stage/licenses/JUCE.md"
cp "$modules/juce_audio_processors_headless/format_types/VST3_SDK/LICENSE.txt" "$stage/licenses/VST3-SDK.txt"
cp "$modules/juce_audio_plugin_client/AU/AudioUnitSDK/LICENSE.txt"        "$stage/licenses/AudioUnitSDK.txt"
cp "$modules/juce_graphics/fonts/harfbuzz/COPYING"                        "$stage/licenses/HarfBuzz.txt"
cp "$modules/juce_graphics/unicode/sheenbidi/LICENSE"                     "$stage/licenses/SheenBidi.txt"
cp "$modules/juce_graphics/image_formats/pnglib/LICENSE"                  "$stage/licenses/libpng.txt"
cp "$modules/juce_graphics/image_formats/jpglib/README"                   "$stage/licenses/jpeglib.txt"
cp "$modules/juce_core/zip/zlib/README"                                   "$stage/licenses/zlib.txt"
cp "$modules/juce_audio_formats/codecs/flac/Flac Licence.txt"             "$stage/licenses/FLAC.txt"
cp "$modules/juce_audio_formats/codecs/oggvorbis/Ogg Vorbis Licence.txt"  "$stage/licenses/Ogg-Vorbis.txt"

# ---- where this build came from
compiler_file="$(ls "$build"/CMakeFiles/*/CMakeCXXCompiler.cmake | head -1)"
compiler="$(sed -n 's/^set(CMAKE_CXX_COMPILER_ID "\(.*\)").*/\1/p' "$compiler_file" | tr -d '\r') $(sed -n 's/^set(CMAKE_CXX_COMPILER_VERSION "\(.*\)").*/\1/p' "$compiler_file" | tr -d '\r')"
juce_commit="$(git -C "$juce" rev-parse HEAD 2>/dev/null || echo unknown)"
if [ -n "${GITHUB_SHA:-}" ]; then
    source="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/tree/$GITHUB_SHA"
    built_by="$GITHUB_SERVER_URL/$GITHUB_REPOSITORY/actions/runs/$GITHUB_RUN_ID"
else
    source="local working copy"
    built_by="local build, not an official download"
fi
cat > "$stage/BUILD-INFO.txt" <<TXT
Cyberpsychosis $version ($label)
Source:    $source
Built by:  $built_by
JUCE:      https://github.com/juce-framework/JUCE/tree/$juce_commit
Compiler:  $compiler
TXT

# ---- the installer that people double-click
case "$label" in
    macOS-*)   installer="Cyberpsychosis-$version-macOS-installer.pkg" ;;
    Windows-*) installer="Cyberpsychosis-$version-Windows-installer.exe" ;;
    *)         installer="" ;;
esac
if [ -n "$installer" ]; then
    ./scripts/make-installer.sh "$stage" instrument Cyberpsychosis "Cyberpsychosis" "$version" com.asyncedlabs.cyberpsychosis "$out/$installer"
fi

# ---- archive + checksums
cd "$out"
case "$label" in
    macOS-*)   archive="$name.zip";    ditto -c -k --norsrc --keepParent "$name" "$archive" ;;
    Windows-*) archive="$name.zip";    cmake -E tar cf "$archive" --format=zip "$name" ;;
    Linux-*)   archive="$name.tar.gz"; tar -czf "$archive" "$name" ;;
esac
cat "$name/BUILD-INFO.txt"
for file in "$archive" ${installer:+"$installer"}; do
    if command -v sha256sum >/dev/null; then sha256sum "$file"; else shasum -a 256 "$file"; fi | tee "$file.sha256"
done
