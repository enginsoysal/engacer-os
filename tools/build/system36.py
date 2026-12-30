"""Link first-party PE system libraries and embed their exact bytes in the runtime."""
import re
from m1 import ROOT, command


def build(work, tools):
    out = work / 'system36'
    out.mkdir(exist_ok=True)
    source = ROOT / 'user/windows8'
    # Stable ordinals belong to this ABI. Append new entries instead of sorting them.
    names = (source / 'ntdll36.exports').read_text('ascii').splitlines()
    if not names or len(set(names)) != len(names) or not all(
            re.fullmatch(r'[A-Za-z_][A-Za-z0-9_]*', name) for name in names):
        raise ValueError('invalid native export manifest')
    local = {'memcmp', 'memmove', 'memset', 'memcpy', 'RtlCompareMemory'}
    if not local.issubset(names):
        raise ValueError('missing native byte operations')
    services = [n for n in names if n not in local]
    bridge = out / 'engacer.def'
    bridge.write_bytes(('LIBRARY engacer36.dll\nEXPORTS\n' +
                        ''.join('Eg_' + n + '\n' for n in services)).encode())
    command([tools['lld-link'], '/lib', '/machine:x64', '/def:' + str(bridge),
             '/out:' + str(out / 'engacer.lib')])
    # Tail transfer keeps stack arguments, result ABI and caller context intact.
    # Only this embedded image can import the private runtime services.
    asm = out / 'services.s'
    asm.write_bytes(('.text\n' + ''.join(
        f'.p2align 4\n.globl {n}\n{n}:\n jmpq *__imp_Eg_{n}(%rip)\n' for n in services)
        + '.section .rdata,"dr"\n.quad __ImageBase\n').encode())
    target = [tools['clang'], '--target=x86_64-pc-windows-msvc']
    command([*target, '-c', asm, '-o', out / 'services.obj'])
    command([*target, '-std=c17', '-O2', '-Wall', '-Wextra', '-Werror',
             '-ffreestanding', '-fno-builtin', '-fno-stack-protector',
             '-c', source / 'ntdll36.c', '-o', out / 'native.obj'])
    exports = out / 'ntdll.def'
    exports.write_bytes(('LIBRARY ntdll.dll\nEXPORTS\n' + ''.join(
        f'{n} @{i}\n' for i, n in enumerate(names, 1))).encode())
    dll = out / 'ntdll.dll'
    command([tools['lld-link'], '/dll', '/noentry', '/nodefaultlib', '/timestamp:0',
             '/machine:x64', '/subsystem:windows', '/dynamicbase', '/nxcompat',
             '/def:' + str(exports), '/out:' + str(dll), out / 'native.obj',
             out / 'services.obj', out / 'engacer.lib'])
    image = dll.read_bytes()
    (out / 'ntdll36_image.inc').write_bytes(
        b'static const unsigned char ntdll36_image[] = {\n' +
        b''.join((','.join(map(str, image[i:i+24])) + ',\n').encode()
                 for i in range(0, len(image), 24)) + b'};\n')
