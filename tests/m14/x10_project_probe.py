"""Windows host control. Only build new, locally generated input, never archived evidence."""
from pathlib import Path
import secrets
import subprocess
import sys
import tempfile

from x10_project import project_files, require


def probe(cmake, make):
    token = 'Probe' + secrets.token_hex(8)
    with tempfile.TemporaryDirectory() as root:
        source = Path(root) / 'src'
        binary = Path(root) / 'out'
        source.mkdir()
        (source / 'CMakeLists.txt').write_text(
            'cmake_minimum_required(VERSION 3.20)\n'
            f'project({token} LANGUAGES NONE)\n'
            f'add_custom_target({token}Target ALL COMMAND "${{CMAKE_COMMAND}}" -E echo {token})\n')
        subprocess.run([cmake, '-G', 'MinGW Makefiles', '-S', source, '-B', binary,
                        '-DCMAKE_MAKE_PROGRAM:FILEPATH=' + make.as_posix()], check=True, timeout=60)
        project_files(token, (binary/'Makefile').read_bytes(), (binary/'CMakeCache.txt').read_bytes(),
                      source=source, binary=binary, command=cmake, tool=make)
        result = subprocess.run([cmake, '--build', binary, '--target', token+'Target'],
                                check=True, stdout=subprocess.PIPE, text=True, timeout=60)
        require(result.stdout.splitlines().count(token) == 1, 'missing or repeated target output')
        print(result.stdout.strip())


if __name__ == '__main__':
    for _ in range(2):
        probe(*(Path(arg).resolve(strict=True) for arg in sys.argv[1:]))
