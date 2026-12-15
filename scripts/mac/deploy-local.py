"""Bundle local build dependencies without writing to the Qt installation."""
from pathlib import Path
import shutil
import subprocess
import sys

work = Path(sys.argv[1]).resolve()
qt = Path(sys.argv[2]).resolve()
build = work / (sys.argv[3] if len(sys.argv) > 3 else 'build-arm64')
contents = build / 'bin/entropypianotuner.app/Contents'
frameworks = contents / 'Frameworks'
midi_plugins = contents / 'PlugIns/midi'
frameworks.mkdir(parents=True, exist_ok=True)
midi_plugins.mkdir(parents=True, exist_ok=True)
for source in (
    build / 'thirdparty/qwt-lib/qwt.framework',
    work / 'build-qtmidi/lib/QtMidi.framework',
):
    subprocess.run(['ditto', str(source), str(frameworks / source.name)], check=True)
shutil.copy2(build / 'thirdparty/fftw3/libfftw3.1.dylib', frameworks)
shutil.copy2(work / 'build-qtmidi/plugins/midi/libqtpg_midi.dylib', midi_plugins)
shutil.copy2(work / 'Entropy-Piano-Tuner/app/platforms/osx/Info.plist', contents)
replacements = {
    'libfftw3.1.dylib': '@executable_path/../Frameworks/libfftw3.1.dylib',
    'qwt.framework/Versions/6/qwt': '@executable_path/../Frameworks/qwt.framework/Versions/6/qwt',
}
for binary in (contents / 'MacOS/entropypianotuner', midi_plugins / 'libqtpg_midi.dylib'):
    deps = subprocess.check_output(['otool', '-L', str(binary)], text=True)
    for line in deps.splitlines()[1:]:
        old = line.strip().split(' (')[0]
        new = replacements.get(old)
        if 'QtMidi.framework/' in old:
            new = '@executable_path/../Frameworks/QtMidi.framework/Versions/5/QtMidi'
        if new and old != new:
            subprocess.run(['install_name_tool', '-change', old, new, str(binary)], check=True)
with (build / 'deploy.log').open('w') as log:
    subprocess.run([str(qt / 'bin/macdeployqt'), str(contents.parent), '-always-overwrite'],
                   stdout=log, stderr=subprocess.STDOUT, check=True)
# macdeployqt does not traverse frameworks copied into the bundle beforehand.
# Point their Qt dependencies at the same bundled frameworks as the executable.
for binary in (frameworks / 'QtMidi.framework/Versions/5/QtMidi',
               frameworks / 'qwt.framework/Versions/6/qwt'):
    deps = subprocess.check_output(['otool', '-L', str(binary)], text=True)
    for line in deps.splitlines()[2:]:  # skip the dylib's own install ID
        old = line.strip().split(' (')[0]
        if '/lib/' in old and '.framework/' in old:
            relative = old.split('/lib/', 1)[1]
            if not (frameworks / relative).exists():
                raise RuntimeError(f'Missing bundled dependency: {relative}')
            subprocess.run(['install_name_tool', '-change', old,
                            '@executable_path/../Frameworks/' + relative, str(binary)], check=True)
subprocess.run(['codesign', '--force', '--deep', '--sign', '-', str(contents.parent)], check=True)
