"""Compare the original and rebuilt dist folders after the final link."""
import argparse
import filecmp
import json
from pathlib import Path
import tempfile
import zipfile

from source_kit import ROOT, create, require, sha


def compare(key, original, rebuilt):
    manifest = 'm14local-build-manifest.json'
    a, b = [json.loads((folder / manifest).read_bytes()) for folder in (original, rebuilt)]
    require(not original.samefile(rebuilt), 'Need two different output folders')
    for field in ('source_sha256', 'build_id', 'artifacts'):
        require(a[field] == b[field], f'{key} mismatch in {field}')
    out = ROOT / 'build/b05'
    kit = out / (key + '-source.zip')
    with tempfile.TemporaryDirectory() as tmp:
        create(key, original / manifest, Path(tmp))
        with zipfile.ZipFile(kit) as z, zipfile.ZipFile(Path(tmp) / kit.name) as expected:
            require(z.namelist() == expected.namelist(), 'Kit inventory')
            for path in z.namelist():
                require(z.read(path) == expected.read(path), path)
            require(z.read('THIRD-PARTY-NOTICES.txt') == (out / (key + '-notices.txt')).read_bytes(),
                    'Notices do not match')
    counts = {}
    for filename, record in a['artifacts'].items():
        left, right = original / filename, rebuilt / filename
        require(not left.samefile(right) and filecmp.cmp(left, right, shallow=False), filename)
        data = right.read_bytes()
        require(len(data) == record['size'] and sha(data) == record['sha256'], filename)
        if filename.endswith(('.iso', '.img')):
            counts[filename] = {p.name: data.count(p.read_bytes())
                                for p in sorted((ROOT / 'third_party/7zip').glob('7z2606-*'))}
            require(counts[filename]['7z2606-x64.msi'] > 0, 'Expected original 7-Zip MSI')
    return dict(original_commit=a['source_commit'], import_commit=b['source_commit'],
                build_id=a['build_id'], inputs=len(a['source_sha256']), kit_sha256=sha(kit.read_bytes()),
                literal_occurrences=counts, identical_files=a['artifacts'])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('b03', 'b04'):
        parser.add_argument('--' + key, type=Path, nargs=2, required=True, metavar=('ORIGINAL', 'REBUILT'))
    results = {k: compare(k, *paths) for k, paths in vars(parser.parse_args()).items()}
    (ROOT / 'build/b05/rebuild.json').write_bytes((json.dumps(results, indent=2) + '\n').encode())
