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
  unsigned admitted=win_pe32_parse1410(read_at,f,(unsigned)n,&layout);
  fclose(f);
  printf("%u\n",admitted);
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
    results=run(str(d/'check.exe'),'ordinary.exe','mixed.exe',*inputs).splitlines()
    print('Native format admission for ordinary, mixed, Firefox, Thunderbird:',results)
    assert results==['1','0','0','0']
    print('No application execution or installation tested.')
