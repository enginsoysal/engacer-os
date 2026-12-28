"""Host test of the actual i386 adapter. Simulate grants, memory and storage.
The simulated commit checks propagation of a storage failure, not disk persistence.
"""
from pathlib import Path
import subprocess
import tempfile

adapter = Path("kernel/windows8/pe32_filetime36.inc").read_text()
prefix = r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct {unsigned access,object; const char *path;} file8;
typedef struct {unsigned attributes;uint64_t times[3];} metadata;
typedef struct {metadata metadata;} file_object143;
typedef struct {unsigned attributes;uint64_t time[3];} w8_file_info;
static file8 files8[]={{0,0,""},{26,0,"p"}};
static file_object143 file={{2,{11,22,33}}}, *file_objects143[]={&file};
static unsigned error,commits,deny,fail;
static uint8_t mem[64];
static int file_handle143(unsigned h){return h==414?1:-1;}
static unsigned pe32_error1410(unsigned e,unsigned r){error=e;return r;}
static int path8(const char *p,int write){return *p=='p'&&write&&!deny;}
static int user_access142(unsigned p,unsigned n,unsigned perm){
 return p>0 && n==8 && p<=sizeof(mem)-n && (perm==1||p!=47);
}
static int user8(unsigned p,void *buf,unsigned n,unsigned write){
 if(!user_access142(p,n,write?2:1))return 1;
 if(write)memcpy(mem+p,buf,n);else memcpy(buf,mem+p,n);
 return 0;
}
static unsigned file_set_metadata143(file_object143 *o,const w8_file_info *i){
 ++commits;
 if(fail)return 1117;
 o->metadata.attributes=i->attributes;
 memcpy(o->metadata.times,i->time,24);
 return 0;
}
#define CHECK(q,label) do {if(!(q)){puts(label);return 1;}}while(0)
"""
trial = r"""
int main(void){
 uint32_t a[]={414,1,9,47};
 memset(mem,0xa5,sizeof(mem));
 CHECK(!pe32_filetime36(0,a)&&error==998&&mem[1]==0xa5,"preflight");
 a[3]=17;
 CHECK(pe32_filetime36(0,a)&&!memcmp(mem+1,file.metadata.times,24)&&mem[25]==0xa5,"read");
 a[1]=0;a[3]=0;uint64_t t=UINT64_C(0x01dc011233445566);
 memcpy(mem+9,&t,8);
 files8[1].access=8;
 CHECK(!pe32_filetime36(1,a)&&error==5&&!commits,"read only");
 files8[1].access=16;
 CHECK(!pe32_filetime36(0,a)&&error==5,"write only");
 deny=1;
 CHECK(!pe32_filetime36(1,a)&&error==5&&!commits,"policy");
 deny=0;fail=1;
 CHECK(!pe32_filetime36(1,a)&&error==1117&&commits==1&&file.metadata.times[1]==22,"storage");
 fail=0;
 CHECK(pe32_filetime36(1,a)&&commits==2&&file.metadata.times[0]==11&&
       file.metadata.times[1]==t&&file.metadata.times[2]==33&&file.metadata.attributes==2,"partial");
 a[3]=58;
 CHECK(!pe32_filetime36(1,a)&&error==998&&commits==2,"span");
 a[0]=415;
 CHECK(!pe32_filetime36(1,a)&&error==6&&commits==2,"bad handle");
 puts("matched");return 0;
}
"""
changes = [
    ("preflight", "set?1:2", "1"),
    ("read only", "access&18u", "access&26u"),
    ("write only", "access&8u", "access&24u"),
    ("policy", "!path8(grant->path,1)", "(!path8(grant->path,1)&&grant->access==0)"),
    ("storage", "if(error)return", "if(error==5)return"),
    ("partial", "info.attributes=object->metadata.attributes", "info.attributes=0"),
    ("partial", "sizeof(info.time)", "set?8:sizeof(info.time)"),
    ("bad handle", "pe32_error1410(6,0)", "pe32_error1410(5,0)"),
]
with tempfile.TemporaryDirectory() as work:
    for i, (expected, old, new) in enumerate([("matched", None, None)] + changes):
        if old and adapter.count(old) != 1:
            raise RuntimeError(old)
        source = adapter.replace(old,new) if old else adapter
        (Path(work)/'trial.c').write_text(prefix+source+trial)
        exe = Path(work)/f't{i}.exe'
        subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','trial.c','-o',exe],cwd=work,check=True)
        result = subprocess.run([exe], capture_output=True, text=True)
        if result.returncode != int(i>0) or result.stdout.strip()!=expected:
            raise RuntimeError((i,expected,result))
        print(i, "rejected" if i else "original", expected)

