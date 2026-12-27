"""Recreate corresponding-source companions for reviewed desktop builds."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import subprocess
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
BUILDS = {
    'x35': ('5b70f45a0159e3f1208f789cf75afa96d77a4ddf', 'engacer-desktop-m14-stage14'),
    'x34': ('4b6e7d7eaa8aeb7dce3dc37044002a61b93d1c50', 'engacer-desktop-m14-stage14'),
    'x33': ('916085136c7cc2be29e79cf515703459bcc20930', 'engacer-desktop-m14-stage14'),
    'x32': ('d83e221c9e87a41fe4c167e381cbe0dc8abd7566', 'engacer-desktop-m14-stage14'),
    'x31': ('8c6ad44b0e318524c3335c69c19080ce486c721c', 'engacer-desktop-m14-stage14'),
    'x30': ('0cd231e789f3ba4bed87a26f765da68a7b649857', 'engacer-desktop-m14-stage14'),
    'x29': ('fc50a3736b67807e637d780be4ab0626340ba344', 'engacer-desktop-m14-stage14'),
    'x28': ('200c27753c0122f3eaff8ea1bde5f0f3af75ed4e', 'engacer-desktop-m14-stage14'),
    'x27': ('bfb1dabbf2b41c384a317c7283ef404e0ca42d32', 'engacer-desktop-m14-stage14'),
    'x26': ('02063d77567bf67a1d33ad22e2634dbd11db9d7f', 'engacer-desktop-m14-stage14'),
    'x25': ('2824d3160ea8bac8b453594d8ad64ad769cbb279', 'engacer-desktop-m14-stage14'),
    'x24': ('c2b737582871f3c6d0cbf6324a74aeed662951c2', 'engacer-desktop-m14-stage14'),
    'x23': ('22ad2c4a4fc4db7a0052cb509006234d3a5f4210', 'engacer-desktop-m14-stage14'),
    'x22': ('7ecb57470b13c7f7c9e0b8e6efaf090c7ba0b3b6', 'engacer-desktop-m14-stage14'),
    'x21': ('6c9e10083cfbb262cf85231ab074477eb570fa71', 'engacer-desktop-m14-stage14'),
    'x20': ('1c67d8a86d6c740bd2e1af39c4060641cd113264', 'engacer-desktop-m14-stage14'),
    'x19': ('9bdd8cd4e113fa15548f68520fb4578ea3b53c86', 'engacer-desktop-m14-stage14'),
    'x18': ('051c1e2beed28d38a24976b1d0a84a1f467805d4', 'engacer-desktop-m14-stage14'),
    'x17': ('7207810cebe398d9559d0be4ef60143e70697e7f', 'engacer-desktop-m14-stage14'),
    'x16': ('01adc4b116d6942a8bf559853d8b221732aa06ff', 'engacer-desktop-m14-stage14'),
    'x14': ('d88402feb989cf0fbcac873b95b41ecedbd9da47', 'engacer-desktop-m14-stage14'),
    'x13': ('e1c0340a22a3a0683cae9977a7cb65816e48c1a3', 'engacer-desktop-m14-stage14'),
    'x12': ('c70a5e6ff771e5c46b12209103704e2ddb22db00', 'engacer-desktop-m14-stage14'),
    'x11': ('cca45e6ba0a00b79a19fe884b345b5324eb950fb', 'engacer-desktop-m14-stage14'),
    'x10': ('d955f7f28f34e591a9ea4c960c3b5119eb846857', 'engacer-desktop-m14-stage14'),
    'x09': ('1bbf7db101200d89b878cb32d0fa6488261d9c28', 'engacer-desktop-m14-stage14'),
    'x08': ('683cc186d2029ad3455b04133636a2d67fbb1a7e', 'engacer-desktop-m14-stage14'),
    'x07': ('3bf3ae1683917d7956d2cda578f0d8280dc3d825', 'engacer-desktop-m14-stage14'),
    'x06': ('622d3ac49f7de989df208c31bf03ce52d5afc5a7', 'engacer-desktop-m14-stage14'),
    'x05': ('00b8c60b04e2c3468482d583ac3e4699d7967778', 'engacer-desktop-m14-stage14'),
    'x04': ('eff9779442c0e9e0158173902942013e19cc598b', 'engacer-desktop-m14-stage14'),
    'x03': ('8ff596abda52cdb9f4487a8719ab7d65526f4bf7', 'engacer-desktop-m14-stage14'),
    'x02': ('35ff424cafc38389477af6579f42199c037de71b', 'engacer-desktop-m14-stage14'),
    'x01': ('fa7ce0ad0e9651c114145ca8c28e9c848299d017', 'engacer-desktop-m14-stage14'),
    'b06': ('86ca474fd2833e037ad16bda3774a2ad09341ebd', 'engacer-desktop-m14-stage14'),
    'b03': ('1f5e1d1bd03a31f97d87f77d6ea77d022d34cc8c', 'engacer-desktop-m14-stage14'),
    'b04': ('e2507bb8968fbac320f948931958f12465b5e9bb', 'lumen'),
}
EXTRA = ['LICENSE', '.gitattributes', 'tools/toolchain-lock.json', 'tools/requirements.txt',
         'tools/requirements-desktop.txt', 'third_party/unicode/README.md']
NOTICES = ['LICENSE', 'third_party/bearssl/LICENSE.txt', 'third_party/mozilla-ca/LICENSE.txt',
           'third_party/inter/OFL.txt', 'third_party/miniz/LICENSE', 'third_party/7zip/LICENSE.txt',
           'third_party/libmspack/AUTHORS', 'third_party/libmspack/COPYING.LIB',
           'third_party/unicode/LICENSE.txt', 'third_party/musl-math/COPYRIGHT']


def sha(data):
    return hashlib.sha256(data).hexdigest()


def require(value, message):
    if not value:
        raise ValueError(message)


def sources(commit, paths):
    # Use only the historical Git blobs. Never collect a user's untracked files.
    data = subprocess.check_output(['git', 'cat-file', '--batch'], cwd=ROOT,
                                   input=''.join(commit + ':' + p + '\n' for p in paths).encode())
    at = 0
    for name in paths:
        end = data.index(b'\n', at)
        _, kind, size = data[at:end].split()
        require(kind == b'blob', name)
        at = end + 1
        yield name, data[at:at+int(size)]
        at += int(size) + 1


def create(key, manifest_path, out):
    commit, profile = BUILDS[key]
    meta = json.loads(manifest_path.read_bytes())
    original = json.loads((ROOT / 'evidence' / key / 'results.json').read_bytes())
    require(meta['source_commit'] == original['commit'] == commit, 'Wrong source commit')
    require(meta['build_id'] == original['build_id'], 'Wrong build identity')
    for file, record in original['media'].items():
        require(meta['artifacts'][file] == record, file)
    pins = meta['source_sha256']
    require(len(pins) == original['sources_checked'], 'Input count')
    require(sha(json.dumps(pins, sort_keys=True).encode()) ==
            json.loads((Path(__file__).with_name('input-sets.json')).read_bytes())[key], 'Unreviewed source set')
    files = dict(sources(commit, sorted(set(pins) | set(EXTRA))))
    for name, expected in pins.items():
        require(sha(files[name]) == expected, name)
    readme = f"""Engacer OS {key.upper()} source kit
