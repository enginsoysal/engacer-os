"""Read back local desktop artifacts without importing the build code."""
import hashlib
import io
import json
from pathlib import Path
import struct
import subprocess

import pycdlib


# Inspect the checkout selected by the caller, including from an external test copy.
ROOT = Path(subprocess.check_output(['git', 'rev-parse', '--show-toplevel'], text=True).strip())
DIST = ROOT / 'dist'
PREFIX = 'EngacerOS-M14LOCAL'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify():
    manifest = json.loads((DIST / 'm14local-build-manifest.json').read_bytes())
    commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=ROOT, text=True).strip()
    require(manifest['source_commit'] == commit, 'Wrong source commit')
    require(manifest['build_revision'] == 'local', 'Wrong build revision')
    sources = manifest['source_sha256']
    for path in ('tools/build/m14_local.py', 'kernel/windows8/process.c', 'tools/build/m6.py'):
        require(path in sources, 'Missing source ' + path)
    for path, expected in sources.items():
        require(digest((ROOT / path).read_bytes()) == expected, 'Changed source ' + path)

    artifacts = manifest['artifacts']
    for suffix in ('.iso', '-usb.img', '-kernel.elf', '-installed-kernel.elf'):
        require(PREFIX + suffix in artifacts, 'Missing output ' + suffix)
    for name, record in artifacts.items():
        data = (DIST / name).read_bytes()
        require(data and len(data) == record['size'] and digest(data) == record['sha256'],
                'Artifact mismatch ' + name)

    sums = (DIST / 'M14LOCAL-SHA256SUMS.txt').read_text(encoding='utf-8').splitlines()
    require(sorted(sums) == sorted(record['sha256'] + '  ' + name
                                   for name, record in artifacts.items()), 'Checksum list mismatch')
    iso = pycdlib.PyCdlib()
    iso.open(str(DIST / (PREFIX + '.iso')))
    try:
        bios = io.BytesIO()
        esp = io.BytesIO()
        iso.get_file_from_iso_fp(bios, iso_path='/BIOS.IMG;1')
        iso.get_file_from_iso_fp(esp, iso_path='/EFI.IMG;1')
    finally:
        iso.close()
    require(bios.getvalue()[510:512] == b'\x55\xaa', 'BIOS signature')
    usb = (DIST / (PREFIX + '-usb.img')).read_bytes()
    require(usb[512:520] == b'EFI PART', 'Missing USB GPT')
    table = struct.unpack_from('<Q', usb, 512 + 72)[0] * 512
    first, last = struct.unpack_from('<QQ', usb, table + 32)
    fat = esp.getvalue()
    require(fat and fat == usb[first * 512:(last + 1) * 512], 'EFI partition mismatch')
    kernel = (DIST / (PREFIX + '-kernel.elf')).read_bytes()
    require(kernel.startswith(b'\x7fELF\x02') and kernel in fat, 'Missing live ELF64 kernel')
    init = struct.pack('<8sII32s', b'ENGINIT1', 48, 0, manifest['build_id'].encode())
    require(init in fat and b'BOOTX64 EFI' in fat, 'Missing build identity or EFI entry')
    return dict(commit=commit, build_id=manifest['build_id'], sources_checked=len(sources),
                artifacts_checked=len(artifacts), efi_bytes=len(fat),
                media={name: data for name, data in artifacts.items()
                       if name.endswith(('.iso', '.img', '-kernel.elf'))})


if __name__ == '__main__':
    print(json.dumps(verify(), indent=2))
