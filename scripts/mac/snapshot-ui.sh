#!/bin/bash
# Save pictures of the user interface of a local build without showing a window.
# Usage: snapshot-ui.sh <output folder> [piano file] [steps]
# Uses its own settings profile, so the settings of the normal app stay untouched.
set -euo pipefail
SOURCE_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
WORK_DIR="$(dirname "$SOURCE_DIR")"
QT_DIR="${QT_DIR:-/opt/homebrew/opt/qt@5}"
BUILD_NAME="${BUILD_NAME:-build-arm64}"
APP="$WORK_DIR/$BUILD_NAME/bin/entropypianotuner.app"
OUT="${1:?output folder missing}"
PIANO="${2:-}"
PLUGIN="$APP/Contents/PlugIns/platforms/libqoffscreen.dylib"
if [[ ! -f "$PLUGIN" ]]; then
    # the offscreen platform is not part of a normal deployment
    cp "$QT_DIR/plugins/platforms/libqoffscreen.dylib" "$PLUGIN"
    otool -L "$PLUGIN" | awk 'NR>1 {print $1}' | grep '\.framework/' | grep -v '^/System' | while read -r old; do
        install_name_tool -change "$old" "@executable_path/../Frameworks/${old##*/lib/}" "$PLUGIN"
    done
    codesign --force --deep --sign - "$APP" 2>/dev/null
fi
mkdir -p "$OUT"
# start from fresh settings, also after a run that was interrupted
defaults delete "org.piano-tuner.Entropy Piano Tuner (snapshot)" 2>/dev/null || true
ARGS=()
if [[ -n "$PIANO" ]]; then
    # work on a copy, the tour may change the file
    cp "$PIANO" "$OUT/piano-copy.ept"
    ARGS=("$OUT/piano-copy.ept")
fi
EPT_PROFILE=snapshot EPT_NO_STARTUP_SOUND=1 EPT_NO_AUDIO_INPUT=1 EPT_SNAPSHOT_DIR="$OUT" EPT_SNAPSHOT_STEPS="${3:-}" \
    QT_QPA_PLATFORM=offscreen "$APP/Contents/MacOS/entropypianotuner" "${ARGS[@]+"${ARGS[@]}"}"