Source commit {commit}
Build ID {meta['build_id']}

Use Windows x64, CPython 3.12 x64 and the Clang and LLD executables pinned in
tools/toolchain-lock.json on PATH. Extract to an empty folder outside another
repository. Run in PowerShell with a configured Git identity.

git init
git config core.autocrlf false
git add .
git commit -m "Import Engacer sources"
py -3.12 -m venv .venv
.\\.venv\\Scripts\\python.exe -m pip install --only-binary=:all: --require-hashes -r tools/requirements-desktop.txt
.\\.venv\\Scripts\\python.exe tools/build/m14_local.py --profile distros/{profile}.json

For a relink with changed libmspack, replace the decoder sources, retain notices,
review changes, update the matching files_sha256 entries in its provenance file,
commit and rebuild. The local Git commit changes. Compare the output media hashes
to the original only for unchanged inputs. Check the original media digests below.

{json.dumps(original['media'], indent=2)}

Read THIRD-PARTY-NOTICES.txt before redistribution. The included 7-Zip MSI is an
upstream application. Its original source archive contains DOC/readme.txt,
DOC/7zip.wxs and licensing details. {key.upper()+" keeps the pinned MSI as a historical build input only. It is absent from both boot images." if key in ("x02", "x03", "x04", "x05", "x06", "x07", "x08", "x09", "x10", "x11", "x12", "x13", "x14", "x16", "x17", "x18", "x19", "x20", "x21", "x22", "x23", "x24", "x25", "x26", "x27", "x28", "x29", "x30", "x31", "x32", "x33", "x34", "x35") else "The OS build embeds the MSI as supplied."}
"""
    sections = ['Engacer OS. Original contributions are MIT licensed. Each component retains its terms.',
                'BearSSL is linked. Mozilla CA data is converted to trust anchors. See third_party/mozilla-ca.',
                'Inter raster masks, miniz, Unicode tables and musl math are used by the desktop or runtime.',
                'The runtime includes the libmspack LZX decoder under GNU LGPL 2.1. Rebuild steps are in REBUILD.txt.',
                'The separate 7-Zip application includes BSD terms and the unRAR restriction. Do not treat it as MIT.']
    for path in NOTICES:
        sections.extend([path, files[path].decode('utf-8-sig')])
    for name, body in files.items():
        if name.startswith('third_party/musl-math/') and name.endswith('.c') and b'Sun Microsystems' in body:
            sections.extend([name, body[:body.index(b'*/', body.index(b'Sun Microsystems'))+2].decode()])
    with tarfile.open(fileobj=io.BytesIO(files['third_party/7zip/7z2606-src.tar.xz'])) as archive:
        for path in ['DOC/License.txt', 'DOC/unRarLicense.txt']:
            sections.extend([path, archive.extractfile(path).read().decode('utf-8-sig')])
    files['THIRD-PARTY-NOTICES.txt'] = '\n\n'.join(sections).replace('\r\n', '\n').encode()
    files['REBUILD.txt'] = readme.encode()
    out.mkdir(parents=True, exist_ok=True)
    dest = out / (key + '-source.zip')
    with zipfile.ZipFile(dest, 'w') as archive:
        for name, body in sorted(files.items()):
            archive.writestr(zipfile.ZipInfo(name), body, compress_type=zipfile.ZIP_DEFLATED)
    with zipfile.ZipFile(dest) as archive:
        require(set(archive.namelist()) == set(files), 'Unexpected package content')
        for path, data in files.items():
            require(archive.read(path) == data, path)
    (out / (key + '-notices.txt')).write_bytes(files['THIRD-PARTY-NOTICES.txt'])
    print(dest.name, len(files), sha(dest.read_bytes()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', choices=BUILDS)
    parser.add_argument('manifest', type=Path)
    args = parser.parse_args()
    create(args.build, args.manifest, ROOT / 'build/b05')
