"""Offline observation only. Read a stopped run and corroborate serial status and files."""
from pathlib import Path
import hashlib
import json
import re
import sys
import zlib
from h08_trial import terminal, save, MSI, CMAKE_SHA, sha, BUILD, require
from x10_disk import catalog, read, verify_install
from x10_msi_reference import reference


def inspect(out,ref,build=BUILD):
    row=json.loads((out/'result.json').read_bytes())
    require('closed' in row,'wait for stopped guest')
    disk=Path((out/'disk').read_text())
    raw=(out/'serial.log').read_bytes()
    text=raw.decode(errors='replace')
    offset=row.get('install_offset',len(raw))
    log=raw[offset:].decode(errors='replace')
    result=terminal(log)
    status=re.findall('M45_AHCI_CONTROLLER_QUARANTINED status=(0x[0-9a-f]+)',text)
    report=dict(log_sha256=sha(raw),reported=row.get('result'),serial_terminal=result,
                build_seen='M7_DESKTOP_READY build='+build in text,
                quarantine=[int(s,16) for s in status],staging_messages=log.count(
                    'Staging and checking original application files.'),lines=[
                    [i,s] for i,s in enumerate(text.splitlines(),1)
                    if s.startswith(('M45_AHCI','M142_ROOT_EXIT','M8_JOB_','M8_CPL3_CREATED'))])
    root=ref['root']+'/'
    with disk.open('rb') as f:
        report['disk_sha256']=hashlib.file_digest(f,'sha256').hexdigest()
        gen,entries=catalog(f)
        report.update(generation=gen,entries=len(entries),msi_unchanged=sha(read(f,entries[MSI]))==CMAKE_SHA)
        inventory={}
        for path,entry in entries.items():
            if entry[3]!=1 or not path.startswith(root):
                continue
            start,n,crc,_=entry
            f.seek(start)
            b=f.read(n)
            inventory[path[len(root):]]=dict(size=n,sha256=sha(b),crc_ok=len(b)==n and zlib.crc32(b)==crc)
    save(out/'files.json',inventory)
    expected=ref['files']
    present=set(expected).intersection(inventory)
    wrong=[p for p in sorted(present) if inventory[p]['sha256']!=expected[p]['sha256']]
    report.update(expected=len(expected),present_at_target=len(present),wrong=wrong,
                  bad_crc=[p for p,v in inventory.items() if not v['crc_ok']],
                  matched_at_target=len(present)-len(wrong),
                  staged=sum(p.startswith('.EngacerMSI/stage/') for p in inventory),
                  controls={p:p in inventory for p in ('product.bin','.EngacerMSI/source.msi',
                            '.EngacerMSI/transaction.bin','.EngacerMSI/finalize.bin')})
    if result and result['code']==0:
        try:
            report['verification']=verify_install(disk,ref)
        except Exception as exc:
            report['verification_error']=str(exc)[:800]
    save(out/'observation.json',report)
    print(out.name,{k:v for k,v in report.items() if k not in ('lines','wrong','verification','bad_crc')})
    require(result==row.get('result') and report['build_seen'] and report['msi_unchanged'],'observation discrepancy')


if __name__=='__main__':
    ref=reference(sys.argv[1],CMAKE_SHA)
    require(len(ref['files'])==9115,'incomplete MSI reference')
    for folder in sys.argv[2:]:
        inspect(Path(folder),ref)
