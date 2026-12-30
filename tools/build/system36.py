"""Link first-party PE system libraries and embed their exact bytes in the runtime."""
import re
from m1 import ROOT, command


def build(work, tools):
    out = work / 'system36'
    out.mkdir(exist_ok=True)
    for module in ('ntdll', 'kernel32', 'wsock32', 'ws2_32', 'rpcrt4'):
        link_module(out, tools, module)


def link_module(out, tools, module):
    source = ROOT / 'user/windows8'
    # Stable ordinals belong to this ABI. Append new entries instead of sorting them.
    rows = (source / f'{module}36.exports').read_text('ascii').splitlines()
    names, ordinals = [], []
    for i, line in enumerate(rows, 1):
        name, _, number = line.partition(' ')
        names.append(name)
        ordinals.append(int(number) if number else i)
    if len(set(ordinals)) != len(ordinals) or any(not 1 <= i <= 65535 for i in ordinals):
        raise ValueError('invalid native export ordinal')
    if not names or len(set(names)) != len(names) or not all(
            re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', name) for name in names):
        raise ValueError('invalid native export manifest')
    local = {'memcmp', 'memmove', 'memset', 'memcpy', 'RtlCompareMemory'} if module == 'ntdll' else set()
    if not local.issubset(names):
        raise ValueError('missing native byte operations')
    services = [n for n in names if n not in local]
    bridge = out / f'{module}-services.def'
    bridge.write_bytes(('LIBRARY engacer36.dll\nEXPORTS\n' +
                        ''.join('Eg_' + n + '\n' for n in services)).encode())
    command([tools['lld-link'], '/lib', '/machine:x64', '/def:' + str(bridge),
             '/out:' + str(out / f'{module}-services.lib')])
    # Tail transfer keeps stack arguments, result ABI and caller context intact.
    # Only this embedded image can import the private runtime services.
    asm = out / f'{module}.s'
    asm.write_bytes(('.text\n' + ''.join(
        f'.p2align 4\n.globl {n}\n{n}:\n jmpq *__imp_Eg_{n}(%rip)\n' for n in services)
        + '.section .rdata,"dr"\n.quad __ImageBase\n').encode())
    target = [tools['clang'], '--target=x86_64-pc-windows-msvc']
    command([*target, '-c', asm, '-o', out / f'{module}.obj'])
    objects = []
    if local:
        command([*target, '-std=c17', '-O2', '-Wall', '-Wextra', '-Werror',
                 '-ffreestanding', '-fno-builtin', '-fno-stack-protector',
                 '-c', source / 'ntdll36.c', '-o', out / 'native.obj'])
        objects.append(out / 'native.obj')
    exports = out / f'{module}.def'
    exports.write_bytes((f'LIBRARY {module}.dll\nEXPORTS\n' + ''.join(
        f'{n} @{i}\n' for i, n in zip(ordinals, names))).encode())
    dll = out / f'{module}.dll'
    command([tools['lld-link'], '/dll', '/noentry', '/nodefaultlib', '/timestamp:0',
             '/machine:x64', '/subsystem:windows', '/dynamicbase', '/nxcompat',
             '/def:' + str(exports), '/out:' + str(dll), *objects,
             out / f'{module}.obj', out / f'{module}-services.lib'])
    image = dll.read_bytes()
    (out / f'{module}36_image.inc').write_bytes(
        f'static const unsigned char {module}36_image[] = {{\n'.encode() +
        b''.join((','.join(map(str, image[i:i+24])) + ',\n').encode()
                 for i in range(0, len(image), 24)) + b'};\n')
