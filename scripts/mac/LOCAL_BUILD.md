# Local Apple Silicon build

Built on an Apple Silicon Mac with macOS 26.7.3, Xcode's macOS 26.1 SDK,
Homebrew Qt 5.15.19 and native arm64 output. CMake is not used by this project.

Open the application (the build folders lie beside this checkout, the path below is relative to it):

```sh
open ../build-arm64/bin/entropypianotuner.app
```

Rebuild from this checkout:

```sh
bash scripts/mac/build-local-arm64.sh
```

The script expects this checkout to retain its `Entropy-Piano-Tuner` folder name.
It keeps `qtmidi`, `build-qtmidi`, and `build-arm64` beside the checkout. Set
`QT_DIR` to use another Qt 5 installation, or `JOBS` to change build concurrency.
Install the prerequisite through Homebrew with `brew install qt@5`.
Qt 5 is deprecated; migrating this application to Qt 6 is separate work.

## Dependencies and changes

- Tuner source: `1c3a86aceeb39a2023ac894c178787ba905905b5`.
- All four recursive submodules initialized at the revisions recorded by the checkout.
- QtMidi: upstream `qt5` tag, commit `4ada7e12f4fc73392a7b4c6407349e3af9ae2e4c`.
  The current QtMidi branch changed its API and is incompatible with this application.
- `qwt-qt515.patch` adds explicit QPainterPath includes to the bundled Qwt 6.1.2.
  The patch is saved here because uncommitted changes inside a submodule would
  otherwise be easy to lose. The build script applies it only if needed and
  stops on a conflict.
- The app's Info.plist includes a microphone usage description for modern macOS.
- QtMidi is built locally, without installing it into Homebrew's Qt directories.
- The bundle contains Qt, Qwt, FFTW and the QtMidi backend. Custom framework
  dependencies are rewritten to the bundled Qt copies to prevent duplicate Qt
  classes at runtime. The finished bundle receives a local ad hoc signature.

The build script does not delete build directories, run `make install`, create
releases, upload files, or enable the application's obsolete update checker.
It overwrites generated build outputs and the local app bundle during rebuilds.
No changes have been committed or published.

## Verification and limits

The native build completed. The main window opened and displayed a live audio
spectrum and volume meter. The plist and ad hoc signature passed verification.
The rebuild logs are `build.log`, `configure.log`, and `deploy.log` inside the
two build directories.

No physical MIDI device or piano was available for an end-to-end tuning check.
The empty piano displayed "Signal analysis failed" while showing live input;
recognition of a real piano note has not been verified.
If macOS asks for microphone access, allow it to use audio input. The app may
mark its initial empty piano as modified and ask whether to save on exit.

The first terminal launch inside Codex's restricted execution environment failed
to reach desktop services. Launching through the Mac desktop session succeeded.
Use Finder or `open` from a normal Terminal session.

## Second build and interface pictures

`BUILD_NAME=build-modern bash scripts/mac/build-local-arm64.sh` builds into
another folder beside the checkout, so a copy of the app that is in use stays
untouched. `bash scripts/mac/snapshot-ui.sh <folder> [piano file]` saves
pictures of every mode and dialog of a build without showing a window. It uses
its own settings profile, works on a copy of the piano file and does not open
the microphone.
