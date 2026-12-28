"""Replay both observations. Default gate checks the specific ABI regression.
--windows additionally requires identical results to the recorded Windows host.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys


def require(condition, message):
    if not condition:
        raise SystemExit(message)


def replay(directory):
    for line in (directory / 'SHA256SUMS').read_text().splitlines():
        digest, name = line.split('  ', 1)
        file = (directory / name).resolve()
        require(file.is_relative_to(directory), name)
        require(hashlib.sha256(file.read_bytes()).hexdigest() == digest, name)
    subprocess.run([sys.executable, '-B', directory / 'verify.py'], check=True)
    return json.loads((directory / 'comparison.json').read_bytes())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--windows', action='store_true')
    args = parser.parse_args()
    base = Path(__file__).resolve().parent
    before, after = base / 'before', base / 'after'
    first, last = replay(before), replay(after)
    for name in ['challenge.bin', 'reference.json', 'vectors.json', 'probe.c',
                 'text32/fixtures.json', 'text64/fixtures.json', 'text64/report.bin']:
        require((before/name).read_bytes() == (after/name).read_bytes(), 'Changed ' + name)
    failures = first['x86_x64']
    require(len(failures) == 4 and all(
        d['name'].startswith('wc-cp1252-') and d['name'].endswith('-short')
        and d['actual'][:2] == d['reference'][:2] == [0, 122]
        and d['actual'][2] != d['reference'][2] and not d['different_bytes']
        for d in failures), 'Baseline did not reproduce the four flag differences')
    for key in ['x86_x64', 'x86_python', 'x64_python']:
        require(not last[key], 'Unresolved ' + key)
    print('Four short-buffer differences corrected. Same x64 output.')
    for key in ['x86_windows', 'x64_windows']:
        print(key, len(last[key]), 'rows differ from Windows')
    if args.windows:
        require(not last['x86_windows'] and not last['x64_windows'],
                'Windows equivalence failed')


if __name__ == '__main__':
    main()

