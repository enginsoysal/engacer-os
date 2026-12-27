"""Examine the vendor helper as data using 7-Zip, llvm-readobj, struct and the candidate header."""
from pathlib import Path
import tempfile,subprocess,sys,hashlib,struct,json,re,msilib
if not __debug__:raise RuntimeError('No -O')
w=Path(__file__).resolve().parent
def sha(x):return hashlib.sha256(x).hexdigest()
def result(*args):return subprocess.check_output(list(map(str,args))).decode().replace('\r\n','\n')
msi=Path(sys.argv[1]).resolve()
v=json.loads((w/'vendor-check.json').read_bytes())
assert sha(msi.read_bytes())==v['sha256']
db=msilib.OpenDatabase(str(msi),msilib.MSIDBOPEN_READONLY)
view=db.OpenView("SELECT Type,Source FROM CustomAction WHERE Action='RunInstallNoDir'")
view.Execute(None)
row=view.Fetch()
assert row.GetInteger(1)==3074 and row.GetString(2)=='WrappedExe' and not view.Fetch()
view.Close()
with tempfile.TemporaryDirectory() as tmp:
    t=Path(tmp)
    exe=t/'Binary.WrappedExe'
    result('C:/Program Files/7-Zip/7z.exe','x','-y',msi,'Binary.WrappedExe','-o'+tmp)
    b=exe.read_bytes()
    assert sha(b)=='a33f62ee551ff8308edee0eb4078a14e3190d6da230c735317b1f390662c1816'
    assert b[:2]==b'MZ'
    pe=struct.unpack_from('<I',b,60)[0]
    assert b[pe:pe+4]==b'PE\0\0'
    machine,nsec,opts,magic=struct.unpack_from('<HH12xH2xH',b,pe+4)
    assert (machine,nsec,magic)==(332,3,267)
    sec=pe+24+opts
    image,headers=struct.unpack_from('<II',b,pe+24+56)
    table=[]
    llvm=result('llvm-readobj','--sections',exe).replace(str(exe),exe.name).replace(exe.as_posix(),exe.name)
    llvm=llvm[llvm.index('Format:'):]
    (w/'sections.txt').write_bytes(llvm.encode())
    for i in range(nsec):
        name,size,rva,raw,offset,flags=struct.unpack_from('<8sIIII12xI',b,sec+40*i)
        name=name.rstrip(b'\0').decode()
        part=llvm.split('Name: '+name+' ')[1].split('  }')[0]
        assert ('(0x%X)'%flags) in part
        assert ('IMAGE_SCN_MEM_WRITE' in part)==bool(flags&0x80000000)
        assert ('IMAGE_SCN_MEM_EXECUTE' in part)==bool(flags&0x20000000)
        table.append(dict(name=name,size=size,rva=rva,rawSize=raw,offset=offset,flags=flags))
    result('clang','-D_CRT_SECURE_NO_WARNINGS','-Iinclude',w/'parse.c','-o',t/'parse.exe')
    parse=json.loads(result(t/'parse.exe',exe))
    assert parse['accepted']==0 and parse['firstFlags']==table[0]['flags'] and parse['lastRead']==sec
    state=dict(msi=v['sha256'],action='RunInstallNoDir',kind=3074,source='WrappedExe',sha256=sha(b),length=len(b),
        machine=machine,magic=magic,firstSection=sec,headers=headers,imageBytes=image,sections=table,
        candidateHeader=sha(Path('include/engine/winpe32_1410.h').read_bytes()),parser=parse)
    text=json.dumps(state,indent=2)+'\n'
    print(text)
    (w/'pe.json').write_bytes(text.encode())
