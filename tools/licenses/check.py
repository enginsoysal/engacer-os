"""Verify the reviewed inventory, optionally against independent upstream bytes."""
import argparse
from collections import Counter
import json
from pathlib import Path
import subprocess
import sys
import tarfile
import urllib.request

from source_kit import ROOT, require, sha

HERE = Path(__file__).resolve().parent
PINS = json.loads((HERE / 'files.json').read_bytes())
REMOTE = json.loads((HERE / 'upstream.json').read_bytes())
VENDOR = 'website/public/vendor/'
LOCAL = ROOT / 'build/b05/upstream'


def body(path):
    data = path.read_bytes()
    return data.replace(b'\r\n', b'\n') if path.suffix == '.js' else data


def inventory(root):
    paths = {p.relative_to(root).as_posix() for folder in ('third_party', VENDOR)
             for p in (root / folder).rglob('*') if p.is_file()}
    expected = {p for p in PINS if p.startswith(('third_party/', VENDOR))}
    require(paths == expected, 'Unreviewed or missing files ' + str(paths ^ expected))
    for name, digest in PINS.items():
        path = root / name
        require(not path.is_symlink() and sha(body(path)) == digest, 'Changed file ' + name)
    return dict(Counter(p.split('/')[1] if p.startswith('third_party/') else 'website'
                        for p in sorted(paths)))


def upstream(fetch):
    LOCAL.mkdir(parents=True, exist_ok=True)
    for name, item in REMOTE.items():
        dest = LOCAL / name
        if fetch:
            with urllib.request.urlopen(item['url'], timeout=60) as response:
                data = response.read()
            require(sha(data) == item['sha256'], 'Download changed ' + name)
            dest.write_bytes(data)
        require(sha(dest.read_bytes()) == item['sha256'], 'Upstream mismatch ' + name)

    matches = {}
    for family in ('bearssl', 'libmspack', 'musl-math', 'miniz'):
        with tarfile.open(LOCAL / family) as archive:
            members = {m.name.split('/', 1)[1]: m for m in archive if m.isfile()}
            folder = ROOT / 'third_party' / family
            count = 0
            for path in folder.rglob('*'):
                if not path.is_file() or path.name == 'provenance.json' or 'engacer-include' in path.parts:
                    continue
                key = path.relative_to(folder).as_posix()
                if family == 'libmspack':
                    key = ('libmspack/mspack/' if path.suffix else 'libmspack/') + key
                    if path.name == 'COPYING.LIB':
                        key = 'libmspack/COPYING.LIB'
                if family == 'musl-math' and path.suffix == '.c':
                    key = 'src/math/' + key
                require(archive.extractfile(members[key]).read() == path.read_bytes(), key)
                count += 1
            require(count > 0, family)
            matches[family] = count
    for name, path in [('inter', 'inter/Inter.ttf'), ('inter-OFL', 'inter/OFL.txt'),
                       ('inter-METADATA', 'inter/METADATA.pb'), ('mozilla-ca', 'mozilla-ca/cacert.pem'),
                       ('unicode-license', 'unicode/LICENSE.txt'), ('7z2606-x64.msi', '7zip/7z2606-x64.msi'),
                       ('7z2606-src.tar.xz', '7zip/7z2606-src.tar.xz')]:
        require((LOCAL / name).read_bytes() == (ROOT / 'third_party' / path).read_bytes(), path)
        matches[name] = 1
    # The retained Mozilla text uses HTTPS in Exhibit A and removes a trailing space.
    mpl = (LOCAL / 'mpl').read_bytes().replace(b'http://mozilla.org/MPL/', b'https://mozilla.org/MPL/')
    require([s.rstrip() for s in mpl.splitlines()] ==
            (ROOT / 'third_party/mozilla-ca/LICENSE.txt').read_bytes().splitlines(), 'MPL notice')
    subprocess.run([sys.executable, ROOT / 'tools/build/unicode143.py', '--source', LOCAL / 'unicode',
                    '--check'], check=True, stdout=subprocess.PIPE)
    for pkg, sub, filename, lic in [('marked-18.1.3.tgz', 'lib', 'marked.esm.js', 'marked'),
                                    ('dompurify-3.4.17.tgz', 'dist', 'purify.min.js', 'dompurify')]:
        with tarfile.open(LOCAL / pkg) as archive:
            for src, dst in [(sub + '/' + filename, filename), ('LICENSE', lic + '-LICENSE.txt')]:
                require(archive.extractfile('package/' + src).read() == body(ROOT / VENDOR / dst), dst)
        matches[pkg] = 2
    return dict(downloads=len(REMOTE), matched=matches, case_table='regenerated and compared',
                mpl='matched after Exhibit A scheme and trailing whitespace normalization')


def check_msi(executable):
    data = subprocess.check_output([executable, 'x', '-so', ROOT / 'third_party/7zip/7z2606-x64.msi',
                                    'License.txt'])
    require(data == (ROOT / 'third_party/7zip/LICENSE.txt').read_bytes(), 'MSI notice mismatch')
    return sha(data)


def disk_notices(path):
    sys.path.insert(0, str(ROOT / 'tests/m7'))
    from session import document
    names = ['Windows-runtime-LGPL', 'Inter-OFL', 'miniz-MIT']
    found = {}
    for name in names:
        data = document(path, '/System/Licenses/' + name + '.txt').replace(b'\r\n', b'\n')
        found[name] = [p for p in PINS if p.startswith('third_party/') and
                       Path(p).name in ('COPYING.LIB', 'LICENSE.txt', 'OFL.txt', 'LICENSE', 'COPYRIGHT')
                       and (ROOT / p).read_bytes().replace(b'\r\n', b'\n').strip() in data]
    expected = {
        'Windows-runtime-LGPL': ['third_party/7zip/LICENSE.txt', 'third_party/libmspack/COPYING.LIB',
                                 'third_party/musl-math/COPYRIGHT', 'third_party/unicode/LICENSE.txt'],
        'Inter-OFL': ['third_party/inter/OFL.txt'],
        'miniz-MIT': ['third_party/miniz/LICENSE'],
    }
    for name in names:
        require(set(expected[name]) <= set(found[name]), 'Missing installed text in ' + name)
    return found


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upstream', choices=['download', 'cached'])
    parser.add_argument('--sevenzip', type=Path)
    parser.add_argument('--disk', type=Path, help='Read only the three known notices on a stopped B04 disk')
    args = parser.parse_args()
    report = dict(locked_files=len(PINS), folders=inventory(ROOT))
    if args.upstream:
        report['comparison'] = upstream(args.upstream == 'download')
    if args.sevenzip:
        report['msi_license_sha256'] = check_msi(args.sevenzip)
    if args.disk:
        report['installed_notices'] = disk_notices(args.disk)
    print(json.dumps(report, indent=2))


if __name__ == '__main__':
    main()
