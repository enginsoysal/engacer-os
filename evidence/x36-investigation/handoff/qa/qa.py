"""X36.9 independent HOST-only QA. From the Engacer source root run python -B path/to/qa.py."""
import hashlib,sys,subprocess,tempfile,os
from pathlib import Path
w=Path(__file__).resolve().parent
def sha(data):return hashlib.sha256(data).hexdigest()
def read(path):
    p=Path(path);raw=p.read_bytes()
    print(sha(raw),p.as_posix(),flush=True)
    return raw.decode().replace('\r\n','\n')
def cut(s,a,b):
    start=s.index(a)
    return s[start:s.index(b,start)]+'\n'
def line(s,key):return cut(s,key,'\n')
def k(name):return read('kernel/windows8/'+name)
proc=k('process.c');ops=k('process142.inc');stage=k('stage18.inc')
for n in ('windows8.h','wintxn147.h','winproduct147.h','winpe32_1410.h','storage/volume6.h','sha256.h'):
    read('include/engine/'+n)
units=['runtime/sha256.c','kernel/storage/volume6.c']
for path in units:read(path)
before=''.join(line(proc,n) for n in ('static unsigned length8(const char*s){','static int equal8(const char*a','static void copy8(char*out','static int prefix8(const char*p','static const v6_entry *find8(const char*p){','static unsigned exact8(const char*p','static unsigned memory_source8(void*c'))
before+=cut(k('path-core143.inc'),'static unsigned path_length143','static unsigned path_prefix143')

pr=k('protected143.inc')
before+=line(pr,'static unsigned protected_mkdir143')+line(pr,'static unsigned protected_prepare143')+k('hash-file8.inc')
before+=cut(proc,'static unsigned setup_scope_active1412(void){','#endif')
before+=cut(proc,'static unsigned app_generation1410(const char *root, unsigned reserve','typedef struct {\n uint64_t generation;\n char owner[65];').replace('#include "stage18.inc"',stage)
before+=cut(k('pe32_1410.inc'),'#include','static unsigned pe32_copy1410')
before+=cut(ops,'typedef struct {\n uint64_t magic,generation,drive_bytes;', 'static unsigned published_setup_path1412')
before+=cut(ops,'static unsigned setup_source_read1412','#endif')
before+=cut(ops,'static unsigned child_image142','static unsigned environment_validate143')
before+='static int64_t offer_dispatch(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e){switch(W8_SYS_OFFER18){\n'+line(proc,'case W8_SYS_OFFER18:')+'default:return -87;}}\n'
after=cut(ops,'static unsigned setup_image31','unsigned w8_capture_setup_update1412')
boundary=(w/'boundary.c').read_text()
body=boundary.replace('/* PRODUCTION_BEFORE */',before).replace('/* PRODUCTION_AFTER */',after)
tests=(w/'checks.c').read_text()
flags=['-std=c11','-O2','-Werror','-D_CRT_SECURE_NO_WARNINGS','-DENGINE_M7','-DENGINE_M8','-DENGINE_M11','-DENGINE_M14','-I',str(Path('include').resolve())]
package=bytes((17*i+i//31)%256 for i in range(10039))
owner=sha(b'/Users/Field\0{BB188DEB-1743-47C4-B383-F7C9F182C111}\0'+(84).to_bytes(8,'little'))
key=sha(owner.encode()+hashlib.sha256(package).digest())[:32]
tests=tests.replace('@OWNER@',owner).replace('@KEY@',key)
print('package',sha(package),'owner',owner,'setup directory ID',key)
changes=[
    ('wrong user','!equal8(stage18.user,user))return V6_INVALID;\n uint8_t seal','0)return V6_INVALID;\n uint8_t seal','deny'),
    ('replaced job','root_info142->job_id147!=job||','', 'deny'),
    ('changed arguments','memcmp(seal,stage18.seal,32)','0','deny'),
    ('changed package','memcmp(package,stage18.package,32)','0','deny'),
    ('changed payload','memcmp(digest,stage18.payload,32)','0','deny'),
    ('stale generation','gen-1!=stage18.generation','0','deny'),
    ('existing root','memcmp(seal,stage18.seal,32)||find8(stage18.root)||','memcmp(seal,stage18.seal,32)||','deny'),
    ('arguments','start_setup_args36(source,digest,package,&ticket,1,arguments)','start_setup_args36(source,digest,package,&ticket,1,"")','normal'),
    ('architecture','0,arguments&&i386?header.alias:0,i386','0,arguments&&i386?header.alias:0,0','normal'),
    ('alias','0,arguments&&i386?header.alias:0,i386','0,0,i386','normal'),
    ('digest','start_setup_args36(source,digest,package,&ticket,1,arguments)','start_setup_args36(source,digest,digest,&ticket,1,arguments)','normal'),
    ('stage cleanup','stage18.file[0]=0;\n  w8_drop18(job);','stage18.file[0]=0;','normal'),
    ('installer cleanup','if(!status&&setup_capture1412.wrapper36)status=v6_remove(m6_volume(),setup_capture1412.source);','','normal'),
    ('rollback','memcmp(digest,receipt->source_digest,sizeof(digest))','0','rollback'),
]
def run(cmd):
    subprocess.run(cmd,check=True,cwd=d,timeout=60)
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/'package.bin').write_bytes(package)
    (d/'fixture.c').write_text('int n=9;int *volatile p=&n;void start(void){*p=58;}')
    for arch,t in [('x86','i686'),('x64','x86_64')]:
        run(['clang','-target',t+'-pc-windows-msvc','-c','fixture.c','-o',arch+'.obj'])
        run(['lld-link','/entry:start','/subsystem:console','/nodefaultlib','/timestamp:0','/out:'+arch+'.exe',arch+'.obj'])
        print(arch,sha((d/(arch+'.exe')).read_bytes()))
    size=67108865
    with (d/'overlay.exe').open('wb') as f:
        f.write((d/'x86.exe').read_bytes())
        chunk=bytes(range(256))*4096
        while f.tell()<size:f.write(chunk[:size-f.tell()])
    overlay_hash=sha((d/'overlay.exe').read_bytes())
    print('PE32 plus inert overlay',size,overlay_hash,flush=True)
    objs=[]
    for unit in units:
        obj=Path(unit).stem+'.obj'
        run(['clang',*flags,'-c',str(Path(unit).resolve()),'-o',obj])
        objs.append(obj)
    for i,(wanted,old,new,group) in enumerate([(None,None,None,None),*changes]):
        if old is not None and body.count(old)!=1:raise RuntimeError(('mutation occurrence',wanted,body.count(old)))
        (d/'test.c').write_bytes(((body.replace(old,new) if old else body)+tests).encode())
        run(['clang',*flags,'test.c',*objs,'-o','test.exe'])
        p=subprocess.run([str(d/'test.exe')]+([group] if group else []),capture_output=True,text=True,cwd=d,timeout=180)
        if not i:
            print(p.stdout,flush=True)
            if p.returncode or 'ALL HOST CASES VERIFIED' not in p.stdout or 'Cached PE32 overlay bytes=67108865 sha256='+overlay_hash+' Installer.exe absent' not in p.stdout:raise RuntimeError(p.stderr)
        elif p.returncode!=1 or p.stderr.strip()!=wanted:raise RuntimeError((wanted,p.returncode,p.stdout[-128:],p.stderr))
        else:print("Rejected temporary mutation",i,wanted,repr(old),flush=True)
print('Host-only. Production V6 with RAM block adapter. No guest program executed.')

