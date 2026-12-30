"""Host-only binary32/64 differential test against Windows UCRT. Requires Clang."""
import ctypes as c
import json
import math
from pathlib import Path
import random
import struct
import subprocess
import tempfile


def run(root):
    # Compile the actual freestanding implementation with only its bit helpers.
    helpers = (root / 'crt-float36.inc').read_text('utf8').split('static short crt_class36')[0]
    source = (root / 'crt-round36.inc').read_text('utf8').split('static double MS FP36 math_hypot36')[0]
    magnitude = (root / 'crt-math36.inc').read_text('utf8')
    magnitude = magnitude[magnitude.index('#define INF36'):magnitude.index('static double FP36 domain36')]
    content = '#include <stdint.h>\n#include <string.h>\n#define MS __declspec(dllexport)\n'
    content += helpers + magnitude + source.replace('static double MS ', 'double MS ').replace('static float MS ', 'float MS ')
    rng = random.Random(555)
    report = {}
    with tempfile.TemporaryDirectory() as work:
        path = Path(work)
        (path / 'trial.c').write_text(content, encoding='utf8')
        subprocess.run(['clang', '-O2', '-shared', '-ffp-contract=off', '-fuse-ld=lld',
                        'trial.c', '-o', 'trial.dll'], cwd=path, check=True)
        actual = c.CDLL(str(path / 'trial.dll'))
        expected = c.CDLL('ucrtbase')
        try:
            for name, kind, fmt in [('fma', c.c_double, 'd'), ('fmaf', c.c_float, 'f')]:
                guest, oracle = getattr(actual, 'math_' + name + '36'), getattr(expected, name)
                guest.argtypes = oracle.argtypes = [kind] * 3
                guest.restype = oracle.restype = kind
                tested = mismatches = 0
                first = None
                for i in range(60000):
                    args = [struct.unpack(fmt, rng.randbytes(c.sizeof(kind)))[0] for _ in range(3)]
                    if i % 2:
                        args[2] = -kind(args[0] * args[1]).value
                    if not all(map(math.isfinite, args)):
                        continue
                    tested += 1
                    got, want = guest(*args), oracle(*args)
                    if struct.pack(fmt, got) != struct.pack(fmt, want):
                        mismatches += 1
                        if first is None:
                            first = [v.hex() for v in [*args, got, want]]
                report[name] = dict(tested=tested, mismatches=mismatches, first=first)
        finally:
            import _ctypes
            _ctypes.FreeLibrary(actual._handle)
    print(json.dumps(report, sort_keys=True))
    if any(r['mismatches'] or r['tested'] < 40000 for r in report.values()):
        raise SystemExit(1)


if __name__ == '__main__':
    run(Path(__file__).resolve().parents[2] / 'user' / 'windows8')
