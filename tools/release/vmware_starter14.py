"""Package a fresh, isolated M14 stage VM; never opens an existing user VM."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import sys
import uuid
import zipfile

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/build'))
from m8 import privacy_input
spec=importlib.util.spec_from_file_location('starter11',ROOT/'tools/release/vmware_starter11.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)

def require_release_check(condition, message):
    if not condition:
        raise AssertionError(message)


def current_notices14():
    """Current source notices do not depend on retaining an old release ZIP."""
    text=('Engacer OS M14 third-party notices\n\n'
          'Original Engacer OS contributions: MIT; see LICENSE below.\n'
          'Source: https://github.com/enginsoysal/engacer-os\n'
          'Third-party components retain their own licenses and pinned provenance.\n'
          'Unicode simple-fold data uses Unicode-3.0, not a Windows NLS equivalence claim.\n\n')
    paths=['LICENSE','third_party/bearssl/LICENSE.txt','third_party/bearssl/provenance.json',
           'third_party/mozilla-ca/LICENSE.txt','third_party/mozilla-ca/README.md',
           'third_party/mozilla-ca/provenance.json','third_party/inter/OFL.txt',
           'third_party/miniz/LICENSE','third_party/7zip/LICENSE.txt',
           'third_party/libmspack/COPYING.LIB','third_party/unicode/LICENSE.txt',
           'third_party/unicode/provenance.json','third_party/musl-math/COPYRIGHT',
           'third_party/musl-math/provenance.json']
    for path in paths:text+='\n===== '+path+' =====\n\n'+(ROOT/path).read_text(encoding='utf-8')+'\n'
    return text

def main():
    import re
    parser=argparse.ArgumentParser();parser.add_argument('--stage',type=int,required=True,choices=range(1,16));parser.add_argument('--image-revision');args=parser.parse_args()
    stage_revision=f'stage{args.stage}'
    revision=args.image_revision or stage_revision
    if args.image_revision:
        if len(revision)>16 or not re.fullmatch(stage_revision+r'[a-z][a-z0-9]*',revision):
            parser.error('Choose an isolated revision of the selected M14 stage')
    else:
        if not (not (ROOT/f'evidence/M14/{args.stage}/publication-results.json').exists()):
            raise AssertionError('Published media are immutable')
    image=f'EngacerOS-M14{revision.upper()}'
    meta=json.loads((ROOT/f'dist/m14{revision}-build-manifest.json').read_text(encoding='utf-8'))
    if not (meta['qualification_scope']==f'M14-{revision.upper()}-VM-v1'):
        raise AssertionError('Validation failed at vmware_starter14.py:47')
    iso=ROOT/'dist'/(image+'.iso');require_release_check((hashlib.sha256(iso.read_bytes()).hexdigest()==meta['artifacts'][iso.name]['sha256']), 'Validation failed at vmware_starter14.py:48')
    folder=ROOT/f'build/m14-native/starter/{revision}'/uuid.uuid4().hex;folder.mkdir(parents=True)
    tool=Path('C:/Program Files/VMware/VMware Workstation/vmware-vdiskmanager.exe')
    subprocess.run([str(tool),'-c','-s','20GB','-a','ide','-t','0',str(folder/'EngacerOS.vmdk')],capture_output=True,check=True,timeout=60,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
    (folder/'EngacerOS.vmx').write_bytes(base.configuration(image).encode())
    shutil.copyfile(iso,folder/iso.name)
    for source,dest in [('LICENSE','LICENSE'),('third_party/inter/OFL.txt','Inter-OFL.txt'),('third_party/7zip/7z2606-src.tar.xz','7z2606-src.tar.xz'),('third_party/libmspack/COPYING.LIB','libmspack-LGPL-2.1.txt')]:shutil.copyfile(ROOT/source,folder/dest)
    if args.stage>=3:notices=current_notices14()
    else:
        with zipfile.ZipFile(ROOT/'dist/EngacerOS-M11FINAL-VMware.zip') as old:
            notices=old.read('EngacerOS/THIRD-PARTY-NOTICES.txt').decode('utf-8').replace('Engacer OS M11 third-party notices','Engacer OS M14 third-party notices',1)
    (folder/'THIRD-PARTY-NOTICES.txt').write_bytes(notices.encode())
    text=(f'ENGACER OS M14.{args.stage}\n\nExtract the complete ZIP into an ordinary local folder. Open EngacerOS.vmx.\nChoose I Copied It if asked. Start and follow the graphical installer.\nSelect the disk row, review erasure and install, then choose Restart to Engacer OS.\nThe matching ISO may remain connected. Keep the installed disk attached.\n\nA new blank growable 20-GiB SATA disk is included; it is not preinstalled.\n128 MiB RAM, two CPUs, UEFI, Secure Boot off. All shipped devices remain enabled.\nThe matching release guide states the exact tested stage scope and limitations.\nhttps://engaceros.brixcanvas.com/blog/documentation\nhttps://github.com/enginsoysal/engacer-os\n')
    (folder/'START-HERE.txt').write_bytes(text.encode())
    archive=ROOT/'dist'/(image+'-VMware.zip')
    with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as out:
        for file in sorted(folder.iterdir()):
            data=privacy_input(file.read_bytes());require_release_check((b'C:\\Users\\' not in data and b'C:/Users/' not in data), 'Validation failed at vmware_starter14.py:65')
            out.write(file,'EngacerOS/'+file.name)
    with zipfile.ZipFile(archive) as check:
        if not (check.testzip() is None):
            raise AssertionError('Validation failed at vmware_starter14.py:68')
        if not (check.read('EngacerOS/EngacerOS.vmx').decode()==base.configuration(image)):
            raise AssertionError('Validation failed at vmware_starter14.py:69')
        if not (hashlib.sha256(check.read('EngacerOS/'+iso.name)).hexdigest()==meta['artifacts'][iso.name]['sha256']):
            raise AssertionError('Validation failed at vmware_starter14.py:70')
    report=dict(passed=True,archive=archive.name,sha256=hashlib.sha256(archive.read_bytes()).hexdigest(),size=archive.stat().st_size,image=image,build_id=meta['build_id'],members=[p.name for p in sorted(folder.iterdir())],disk='new growable 20-GiB SATA; not preinstalled',firmware='UEFI, Secure Boot off',boot_order_forced=False,all_shipped_devices_enabled=True)
    (ROOT/f'dist/m14{revision}-starter-manifest.json').write_bytes((json.dumps(report,indent=2)+'\n').encode())
    print(json.dumps(report,indent=2))

if __name__=='__main__':main()
