"""Independent X10 output and mutation checks. Run after the QEMU phases."""
import hashlib
import json
from pathlib import Path
import re
import sys


from x10_project import project_files, require


def check_trace(name, lines, summary, build, commands, *, child=False, failed=False):
    prefixes = ('M7_DESKTOP_READY', 'M8_CPL3_CREATED', 'M8_JOB_')
    events = [s for s in lines if s.startswith(prefixes + ('M142_CHILD_', 'M142_ROOT_EXIT'))]
    job = 'M8_JOB_FAILED' if failed else 'M8_JOB_DONE'
    sequence = ['M8_CPL3_CREATED']
    if child:
        sequence += ['M142_CHILD_CREATED', 'M142_CHILD_EXIT']
    sequence += ['M142_ROOT_EXIT', job]
    require([s.split()[0] for s in events] == ['M7_DESKTOP_READY'] + sequence * len(commands),
            name + ' process order')
    require(events.pop(0) == 'M7_DESKTOP_READY build=' + build, name + ' build')

    def created(kind):
        match = re.fullmatch(kind + f' command={command:#018x} pid=(0x[0-9a-f]{{16}})', events.pop(0))
        require(match and int(match[1], 16), name + ' invalid pid or command')
        return match[1]

    code = f' code={int(failed):#018x}'
    pid = None
    for command in commands:
        root = created('M8_CPL3_CREATED')
        if child:
            pid = created('M142_CHILD_CREATED')
            require(pid != root, name + ' child pid')
            require(events.pop(0) == 'M142_CHILD_EXIT pid=' + pid + code, name + ' child exit')
        require(events.pop(0) == 'M142_ROOT_EXIT pid=' + root + code, name + ' root exit')
        require(events.pop(0) == job + code, name + ' status')
    require(summary == [s for s in lines if s.startswith(prefixes)], name + ' trace')
    return pid


def check_install(folder, original, row):
    require(original.get('install') == ['ENGINE_OS_KERNEL_ENTRY build=' + original['build_id'],
                                        'M6_INSTALL_PASS'], 'OS installation')
    require('error' not in row and row.get('install_output'), 'installation missing or failed')
    require(row.get('sha256') == '0041a25845bc8c399b42d20f836616cb0b7020a8605348c089563bbc0c023356',
            'wrong CMake MSI')
    require(12003 in row.get('buttons', []) and
            'Selected original files: 9115 ' in row.get('output', ''), 'MSI review')
    require(re.search(r'^MSI verification thread cycles: [1-9]\d*$', row['install_output'], re.M),
            'installation verification')
    review = (folder / 'cmake.txt').read_text().splitlines()
    full = (folder / 'cmake-install.txt').read_text().splitlines()
    require(full[:len(review)] == review, 'installation review continuity')
    suffix = full[len(review):]
    require(any(s.startswith('M8_CPL3_CREATED command=0x0000000000000002 pid=') for s in suffix)
            and 'M8_PROGRESS percent=0x0000000000000064 Application files, registry values and shortcuts were installed and verified.' in suffix,
            'installation incomplete')
    check_trace('review', review, row.get('review'), row['build_id'], [1])
    check_trace('installation', full, row.get('install_log'), row['build_id'], [1, 2])


def generation(row):
    match = re.fullmatch(
        r'cmake_minimum_required\(VERSION 3\.20\)\n'
        r'project\((Probe[0-9a-f]{16}) LANGUAGES NONE\)\n'
        r'add_custom_target\(\1Target ALL COMMAND "\$\{CMAKE_COMMAND\}" -E echo \1\)\n',
        row.get('project', ''))
    require(match, 'project definition')
    require(row.get('make_tool') == '871a26336889f43cb0b980a2d175f029e2e49958870976f7fd262218673c99d2',
            'make tool')
    output = row.get('output', '').splitlines()
    require(len(output) >= 4 and any(s.startswith('Mapped PE image: cmake.exe ') for s in output)
            and not any(re.search('generation failed|CMake Error|configuring incomplete', s, re.I)
                        for s in output)
            and re.fullmatch(r'-- Configuring done \(\d+(\.\d+)?s\)', output[-3])
            and re.fullmatch(r'-- Generating done \(\d+(\.\d+)?s\)', output[-2])
            and output[-1] == '-- Build files have been written to: C:/Users/Owner/Documents/result',
            'generation output')
    return match[1]


def check(folder):
    def load(name):
        return json.loads((folder / (name + '.json')).read_bytes())
    original = load('results')
    for phase in ('cmake', 'generate', 'api', 'refusal'):
        row = load(phase)
        for key in ('commit', 'media', 'build_id'):
            require(row[key] == original[key], phase + ' identity')
    check_install(folder, original, load('cmake'))
    installed = load('installed')
    require(installed['matched'] == 9115, 'payload count')
    require(installed['executable'] == '0c723a8c556113b61cc6b764cfce999783c6a9e4e6f2fd91e45576c58429d392', 'original exe')
    hashes = set()
    for phase in ('generate', 'api', 'refusal'):
        require(load(phase)['installed'] == installed, phase + ' install')
        clone = load(phase + '-clone')
        require(re.fullmatch('[0-9a-f]{64}', clone.get('source_sha256', ''))
                and clone['source_sha256'] == clone.get('clone_sha256'), phase + ' disk clone')
        hashes.add(clone['source_sha256'])
    require(len(hashes) == 1, 'different source disks')
    failure = load('refusal')
    require('Unavailable on call: kernel32.dll!UnavailableProbeOperation' in failure['error']
            and 'Required Windows API is unavailable' in failure['error']
            and any(line.startswith('M8_JOB_FAILED') for line in failure['trace']), 'refusal')
    for phase in ('api', 'refusal', 'generate'):
        receipt = load(phase)
        require(phase == 'refusal' or 'error' not in receipt, phase + ' error')
        path = folder / ('cold.txt' if phase == 'generate' else phase + '.txt')
        pid = check_trace(phase, path.read_text().splitlines(), receipt.get('trace'),
                          original['build_id'], [3], child=phase == 'generate',
                          failed=phase == 'refusal')
        if phase == 'generate':
            child_pid = pid
    row = load('generate')
    token = generation(row)
    make, cache = [(folder / name).read_bytes() for name in ('Makefile', 'CMakeCache.txt')]
    project_files(token, make, cache)
    for name, data in [('Makefile', make), ('CMakeCache.txt', cache)]:
        require(hashlib.sha256(data).hexdigest() == row[name], name + ' digest')
    rejected = {}
    for case, m, c in [
        ('missing rule', make.replace(b'Target: cmake_check_build_system', b'Target: wrong'), cache),
        ('stale project', make, cache.replace(token.encode(), b'OldProject')),
        ('wrong generator', make, cache.replace(b'MinGW Makefiles', b'Ninja')),
        ('empty output', b'', b'')]:
        try:
            project_files(token, m, c)
        except ValueError as exc:
            rejected[case] = str(exc)
        else:
            raise ValueError('mutation accepted: ' + case)
    return dict(commit=original['commit'], build_id=original['build_id'], token=token,
                disk_sha256=hashes.pop(), child=child_pid, mutations_rejected=rejected)


if __name__ == '__main__':
    folder = Path(sys.argv[1])
    print(json.dumps(check(folder), indent=2))
