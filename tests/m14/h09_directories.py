"""Recheck stopped H08 disks and reject re-signed invalid directory entries on copies."""
import hashlib
import json
import struct
import sys
from pathlib import Path
from h08_trial import save, copy_sparse, require, read, catalog, sha
from fixture1 import StoppedDisk, library
from x10_msi_reference import reference, CMAKE_SHA, SEVEN, SEVEN_SHA
from x10_disk import verify_install


def run(base, package, output):
    ref = reference(package,CMAKE_SHA)
    require(ref['folders'] and not reference(SEVEN,SEVEN_SHA)['folders'], 'MSI folder selection')
    report = dict(folders=ref['folders'],valid={},negative={})
    for name in ('pair1','pair2','solo'):
        disk=Path((base/name/'disk').read_text())
        expected=json.loads((base/name/'observation.json').read_bytes())['disk_sha256']
        with disk.open('rb') as f:
            require(hashlib.file_digest(f,'sha256').hexdigest()==expected,'disk identity')
        report['valid'][name]=verify_install(disk,ref)
        print(name,report['valid'][name]['matched'],flush=True)
    key=ref['root']+'/product.bin'
    with disk.open('rb') as f:
        _,entries=catalog(f)
        raw=read(f,entries[key])
    pos=1024
    while pos<len(raw):
        kind,n=struct.unpack_from('<II',raw,pos)
        require(n>=8,'length')
        if kind==1 and struct.unpack_from('<I',raw,pos+304)[0]==8:
            break
        pos+=n
    require(pos<len(raw),'no directory')
    directory=raw[pos+8:pos+264].split(b'\0')[0].decode()
    lib=library()
    for label,offset,reason in [('size',296,'directory '+directory),('hash',264,'directory '+directory),
                                ('flag',304,'payload '+directory),('name',8,'directory invalid'),
                                ('missing',0,'ownership')]:
        altered=bytearray(raw)
        if label=='missing':
            del altered[pos:pos+n]
            for field,amount in [(12,n),(16,1),(20,1)]:
                struct.pack_into('<I',altered,field,struct.unpack_from('<I',raw,field)[0]-amount)
        elif label=='name':
            altered[pos+8:pos+264]=b'invalid'.ljust(256,b'\0')
        else:
            altered[pos+offset]^=1
        altered[72:104]=bytes(32)
        altered[72:104]=hashlib.sha256(altered).digest()
        work,clone,proof=copy_sparse(disk,'h09-directory')
        require(proof['clone_sha256']==expected and clone.resolve()!=disk.resolve(),'copy')
        vol=StoppedDisk(clone,lib)
        try:
            vol.put(key,bytes(altered))
        finally:
            vol.close()
        with clone.open('rb') as f:
            _,entries=catalog(f)
            require(read(f,entries[key])==altered,'write failed')
        try:
            verify_install(clone,ref)
        except ValueError as exc:
            require(str(exc)=='product.bin: '+reason,str(exc))
            report['negative'][label]=dict(error=str(exc),sha256=sha(altered),clone=proof)
            print(label,exc,flush=True)
        else:
            raise RuntimeError('accepted '+label)
        clone.unlink()
    with disk.open('rb') as f:
        require(hashlib.file_digest(f,'sha256').hexdigest()==expected,'source changed')
    save(output,report)


if __name__=='__main__':
    run(*map(Path,sys.argv[1:]))
