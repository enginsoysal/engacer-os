"""Host unit test: compile X19's actual sidecar guard and lookup against a V6 catalog."""
from pathlib import Path
import tempfile,subprocess,hashlib,json,sys
w=Path(__file__).resolve().parent
if not __debug__:raise RuntimeError('No -O')
paths=['kernel/windows8/process.c','include/engine/storage/volume6.h']
commit=subprocess.check_output(['git','rev-parse','HEAD'],text=True).strip()
for f in paths:assert Path(f).read_bytes()==subprocess.check_output(['git','show',commit+':'+f])
source=Path(paths[0]).read_text()
def single(prefix):
    line,=[v for v in source.splitlines() if v.startswith(prefix)]
    return line
at=source.index('if(child19->msi_child19){',source.index('case W8_SYS_FILE_OP143:'))
guard=source[at:source.index('#endif',at)]
body="""#include <engine/storage/volume6.h>
static v6_volume volume;
static v6_volume *m6_volume(void){return &volume;}
int memcmp(const void *p,const void *q,unsigned long long n){
 const unsigned char *a=p,*b=q;while(n--){if(*a!=*b)return *a-*b;a++;b++;}return 0;
}
"""+'\n'.join(single(x) for x in ('static unsigned length8(const char*s){','static int equal8(const char*a,','static const v6_entry *find8('))+"""
struct child {unsigned msi_child19;};
__declspec(dllexport) int metadata(const char *source,const char *path,const char *present,unsigned child){
 struct {const char *source;} input8={source};
 struct child obj={child},*child19=&obj;
 v6_entry *file=volume.entries+V6_ENTRIES-1;
 file->kind=present[0]!=0;
 unsigned n=0;
 while((file->path[n]=present[n]))++n;
""" +guard+"""
 return 999; /* guard did not handle this path */
}
"""
worker="""
import ctypes,sys,json
f=ctypes.CDLL(sys.argv[1]).metadata
f.argtypes=[ctypes.c_char_p]*3+[ctypes.c_uint]
f.restype=ctypes.c_int
src=b'/Applications/Windows/{99887766-0000-0000-0000-123456789012}/.EngacerMSI/stage/action.exe'
dep=src+b'.deps'
args=[(dep,b'',1),(dep,dep,1),(dep,dep+b'1',1),(dep+b'1',dep,1),(dep,dep,0),(src+b'.DEPS',dep,1),(dep,src,1)]
print(json.dumps([f(src,*a) for a in args]))
"""
results={}
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    for name,value in [('repo',body),('always_missing',body.replace('?-5:-2','?-2:-2')),('always_denied',body.replace('?-5:-2','?-5:-5'))]:
        (p/'test.c').write_text(value)
        subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-Iinclude','-DENGINE_M14','-ffreestanding','-fno-builtin','-fno-stack-protector','-O1','-c',p/'test.c','-o',p/'test.obj'],check=True)
        subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(p/'test.dll'),p/'test.obj'],check=True)
        results[name]=json.loads(subprocess.check_output([sys.executable,'-c',worker,p/'test.dll']))
expected=[-2,-5,-2,999,999,999,-2]
assert results['repo']==expected
assert results['always_missing']==[-2,-2,-2,999,999,999,-2]
assert results['always_denied']==[-5,-5,-5,999,999,999,-5]
report=dict(commit=commit,sources={f:hashlib.sha256(Path(f).read_bytes()).hexdigest() for f in paths},
            cases=['absent','exact entry','different entry','longer request','ordinary child','uppercase suffix','only exe present'],
            fallthrough=999,expected=expected,observed=results)
print(json.dumps(report,indent=2))
(w/'sidecar.json').write_text(json.dumps(report,indent=2)+'\n')
