"""Exercise the actual local build entry point in a disposable Git repository."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]


def exercise(work):
    repo = work / 'checkout'
    archive = work / 'inputs.zip'
    subprocess.run(['git', 'archive', '--format=zip', '-o', archive, 'HEAD', '.gitattributes',
                    'boot', 'kernel', 'runtime', 'user', 'include', 'third_party', 'distros',
                    'tools/build', 'tools/design', 'tools/requirements*.txt',
                    'tools/toolchain-lock.json', 'tools/security-toolchain.json'], cwd=ROOT, check=True)
    with zipfile.ZipFile(archive) as z:
        z.extractall(repo)
    for args in (['init', '-q'], ['config', 'core.autocrlf', 'false'], ['add', '.'],
                 ['-c', 'user.name=Build', '-c', 'user.email=build@example.invalid',
                  'commit', '-qm', 'Isolated build inputs']):
        subprocess.run(['git', *args], cwd=repo, check=True)
    report = []
    lumen = 'distros/lumen.json'

    def run(label, expected=None, *, profile=None, change=None, env=None, optimized=False):
        command = [sys.executable, *(['-O'] if optimized else []), 'tools/build/m14_local.py']
        if profile:
            command.extend(['--profile', profile])
        if not expected:
            command.append('--check')
        if change:
            name, mutate = change
            path = repo / name
            before = path.read_bytes() if path.exists() else None
            after = mutate(before)
            if before == after:
                raise RuntimeError('Ineffective mutation ' + label)
            if after is None:
                path.unlink()
            else:
                path.write_bytes(after)
        try:
            result = subprocess.run(command, cwd=repo, env=env, capture_output=True, text=True, timeout=60)
        finally:
            if change:
                if before is None:
                    path.unlink()
                else:
                    path.write_bytes(before)
        if (repo / 'dist').exists() or (repo / 'build').exists():
            raise RuntimeError(label + ' created build outputs')
        if expected:
            if result.returncode != 1 or not result.stderr.startswith(expected) or result.stdout:
                raise RuntimeError(f'{label} wrong rejection {result.returncode} {result.stderr}')
            observation = result.stderr.strip()
        else:
            result.check_returncode()
            observation = json.loads(result.stdout)['profile']
            if observation != ('lumen' if profile else 'engacer'):
                raise RuntimeError('Wrong profile')
        report.append(dict(test=label, exit_code=result.returncode, observation=observation))

    run('stock')
    run('second distribution', profile=lumen)
    (work / 'clang.exe').write_bytes(b'Not the pinned compiler')
    run('wrong compiler bytes', 'host check failed: Pinned clang missing or changed',
        env=dict(os.environ, PATH=str(work) + os.pathsep + os.environ['PATH']))
    run('incorrect version pin', 'host check failed: Expected Pillow 0.0.0',
        change=('tools/requirements-desktop.txt', lambda b: b.replace(b'Pillow==12.3.0', b'Pillow==0.0.0')))
    changed = 'source check failed: Build bytes differ from commit (including line endings): '
    kernel = 'kernel/windows8/process.c'
    run('changed kernel with Python optimizations', changed + kernel,
        change=(kernel, lambda b: b + b'\n/* regression */\n'), optimized=True)
    run('deleted kernel', 'source check failed: Missing or nonregular input ' + kernel,
        change=(kernel, lambda b: None))
    run('untracked source', 'source check failed: Uncommitted build input: kernel/extra.c',
        change=('kernel/extra.c', lambda _: b'int extra;\n'))
    run('modified distribution payload', changed + 'distros/lumen/Welcome.txt', profile=lumen,
        change=('distros/lumen/Welcome.txt', lambda b: b + b'!'))
    for label, key, value, reason in [
            ('invalid color', 'accent', '#gggggg', 'Invalid distribution ID or colour'),
            ('duplicate target', 'files', json.loads((repo / lumen).read_bytes())['files'] * 2, 'Duplicate file target'),
            ('unknown app', 'desktop', dict(json.loads((repo / lumen).read_bytes())['desktop'],
                                            applications=['unknown']), 'Invalid native application selection')]:
        run(label, 'profile check failed: ' + reason, profile=lumen,
            change=(lumen, lambda b: json.dumps({**json.loads(b), key: value}).encode()))
    run('restored stock')
    run('restored Lumen', profile=lumen)
    return report


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        print(json.dumps(exercise(Path(tmp)), indent=2))
