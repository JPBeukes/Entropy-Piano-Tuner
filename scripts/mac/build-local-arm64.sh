#!/bin/bash
# Local Apple Silicon build. No cleanup, installation, release or upload steps.
set -euo pipefail
SOURCE_DIR="$(cd "$(dirname "$0")/../.." && pwd)"
WORK_DIR="$(dirname "$SOURCE_DIR")"
QT_DIR="${QT_DIR:-/opt/homebrew/opt/qt@5}"
# BUILD_NAME selects the output folder beside the checkout, so a second build
# can live next to a copy of the app that is in use.
BUILD_NAME="${BUILD_NAME:-build-arm64}"
MIDI_REV=4ada7e12f4fc73392a7b4c6407349e3af9ae2e4c
export QMAKEPATH="$WORK_DIR/build-qtmidi"
export PATH="$QT_DIR/bin:$PATH"
[[ "$(uname -m)" = arm64 ]] || { echo 'This script requires Apple Silicon.' >&2; exit 1; }
[[ -x "$QT_DIR/bin/qmake" ]] || { echo 'Install Qt first: brew install qt@5' >&2; exit 1; }
git -C "$SOURCE_DIR" submodule update --init --recursive
if [[ ! -d "$WORK_DIR/qtmidi" ]]; then
    git clone https://gitlab.com/tp3/qtmidi.git "$WORK_DIR/qtmidi"
    git -C "$WORK_DIR/qtmidi" switch --detach "$MIDI_REV"
fi
[[ "$(git -C "$WORK_DIR/qtmidi" rev-parse HEAD)" = "$MIDI_REV" ]] || {
    echo "QtMidi must be at $MIDI_REV. Existing checkout left untouched." >&2; exit 1;
}
QWT_DIR="$SOURCE_DIR/thirdparty/qwt-lib"
PATCH_FILE="$SOURCE_DIR/scripts/mac/qwt-qt515.patch"
if git -C "$QWT_DIR" apply --check "$PATCH_FILE" 2>/dev/null; then
    git -C "$QWT_DIR" apply "$PATCH_FILE"
elif ! git -C "$QWT_DIR" apply --reverse --check "$PATCH_FILE" 2>/dev/null; then
    echo 'Qwt patch conflicts with local changes. Checkout left untouched.' >&2; exit 1
fi
mkdir -p "$WORK_DIR/build-qtmidi" "$WORK_DIR/$BUILD_NAME"
cd "$WORK_DIR/build-qtmidi"
qmake "$WORK_DIR/qtmidi/qtmidi.pro" CONFIG+=release QMAKE_APPLE_DEVICE_ARCHS=arm64 > configure.log 2>&1
make -j"${JOBS:-8}" > build.log 2>&1
cd "$WORK_DIR/$BUILD_NAME"
qmake "$SOURCE_DIR/entropypianotuner.pro" -r CONFIG+=release QMAKE_APPLE_DEVICE_ARCHS=arm64 > configure.log 2>&1
make -j"${JOBS:-8}" > build.log 2>&1
python3 "$SOURCE_DIR/scripts/mac/deploy-local.py" "$WORK_DIR" "$QT_DIR" "$BUILD_NAME"
echo "Built $WORK_DIR/$BUILD_NAME/bin/entropypianotuner.app"
