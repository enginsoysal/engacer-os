"""Run against H10 and H09b/reinstalled. Only edit temporary evidence copies."""
import json
from pathlib import Path
import shutil
import sys
import tempfile

from h10_compare import compare, load, reject, require


def exercise(root, recovered, source):
    path = source / 'result.json'
    original = path.read_bytes()
    for name, reason in [
        ('failure', 'installation missing or failed'),
        ('unclosed', 'installation missing or failed'),
        ('exit', 'installation process mismatch'),
        ('pid', 'installation process mismatch'),
        ('boolean', 'installation process mismatch'),
        ('clone', 'installation clone'),
        ('source', 'installation clone'),
    ]:
        row = json.loads(original)
        if name == 'failure':
            row = dict(inputs=row['inputs'], error='installation failed')
        elif name == 'unclosed':
            del row['closed']
        elif name == 'exit':
            row['result']['code'] = 1
        elif name == 'pid':
            row['result']['pid'] += 1
        elif name == 'boolean':
            row['result']['code'] = False
        else:
            row['clone'][name + '_sha256'] = '0' * 64
        try:
            path.write_text(json.dumps(row), encoding='utf8')
            require(load(path) != json.loads(original) or
                    (name == 'boolean' and load(path)['result']['code'] is False), 'mutation')
            reject(lambda: compare(root, recovered), reason)
            print(source.name, name, 'rejected', reason, flush=True)
        finally:
            path.write_bytes(original)
    compare(root, recovered)
    print(source.name, 'restored', flush=True)


def run(h10, reinstall):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp) / 'h10'
        recovered = Path(tmp) / 'reinstalled'
        shutil.copytree(h10, root)
        shutil.copytree(reinstall, recovered)
        shutil.copytree(reinstall.parent / 'recovered', recovered.parent / 'recovered')
        compare(root, recovered)
        for source in (root / 'install', recovered):
            exercise(root, recovered, source)


if __name__ == '__main__':
    run(*map(Path, sys.argv[1:]))
