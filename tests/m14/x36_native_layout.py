"""Host-only native image admission checks. No supplied executable runs."""
from pathlib import Path
import hashlib, subprocess, sys, tempfile
if not __debug__ or len(sys.argv)!=3:
    raise SystemExit('Pass the Firefox and Thunderbird Binary.WrappedExe files in that order')
root=Path(__file__).resolve().parents[2]
src=r'''
#include <engine/winpe32_1410.h>
#include <stdio.h>
static unsigned read_at(void *ctx,unsigned off,void *data,unsigned n){
 FILE *f=ctx;
 return fseek(f,off,SEEK_SET)||fread(data,1,n,f)!=n;
}
int main(int argc,char **argv){
 for(int i=1;i<argc;i++){
  FILE *f=fopen(argv[i],"rb");
  if(!f||fseek(f,0,SEEK_END))return 2;
  long n=ftell(f);
  win_pe32_image1410 layout;
  win_pe32_review36 detail;
  unsigned admitted=win_pe32_check36(read_at,f,(unsigned)n,&layout,0,&detail);
  if(admitted&&layout.headers>layout.section[0].raw)return 5;
  if(!admitted&&detail.mixed&&(layout.entry||layout.sections||layout.bytes))return 3;
  if(admitted!=win_pe32_parse1410(read_at,f,(unsigned)n,&layout))return 4;
  fclose(f);
  printf("%u %u %u %u\n",admitted,detail.sections,detail.mixed,detail.bytes);
 }
 return 0;
}
'''
inputs=[Path(a).resolve() for a in sys.argv[1:]]
with tempfile.TemporaryDirectory() as work:
    d=Path(work)
    (d/'check.c').write_text(src)
    (d/'sample.c').write_text('void entry(void){for(;;){}}')
    def run(*cmd):
        return subprocess.check_output(cmd,cwd=d,text=True)
    run('clang','-target','i686-pc-windows-msvc','-c','sample.c','-o','sample.obj')
    run('lld-link','/entry:entry','/nodefaultlib','/subsystem:console','/timestamp:0','/out:ordinary.exe','sample.obj')
    run('clang','-I',root/'include','-D_CRT_SECURE_NO_WARNINGS','check.c','-o','check.exe')
    data=bytearray((d/'ordinary.exe').read_bytes())
    off=int.from_bytes(data[60:64],'little')
    table=off+24+int.from_bytes(data[off+20:off+22],'little')
    assert data[table+39]&32 and not data[table+39]&128
    data[table+39]|=128
    (d/'mixed.exe').write_bytes(data)
    for f in inputs:
        with f.open('rb') as stream:
            print(hashlib.file_digest(stream,'sha256').hexdigest())
    # Independent byte offsets in the test fixture. Keep original input files untouched.
    def u32(b,start):
        return int.from_bytes(b[start:start+4],'little')
    def describe(b):
        nt=u32(b,60)
        count=int.from_bytes(b[nt+6:nt+8],'little')
        first=nt+24+int.from_bytes(b[nt+20:nt+22],'little')
        mixed=sum((b[first+i*40+39]&160)==160 for i in range(count))
        return count,mixed,u32(b,nt+80)
    normal=describe((d/'ordinary.exe').read_bytes())
    assert normal[1]==0 and describe(data)[1]==1
    # Invalid signature, missing section bytes, bad raw span and invalid entry.
    invalid=[]
    for label,field in [('signature',off),('raw',table+20),('entry',off+40)]:
        copy=bytearray(data)
        copy[field:field+4]=b'\xff'*4
        (d/label).write_bytes(copy)
        invalid.append(label)
    (d/'short').write_bytes(data[:table+39])
    invalid.append('short')
    # A bad directory after the mixed section must win over the policy diagnostic.
    corrupt=bytearray(data)
    corrupt[off+24+96:off+24+104]=bytes.fromhex('ffffff7f10000000')
    (d/'directory').write_bytes(corrupt)
    invalid.append('directory')
    # The first page may be padded in memory only. Do not copy the
    # section data twice or permit an overlap with real section headers.
    padded=bytearray((d/'ordinary.exe').read_bytes())
    padded.extend(bytes(4096-len(padded)))
    padded[off+84:off+88]=(4096).to_bytes(4,'little')
    (d/'padded').write_bytes(padded)
    for label,field,value in [('table-overlap',table+20,0),
                              ('virtual-overlap',table+12,0),
                              ('excess-headers',off+84,8192)]:
        copy=bytearray(padded)
        copy[field:field+4]=value.to_bytes(4,'little')
        (d/label).write_bytes(copy)
        invalid.append(label)
    expected=[(1,*normal),(1,*normal),(0,*describe(data))]+[(0,0,0,0)]*len(invalid)
    for f in inputs:
        with f.open('rb') as stream:
            fields=describe(stream.read(4096))
        assert fields[1]==2
        expected.append((0,*fields))
    files=['ordinary.exe','padded','mixed.exe',*invalid,*inputs]
    def check(exe):
        return [tuple(map(int,row.split())) for row in run(str(exe),*files).splitlines()]
    result=check(d/'check.exe')
    for f,row in zip(files,result):
        print(Path(f).name,*row)
    if result!=expected:
        raise RuntimeError((result,expected))
    source=(root/'include/engine/winpe32_1410.h').read_text()
    for title,old,new in [
        ('header copied twice','image->headers=required;', '(void)required;'),
        ('missing mixed detection','++mixed;', 'mixed+=0;'),
        ('first mixed only','++mixed;', 'mixed=1;'),
        ('stale executable layout','memset(image,0,sizeof(*image));\n  return 0;', 'return 0;'),
        ('ignored directory range','if(bytes&&(i==4?', 'if(!mixed&&bytes&&(i==4?'),
    ]:
        if source.count(old)!=1:
            raise RuntimeError(title)
        header=d/'engine/winpe32_1410.h'
        header.parent.mkdir(exist_ok=True)
        header.write_text(source.replace(old,new))
        run('clang','-I',d,'-I',root/'include','-D_CRT_SECURE_NO_WARNINGS','check.c','-o','trial.exe')
        try:
            changed=check(d/'trial.exe')
        except subprocess.CalledProcessError as e:
            if (title,e.returncode) not in [('stale executable layout',3),('header copied twice',5)]:
                raise
        else:
            if changed==expected:
                raise RuntimeError(title)
        print('detected',title)
    print('Host admission tests only. No application execution or installation tested.')
