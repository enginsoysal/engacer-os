"""Install the exact B06 preview and check two independent starts without an ISO."""
import hashlib
import json
import struct
import shutil
import tempfile
import sys
from pathlib import Path

sys.path.insert(0, str(Path.cwd() / 'tests/m14'))
import local_build
from lumen_qemu import DIST, ROOT, PREFIX, install, installed, require, shot, ui, verify


def main():
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    initial = verify()
    report = dict(initial)
    with tempfile.TemporaryDirectory() as tmp:
        duplicate = Path(tmp) / 'dist'
        shutil.copytree(DIST, duplicate)
        name = PREFIX + '.iso'
        with (duplicate / name).open('r+b') as image:
            image.seek(32768)
            old = image.read(1)[0]
            image.seek(32768)
            image.write(bytes([old ^ 1]))
        local_build.DIST = duplicate
        try:
            verify()
        except ValueError as exc:
            require(str(exc) == 'Artifact mismatch ' + name, str(exc))
            report['negative'] = dict(offset=32768, before=old, after=old ^ 1, rejection=str(exc))
        else:
            raise RuntimeError('Accepted changed ISO')
        finally:
            local_build.DIST = DIST
    work = ui.q.new_work('b06')
    disk = ui.q.sparse_disk(work / 'owned.img', 2 * 1024**3)
    out = ROOT / 'build/b06' / work.name
    out.mkdir(parents=True)
    print(out, flush=True)
    install(work, disk, out, report)
    read = ui.s.s.document
    settings = read(disk, '/System/Settings/setup.bin')
    accent, guide = struct.unpack_from('<II', settings, 32)
    require((accent, guide) == (0x087e78, 1), 'Wrong stock settings')
    calc = read(disk, '/Applications/Calculator/program.elf')
    require(calc.startswith(b'\x7fELF') and calc == (DIST / (PREFIX + '-calculator.elf')).read_bytes(),
            'Installed Calculator differs from compiled file')
    report.update(accent=hex(accent), guide=guide, calculator_sha256=hashlib.sha256(calc).hexdigest())
    try:
        installed(disk)
    except ValueError as exc:
        require(str(exc) == 'Accent or guide', str(exc))
        report['lumen_rejection'] = str(exc)
    else:
        raise RuntimeError('Stock desktop incorrectly passed as Lumen')
    report['boots'] = []
    for i in (1, 2):
        vm = ui.guest(work / f'cold{i}', disk, media='installed', ready='M7_DESKTOP_READY', ram=512)
        ui.s.normal_boot(vm)
        require(not any('.iso' in a.lower() or a == '-cdrom' for a in vm.args), 'ISO attached')
        with vm as guest:
            log = guest.log()
            require('M7_DESKTOP_READY build=' + report['build_id'] in log
                    and 'M6_INSTALLED_VOLUME' in log and 'M6_WIZARD_READY' not in log,
                    'Unexpected boot source or kernel')
            ui.Pointer(guest).drain()
            shot(guest, out, f'cold{i}')
            report['boots'].append([line for line in log.splitlines() if any(
                k in line for k in ('ENGINE_OS_KERNEL_ENTRY', 'M6_INSTALLED_VOLUME', 'M7_DESKTOP_READY'))])
    require(verify() == initial, 'Build changed during test')
    (out / 'qemu.json').write_bytes((json.dumps(report, indent=2) + '\n').encode())


if __name__ == '__main__':
    main()
