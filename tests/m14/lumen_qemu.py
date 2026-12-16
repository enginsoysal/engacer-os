"""Install the local Lumen image and check two separate disk-only QEMU starts."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import string
import struct
import sys

from PIL import Image

from local_build import ROOT, DIST, PREFIX, verify, require

os.environ['ENGACER12_IMAGE'] = PREFIX
sys.path[:0] = [str(ROOT / 'tests/m12'), str(ROOT / 'tests/m13')]
import taskbar_observe as desktop
from taskbar_observe import ui
os.environ['ENGACER11_DISMISS_GUIDE'] = '0'


def wizard(guest, pointer, action):
    count = ui.integer(guest, 'controls')
    raw = ui.memory(guest, ui.symbol('buttons', 480)[0], count * 20)
    buttons = [row for row in struct.iter_unpack('<5I', raw) if row[-1] == action]
    require(len(buttons) == 1, (action, buttons))
    x, y, w, h, _ = buttons[0]
    pointer.logical(x + w // 2, y + h // 2)


def shot(guest, out, name):
    ppm = out / (name + '.ppm')
    guest.qmp('screendump', {'filename': str(ppm)})
    with Image.open(ppm) as image:
        image.save(out / (name + '.png'))
    print(name, flush=True)


def installed(disk):
    def read(path):
        return ui.s.s.document(disk, path)
    setup = read('/System/Settings/setup.bin')
    require(setup[:32].split(b'\0')[0] == b'Owner', 'Account')
    require(struct.unpack_from('<II', setup, 32) == (0x9caeff, 1), 'Accent or guide')
    appearance = read('/System/Settings/appearance11-Owner.bin')
    magic, version, accent, dark, scale, wallpaper, pattern = struct.unpack_from('<7I', appearance)
    require((magic, version, accent, dark, wallpaper, pattern) ==
            (0x41313145, 1, 0x9caeff, 1, 0x182039, 0), 'Unexpected theme')
    guide = read('/Users/Owner/Documents/Welcome.txt')
    require(guide == (ROOT / 'distros/lumen/Welcome.txt').read_bytes(), 'Guide mismatch')
    calendar = read('/Applications/Calendar/program.elf')
    require(calendar.startswith(b'\x7fELF') and calendar == (DIST / (PREFIX + '-calendar.elf')).read_bytes(),
            'Calendar binary mismatch')
    calc = '/Applications/Calculator/program.elf'
    try:
        read(calc)
    except AssertionError as error:
        if str(error) != 'Expected persistent file not found: ' + calc:
            raise
    else:
        raise AssertionError('Calculator unexpectedly installed')
    return dict(accent=hex(accent), dark=dark, wallpaper=hex(wallpaper), scale=scale,
                welcome_sha256=hashlib.sha256(guide).hexdigest(),
                calendar_sha256=hashlib.sha256(calendar).hexdigest(), calculator_absent=calc)


def note_path(guest):
    slot = next(row['slot'] for row in desktop.records(guest) if row['app'] == 9)
    address, size = ui.symbol('apps', installed=True)
    data = ui.memory(guest, address + slot * (size // 8), size // 8)
    match = re.search(rb'(/Users/Owner/AppData/Calendar/\d{4}-\d{2}-\d{2}\.txt)\x00', data)
    require(match, 'Missing Calendar note path')
    return match[1].decode()


def install(work, disk, out, report):
    with ui.guest(work / 'install', disk, media='iso', ready='M6_WIZARD_READY', ram=512) as g:
        p = ui.Pointer(g)
        p.drain()
        shot(g, out, '01-setup')
        for action in (2, 50011, 2, 100, 2):
            wizard(g, p, action)
        shot(g, out, '02-apps')
        wizard(g, p, 2)
        shot(g, out, '03-style')
        wizard(g, p, 2)
        shot(g, out, '04-review')
        at = len(g.log())
        wizard(g, p, 2)
        g.wait('M6_INSTALL_PASS', at, 300)
        p.drain()
        shot(g, out, '05-installed')
        report['install'] = [s for s in g.log().splitlines() if
                             'ENGINE_OS_KERNEL_ENTRY' in s or 'M6_INSTALL_PASS' in s]


def main():
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--stock-control', action='store_true',
                        help='Install stock media and require the Lumen disk check to reject it')
    args = parser.parse_args()
    report = verify()
    meta = json.loads(ui.manifest_path12().read_bytes())
    if args.stock_control:
        require(meta['distribution']['id'] == 'engacer', 'Expected the stock desktop')
        work = ui.q.new_work('b04-control')
        disk = ui.q.sparse_disk(work / 'owned.img', 2 * 1024**3)
        out = ROOT / 'build/b04-control' / work.name
        out.mkdir(parents=True)
        print(out, flush=True)
        install(work, disk, out, report)
        settings = ui.s.s.document(disk, '/System/Settings/setup.bin')
        accent, guide = struct.unpack_from('<II', settings, 32)
        calc = ui.s.s.document(disk, '/Applications/Calculator/program.elf')
        require(accent == 0x087e78 and guide == 1 and calc.startswith(b'\x7fELF'), 'Stock defaults')
        report.update(accent=hex(accent), guide=guide, calculator_sha256=hashlib.sha256(calc).hexdigest())
        try:
            installed(disk)
        except ValueError as error:
            require(str(error) == 'Accent or guide', str(error))
            report['control_refusal'] = str(error)
        else:
            raise AssertionError('Stock install passed as Lumen')
        (out / 'stock.json').write_bytes((json.dumps(report, indent=2) + '\n').encode())
        print('PASS stock control', report['control_refusal'])
        return
    require(meta['distribution']['id'] == 'lumen', 'Wrong profile identity')
    profile = json.loads((ROOT / 'distros/lumen.json').read_bytes())
    require(all(meta['distribution'].get(k) == v for k, v in profile.items()), 'Wrong profile')
    work = ui.q.new_work('b04')
    disk = ui.q.sparse_disk(work / 'owned.img', 2 * 1024**3)
    out = ROOT / 'build/b04' / work.name
    out.mkdir(parents=True)
    print(out, flush=True)
    report['profile'] = profile['id']
    report['boots'] = []
    install(work, disk, out, report)
    report['disk'] = installed(disk)
    note = 'lumen ' + ''.join(secrets.choice(string.ascii_lowercase) for _ in range(10))
    for index in (1, 2):
        vm = ui.guest(work / f'cold{index}', disk, media='installed',
                      ready='M7_DESKTOP_READY', ram=512)
        ui.s.normal_boot(vm)
        require(not any('.iso' in a.lower() or a == '-cdrom' for a in vm.args), 'ISO attached')
        with vm as g:
            require('M7_DESKTOP_READY build=' + report['build_id'] in g.log()
                    and 'M6_INSTALLED_VOLUME' in g.log() and 'M6_WIZARD_READY' not in g.log(),
                    'Unexpected boot source or kernel')
            p = ui.Pointer(g)
            p.drain()
            require(bool(desktop.c.flag(g, 'guide_open11')) == (index == 1), 'First run state')
            report['boots'].append([s for s in g.log().splitlines() if any(
                k in s for k in ('M7_DESKTOP_READY', 'M6_INSTALLED_VOLUME', 'M115_FIRST_START_GUIDE'))])
            if index == 1:
                shot(g, out, '06-welcome')
                desktop.c.key(g, 'esc')
                desktop.close_all(g, p)
                shot(g, out, '07-desktop')
                desktop.s.search(g, p, 'calculator')
                rows = desktop.s.results(g) if desktop.c.flag(g, 'start_result_count11') else []
                require(not rows, ('Unexpected Calculator results', rows))
                report['calculator_search'] = rows
                shot(g, out, '08-no-calculator')
                desktop.c.key(g, 'esc')
            else:
                desktop.close_all(g, p)
            desktop.launch(g, p, 'calendar', 9)
            selected = note_path(g)
            if index == 1:
                path = selected
                desktop.c.type_text(g, note)
                p.desktop(10052, True)
                p.drain()
                shot(g, out, '09-saved')
            else:
                require(selected == path, 'Calendar date changed during test')
                shot(g, out, '10-reopened')
        require(ui.s.s.document(disk, path) == note.encode(), 'Saved note readback')
        require(installed(disk) == report['disk'], 'Installed defaults changed')
    report.update(note=note, note_path=path, screenshots={
        p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.glob('*.png'))})
    (out / 'results.json').write_bytes((json.dumps(report, indent=2) + '\n').encode())
    print('PASS', path, note)


if __name__ == '__main__':
    main()
