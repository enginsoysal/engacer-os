"""Check or build a local desktop using the normal M14 compiler and input checks."""
import argparse
import hashlib
from importlib import import_module, metadata
import json
from pathlib import Path
import re
import subprocess
import sys

from m14_integrity import verify_committed_inputs

ROOT = Path(__file__).resolve().parents[2]
DEFAULT = ROOT / 'distros/engacer-desktop-m14-stage14.json'


def host():
    if sys.platform != 'win32' or sys.maxsize <= 2**32 or sys.version_info[:2] != (3, 12) or sys.implementation.name != 'cpython':
        raise RuntimeError('Expected Windows x64 with CPython 3.12 x64')
    versions = {}
    for filename in ('requirements.txt', 'requirements-desktop.txt'):
        for line in (ROOT / 'tools' / filename).read_text(encoding='utf-8').splitlines():
            if not line.strip() or line.startswith('#') or line == '-r requirements.txt':
                continue
            pin = re.fullmatch(r'([\w.-]+)==([\w.]+) --hash=sha256:[a-f0-9]{64}', line)
            if not pin:
                raise ValueError('Invalid dependency lock entry in ' + filename)
            package, expected = pin.groups()
            versions[package] = metadata.version(package)
            if versions[package] != expected:
                raise RuntimeError(f'Expected {package} {expected}, found {versions[package]}')
            import_module('PIL' if package == 'Pillow' else package)
    from PIL import features
    from m1 import pinned_tools
    tools = pinned_tools()
    raster = json.loads((ROOT / 'third_party/inter/raster-lock146.json').read_bytes())
    freetype = features.version('freetype2')
    if freetype != raster['freetype'] or versions['Pillow'] != raster['pillow']:
        raise RuntimeError('Unexpected Pillow or FreeType rasterizer')
    subprocess.run([sys.executable, '-m', 'pip', 'check'], check=True, stdout=subprocess.PIPE)
    return dict(python=sys.version.split()[0], packages=versions, freetype=freetype,
                tools={k: hashlib.sha256(Path(p).read_bytes()).hexdigest() for k, p in tools.items()})


def sources(inputs):
    folders = ('boot', 'kernel', 'include', 'runtime', 'user', 'third_party', 'tools/build')
    paths = set(inputs) | {'tools/design/components12.py', 'tools/design/icons12.py',
                           'tools/requirements.txt', 'tools/requirements-desktop.txt',
                           'tools/toolchain-lock.json', 'tools/security-toolchain.json'}
    # Include missing tracked files as well as added working files.
    tracked = subprocess.check_output(['git', 'ls-tree', '-rz', '--name-only', 'HEAD', '--', *folders], cwd=ROOT)
    def relevant(name):
        return not name.startswith('tools/build/') or name.endswith('.py')

    paths.update(name for name in tracked.decode().split('\0')[:-1] if relevant(name))
    for folder in folders:
        for path in (ROOT / folder).rglob('*'):
            name = path.relative_to(ROOT).as_posix()
            if path.is_file() and relevant(name):
                paths.add(name)
    records = {}
    for name in sorted(paths):
        path = ROOT / name
        if not path.is_file() or path.is_symlink():
            raise ValueError('Missing or nonregular input ' + name)
        records[name] = hashlib.sha256(path.read_bytes()).hexdigest()
    if any(records[p] != digest for p, digest in inputs.items()):
        raise RuntimeError('Profile inputs changed during validation')
    return dict(commit=verify_committed_inputs(ROOT, records), files=len(records))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--profile', type=Path, default=DEFAULT, help='Committed desktop profile under distros/')
    parser.add_argument('--check', action='store_true', help='Validate inputs without compiling or creating media')
    args = parser.parse_args()
    stage = 'host'
    try:
        environment = host()
        stage = 'profile'
        from distro import load
        profile = load(args.profile, desktop=True, standard_apps=True, windows=True)
        if profile['schema'] != 3:
            raise ValueError('Desktop build requires schema 3')
        stage = 'source'
        source = sources(profile['input_sha256'])
    except (OSError, ImportError, metadata.PackageNotFoundError, RuntimeError, ValueError,
            TypeError, KeyError, subprocess.CalledProcessError) as error:
        parser.exit(1, f'{stage} check failed: {error}\n')
    print(json.dumps(dict(host=environment, source=source, profile=profile['id'],
                          profile_inputs=profile['input_sha256']), indent=2), flush=True)
    if not args.check:
        from m6 import build
        print('Local development media only. No release qualification.', flush=True)
        build('local', args.profile, m14=True)


if __name__ == '__main__':
    main()
