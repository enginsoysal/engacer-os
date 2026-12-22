"""QA-02. Mutate separate checked clones, never the VM disk or host volumes."""
from pathlib import Path
import hashlib
import json
import os
import sys

os.environ['ENGACER12_IMAGE'] = 'EngacerOS-M14LOCAL'
from x10_disk import catalog, read, require, verify_install
from x10_msi_reference import reference, SEVEN, SEVEN_SHA, sha
from x10_clone import copy_sparse
from x10_controls import check_trace
from fixture1 import StoppedDisk, library


def save(path, data):
    path.write_text(json.dumps(data, indent=2, sort_keys=True)+'\n', encoding='utf-8')


def run(folder):
    run_info = json.loads((folder/'run.json').read_bytes())
    build = 'bce91154683776a47000a65e6231605c'
    require(run_info['iso'] == '6cb0daf72802204b7c4645ac38a4b5ea45ab0536749f051b6011ca60fa9713ff'
            and run_info['msi'] == SEVEN_SHA, 'unexpected inputs')
    setup = (folder/'install.log').read_text(encoding='utf-8').splitlines()
    require('ENGINE_OS_KERNEL_ENTRY build='+build in setup and setup.count('M6_INSTALL_PASS') == 1,
            'OS installation')
    log = (folder/'guest.log').read_text(encoding='utf-8').splitlines()
    check_trace('MSI', log, [s for s in log if s.startswith(
        ('M7_DESKTOP_READY','M8_CPL3_CREATED','M8_JOB_'))], build, [1,2])
    source = Path((folder/'disk').read_text())
    with source.open('rb') as f:
        before = hashlib.file_digest(f, 'sha256').hexdigest()
    ref = reference(SEVEN, SEVEN_SHA)
    save(folder/'reference.json', ref)
    baseline = verify_install(source, ref)
    print(baseline, flush=True)
    root = ref['root'] + '/'
    with source.open('rb') as f:
        _, entries = catalog(f)
        def original(name):
            return read(f, entries[root+name])
        observed = {name:sha(original(name)) for name in ref['files']}
        save(folder/'observed.json', observed)
        a,b = sorted(p for p in ref['files'] if p.startswith('Lang/') and p.endswith('.txt'))[:2]
        x,y = original(a), original(b)
        require(x != y, 'identical swap inputs')
        exe = original('7z.exe')
        product = original('product.bin')
        cache = original('.EngacerMSI/source.msi')

    def altered(offset):
        # Preserve envelope integrity to exercise semantic checks.
        data = bytearray(product)
        data[offset] ^= 1
        data[72:104] = bytes(32)
        data[72:104] = hashlib.sha256(data).digest()
        return bytes(data)

    def registration(label, data, expected):
        return (label, {'product.bin':data}, ['product.bin: '+expected])

    cases = [
        registration('product', b'INVALID', 'header'),
        registration('owner', altered(151), 'owner'),
        registration('code', altered(105), 'ProductCode'),
        registration('generation', altered(921), 'generation'),
        registration('checksum', product[:-1]+bytes([product[-1]^1]), 'checksum'),
        registration('source', altered(40), 'source'),
        registration('payload_digest', altered(product.index(bytes.fromhex(sha(exe)))), 'payload 7z.exe'),
        ('cache', {'.EngacerMSI/source.msi':cache[:-1]+bytes([cache[-1]^1])}, ['cached MSI']),
        ('pending', {'.EngacerMSI/transaction.bin':product}, ['temporary .EngacerMSI/transaction.bin']),
        ('staging', {'.EngacerMSI/stage/left.tmp':b'left'}, ['temporary .EngacerMSI/stage/left.tmp']),
        ('swap', {a:y,b:x}, ['wrong content '+root+p for p in (a,b)]),
        ('changed_exe', {'7z.exe':exe[:-1]+bytes([exe[-1]^1])}, ['wrong content '+root+'7z.exe']),
    ]
    lib = library()
    report = dict(baseline=baseline, disk_sha256=before, cases={})
    for label, changes, errors in cases:
        work, disk, proof = copy_sparse(source,'x10-qa02-copy')
        require(proof['clone_sha256'] == before, 'wrong starting disk')
        require(disk.resolve() != source.resolve() and disk == work/'owned.img', 'unsafe clone')
        require(verify_install(disk, ref) == baseline, 'invalid initial clone')
        vol = StoppedDisk(disk, lib)
        try:
            for name,data in changes.items():
                vol.put(root+name, data)
        finally:
            vol.close()
        with disk.open('rb') as f:
            _, entries = catalog(f)
            for name,data in changes.items():
                require(read(f, entries[root+name]) == data, 'mutation not persisted ' + name)
        try:
            verify_install(disk, ref)
        except ValueError as exc:
            require(str(exc).splitlines() == errors, 'unexpected failure ' + str(exc))
            print(label, str(exc), flush=True)
            report['cases'][label] = dict(clone=proof, observed=str(exc),
                                          injected={k:sha(v) for k,v in changes.items()})
        else:
            raise RuntimeError('accepted ' + label)
        disk.unlink()
    require(verify_install(source, ref) == baseline, 'source changed')
    with source.open('rb') as f:
        require(hashlib.file_digest(f, 'sha256').hexdigest() == before, 'source disk changed')
    save(folder/'checks-h05.json', report)


if __name__ == '__main__':
    run(Path(sys.argv[1]))
