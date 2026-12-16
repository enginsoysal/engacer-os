"""Optional B03 UEFI smoke test on the current checkout's local ISO."""
import importlib.util
from pathlib import Path
import time

from PIL import Image


def main():
    if not __debug__:
        raise RuntimeError('Run the QEMU harness with assertions enabled')
    root = Path.cwd()
    spec = importlib.util.spec_from_file_location('b03guest', root / 'tests/m6/vm.py')
    vm = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(vm)
    work = vm.new_work('b03')
    disk = work / 'owned.img'
    vm.sparse_disk(disk, 4 * 1024**3)
    out = root / 'build/b03' / work.name
    out.mkdir(parents=True)
    with vm.Guest(work / 'boot', disk, ram=512, cpus=2, extra=['-cpu', 'max,+rdrand'],
                  image_name='EngacerOS-M14LOCAL') as guest:
        time.sleep(2)
        guest.qmp('screendump', {'filename': str(out / 'setup.ppm')})
        with Image.open(out / 'setup.ppm') as image:
            image.save(out / 'setup.png')
        lines = [line for line in guest.log().splitlines()
                 if 'ENGINE_OS_KERNEL_ENTRY' in line or 'M6_WIZARD_READY' in line]
        (out / 'setup.txt').write_text('\n'.join(lines) + '\n', encoding='utf-8')
        print(*lines, out, sep='\n')


if __name__ == '__main__':
    main()
