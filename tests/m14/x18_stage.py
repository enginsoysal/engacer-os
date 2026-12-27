"""Run from X18 source root with Python 3, clang and (on Windows) lld-link.
Actual kernel broker, offer dispatch arm and SHA-256. Simulated page allocator, V6 storage, job,
user copy and desktop calls. This does not execute MSI, emulate a system call,
or replace the independent guest disk tests. Mutants live only in a temp dir.
"""
import ctypes as c
import hashlib
from pathlib import Path
import random
import subprocess
import sys
import tempfile

broker = Path("kernel/windows8/stage18.inc")
source = broker.read_bytes().decode().replace("\r\n","\n")
dispatch = [line for line in Path("kernel/windows8/process.c").read_text().splitlines() if "case W8_SYS_OFFER18:" in line]
if len(dispatch)!=1:
    raise ValueError("Check syscall dispatcher")
adapter = r"""
#include <engine/windows8.h>
#include <engine/process.h>
#include <engine/winproduct147.h>
#include <engine/sha256.h>
#include <engine/storage/volume6.h>
#ifdef _WIN32
#define API __declspec(dllexport)
void *memcpy(void *a,const void *b,size_t n){for(size_t i=0;i<n;++i)((char*)a)[i]=((const char*)b)[i];return a;}
void *memset(void *a,int v,size_t n){for(size_t i=0;i<n;++i)((char*)a)[i]=(char)v;return a;}
int memcmp(const void *a,const void *b,size_t n){for(size_t i=0;i<n;++i)if(((const char*)a)[i]!=((const char*)b)[i])return 1;return 0;}
#else
#define API
#endif
#define SOURCE "/Users/Owner/Downloads/test.msi"
#define USER "/Users/Owner"
#define CODE "{AABBCCDD-0123-4567-89AB-CDEF01234567}"
#define ROOT WIN_PRODUCT_BASE147 CODE
#define TEMP "/Data/Windows/InstallerStage"
#define EXPECT TEMP "/" CODE "-100.tmp"
static unsigned length8(const char*s){unsigned n=0;while(s[n])n++;return n;}
static unsigned equal8(const char*a,const char*b){return length8(a)==length8(b)&&!memcmp(a,b,length8(a));}
static unsigned prefix8(const char*p,const char*r){unsigned n=length8(r);return n&&length8(p)>=n&&!memcmp(p,r,n)&&(!p[n]||p[n]=='/');}
static unsigned copy8(char*d,const char*s,unsigned cap){unsigned n=length8(s);if(n>=cap)return 1;memcpy(d,s,n+1);return 0;}
static unsigned path_append143(char*d,const char*s,unsigned cap){unsigned n=length8(d);return copy8(d+n,s,cap-n);}
static w8_mailbox input8;
static w8_info root,*root_info142=&root;
static unsigned active_space142,pending;
unsigned w8_pending(void){return pending;}
static unsigned user8(uint64_t a,void*out,unsigned size,unsigned to){if(!a||to)return 1;memcpy(out,(void*)(uintptr_t)a,size);return 0;}
static unsigned logged,read_error,reserve_error,low_memory;
static void capture(const char*s){for(;length8(s)>=4;++s)if(!memcmp(s,"1117",4)){logged++;return;}}
#define serial_text capture
static uint64_t pool[32][512],generation;
static unsigned live[32],pages,allocation_error,bad_free,fail_remove,puts,io_error,corrupt_write,installed;
page_stats pages_stats(void){return (page_stats){.total_pages=low_memory?1024:262144,.current_pages=pages};}
uint64_t page_alloc(void){
 if(!allocation_error)for(unsigned i=0;i<32;++i)if(!live[i]){live[i]=1;pages++;return (uintptr_t)pool[i];}
 return 0;
}
void page_free(uint64_t p){
 for(unsigned i=0;i<32;++i)if(live[i]&&p==(uintptr_t)pool[i]){
  for(unsigned j=0;j<512;j++)if(pool[i][j])bad_free++;
  pages--;live[i]=0;return;
 }
 bad_free++;
}
static uint8_t package[101],stored[100000];
static v6_entry src={.path=SOURCE,.size=sizeof(package),.kind=1},file,product={.path=ROOT,.kind=2};
static v6_volume *m6_volume(void){return 0;}
static const v6_entry *find8(const char *p){
 if(equal8(p,SOURCE))return &src;
 if(installed&&equal8(p,ROOT))return &product;
 if(file.kind&&equal8(p,file.path))return &file;
 return 0;
}
static unsigned hash_file8(const char*p,uint64_t n,uint8_t out[32]){
 const v6_entry *e=find8(p);
 if(!e||e->kind!=1||n!=e->size)return 1;
 if(e==&src&&read_error)return 23;
 engine_sha256(e==&src?package:stored,n,out);return 0;
}
static unsigned app_generation1410(const char *r,unsigned reserve,uint64_t *g){
 if(!equal8(r,ROOT))return V6_INVALID;
 if(reserve&&reserve_error)return V6_IO;
 if(reserve)generation++;
 *g=generation;return 0;
}
static unsigned protected_prepare143(const char*p){return equal8(p,TEMP)?0:1;}
unsigned v6_remove(v6_volume*v,const char*p){
 (void)v;if(fail_remove||!file.kind||!equal8(file.path,p))return V6_IO;
 memset(&file,0,sizeof(file));return 0;
}
unsigned v6_remove_trees1412(v6_volume*v,const char*const*p,unsigned n){
 if(n!=1||!prefix8(file.path,p[0]))return V6_INVALID;
 return v6_remove(v,file.path);
}
unsigned v6_put(v6_volume*v,const char*p,uint64_t n,v6_source provide,void*ctx){
 (void)v;puts++;
 if(file.kind||n>sizeof(stored)||copy8(file.path,p,256))return V6_INVALID;
 file.kind=1;
 while(file.size<n){
  unsigned take=(unsigned)(n-file.size);
  if(take>4096)take=4096;
  if(provide(ctx,file.size,stored+file.size,take))return V6_IO;
  file.size+=take;
  if(io_error)return V6_IO;
 }
 if(corrupt_write)stored[n-1]^=1;
 return 0;
}
#include "stage18.inc"
static int64_t offer_dispatch(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e){
 switch(W8_SYS_OFFER18){
 @DISPATCH@
 default:return -87;
 }
}
static char supplied[]="--name 123";
static unsigned writable_hint;
static w8_offer18 action_offer(unsigned bytes){
 return (w8_offer18){.code=CODE,.bytes=bytes,.action={.writable_code=writable_hint,.name="Helper",.binary="Payload",.product="Tool",.publisher="Vendor",.version="1",.sequence=1543,
 .argument_bytes=sizeof(supplied)-1},.arguments=(uintptr_t)supplied};
}
static unsigned send_offer(const uint8_t *payload,unsigned bytes){
 w8_offer18 o=action_offer(bytes);
 engine_sha256(package,sizeof(package),o.package);
 if(offer_dispatch((uintptr_t)&o,0,0,0,0))return 1;
 for(unsigned at=0;at<bytes;){
  unsigned n=bytes-at>4088?4088:bytes-at;
  if(offer_dispatch(0,(uintptr_t)(payload+at),n,0,0))return 1;
  at+=n;
 }
 return 0;
}
static unsigned start(const uint8_t *payload,unsigned bytes){
 w8_watch18(31,1);
 unsigned result=send_offer(payload,bytes);
 finish_offer18(31,50);
 return result;
}
#define CHECK(label,test) do{if(!(test))return label;}while(0)
#define GRANT w8_stage18(31,SOURCE,USER)
#define CLEAN (!file.kind&&!pages&&!bad_free)
API const char *trial(const uint8_t *payload,unsigned bytes){
 input8.command=W8_PREVIEW;input8.process_id=root_info142->job_id147=31;
 copy8(input8.source,SOURCE,256);copy8(input8.user_root,USER,256);
 generation=99;logged=puts=0;
 CHECK("unwatched",send_offer(payload,bytes)&&CLEAN&&!puts);
 w8_watch18(31,1);
 w8_offer18 o=action_offer(bytes);
 engine_sha256(package,sizeof(package),o.package);
 CHECK("NoImpersonate flag",offer_dispatch((uintptr_t)&o,0,0,0x800,0)==-87&&CLEAN&&!puts);
 CHECK("extra argument",offer_dispatch((uintptr_t)&o,0,0,0,1)==-87&&CLEAN&&!puts);
 active_space142=1;
 CHECK("child",send_offer(payload,bytes)&&CLEAN);
 active_space142=0;input8.command=W8_RUN;
 CHECK("run",send_offer(payload,bytes)&&CLEAN);
 input8.command=W8_PREVIEW;
 CHECK("review",!send_offer(payload,bytes)&&!file.kind&&!puts&&generation==99);
 CHECK("awaiting completion",GRANT&&!puts);
 finish_offer18(31,1223);
 CHECK("cancelled review",GRANT&&CLEAN&&!puts);
 w8_watch18(31,1);
 CHECK("before crash",!send_offer(payload,bytes));
 finish_offer18(31,0xc0000005u);
 CHECK("crashed review",GRANT&&CLEAN&&!puts);
 CHECK("new offer",!start(payload,bytes));
 CHECK("offer cannot grant",offer18(0,(uintptr_t)payload,1)&&!file.kind&&!puts);
 CHECK("wrong job",w8_stage18(30,SOURCE,USER)&&!puts&&!file.kind);
 CHECK("wrong user",w8_stage18(31,SOURCE,"/Users/Other")&&!puts&&!file.kind);
 CHECK("wrong path",w8_stage18(31,"/Users/Owner/other.msi",USER)&&!puts&&!file.kind);
 pending=1;CHECK("pending",GRANT&&!puts);pending=0;
 root_info142->job_id147=32;CHECK("replaced job",GRANT&&!puts);root_info142->job_id147=31;
 CHECK("cancel",!w8_drop18(31)&&CLEAN&&GRANT&&!puts&&generation==99);
 w8_watch18(31,1);
 o.action.argument_bytes=4097;
 CHECK("oversize arguments",offer18((uintptr_t)&o,0,0)==-87);
 o=action_offer(bytes);o.action.argument_bytes--;
 CHECK("short arguments",offer18((uintptr_t)&o,0,0)==-87);
 o=action_offer(bytes);o.action.binary[1]='/';
 CHECK("binary identifier",offer18((uintptr_t)&o,0,0)==-87);
 o=action_offer(bytes);o.action.sequence=0;
 CHECK("invalid sequence",offer18((uintptr_t)&o,0,0)==-87);
 o=action_offer(bytes);
 CHECK("partial offer",!offer_dispatch((uintptr_t)&o,0,0,0,0)&&!puts);
 finish_offer18(31,50);
 CHECK("partial finished",GRANT&&CLEAN&&!puts);
 w8_leave18(1,0);
 CHECK("watch again",!start(payload,bytes));
 w8_leave18(2,0);
 CHECK("different window",w8_stage_state18(31,SOURCE)==1);
 w8_leave18(1,0);
 CHECK("leave",CLEAN&&GRANT&&!puts&&send_offer(payload,bytes));
 CHECK("snapshot",!start(payload,bytes));
 supplied[0]='?';
 CHECK("owned arguments",equal8(stage18.arguments,"--name 123")&&equal8(stage18.action.name,"Helper")&&
       equal8(stage18.action.binary,"Payload")&&stage18.action.sequence==1543);
 supplied[0]='-';
 stage18.arguments[2]^=1;
 CHECK("argument changed",GRANT&&CLEAN&&!puts&&generation==99);
 CHECK("argument cleanup",!stage18.arguments[0]&&!stage18.action.name[0]);
 CHECK("second snapshot",!start(payload,bytes));
 stage18.action.sequence++;
 CHECK("order changed",GRANT&&CLEAN&&!puts&&generation==99);
 writable_hint=2;
 CHECK("reject invalid code flags",start(payload,bytes)&&CLEAN);
 writable_hint=1;
 CHECK("block hint is sealed",!start(payload,bytes)&&stage18.action.writable_code);
 stage18.action.writable_code=0;
 CHECK("tampered code flags",GRANT&&CLEAN&&!puts&&generation==99);
 writable_hint=0;
 CHECK("review source",!start(payload,bytes));
 package[50]^=1;
 CHECK("same size source",GRANT&&!puts&&CLEAN&&generation==99);
 CHECK("review generation",!start(payload,bytes));
 generation=100;
 CHECK("stale generation",GRANT&&!puts&&CLEAN&&generation==100);
 generation=99;
 CHECK("review root",!start(payload,bytes));
 installed=1;
 CHECK("root exists",GRANT&&!puts&&CLEAN&&generation==99);
 installed=0;allocation_error=1;
 CHECK("no memory",start(payload,bytes)&&CLEAN&&!puts);
 allocation_error=0;low_memory=1;
 CHECK("memory reserve",start(payload,bytes)&&CLEAN&&!puts);
 low_memory=0;read_error=1;
 CHECK("read failure",!start(payload,bytes)&&GRANT==V6_IO&&CLEAN&&!puts&&logged==1);
 read_error=0;reserve_error=1;
 CHECK("reserve failure",!start(payload,bytes)&&GRANT==V6_IO&&CLEAN&&!puts&&logged==2);
 reserve_error=0;logged=0;
 CHECK("stage",!start(payload,bytes)&&!GRANT&&puts==1&&generation==100);
 CHECK("bytes",file.kind==1&&file.size==bytes&&equal8(file.path,EXPECT)&&!memcmp(stored,payload,bytes)&&!pages);
 CHECK("replay",GRANT&&puts==1&&generation==100&&file.kind);
 CHECK("wrong cancel",w8_drop18(30)&&file.kind);
 fail_remove=1;
 CHECK("cleanup failure",w8_drop18(31)&&file.kind&&logged==1);
 fail_remove=0;
 CHECK("retry",!w8_drop18(31)&&CLEAN);
 io_error=1;
 CHECK("write failure",!start(payload,bytes)&&GRANT&&puts==2&&CLEAN&&logged==2);
 io_error=0;corrupt_write=1;
 CHECK("corrupt readback",!start(payload,bytes)&&GRANT&&puts==3&&CLEAN&&logged==3);
 corrupt_write=0;
 CHECK("recovery fixture",!start(payload,bytes)&&!GRANT&&file.kind&&!pages);
 memset(&stage18,0,sizeof(stage18));
 w8_recover18();
 CHECK("boot cleanup",CLEAN&&GRANT);
 return 0;
}
"""
adapter=adapter.replace('@DISPATCH@',dispatch[0])
changes = [
    ('argument changed','memcmp(hash,stage18.seal,32)','0'),
    ('order changed','engine_sha256_update(&h,&stage18.action,sizeof(stage18.action));',''),
    ('invalid sequence','!o.action.sequence||',''),
    ('binary identifier','!action_name36(o.action.binary)||',''),
    ('short arguments','stage18.arguments[n]||length8(stage18.arguments)!=n','0'),
    ('NoImpersonate flag','d||e?-87:offer18','e?-87:offer18'),
    ('unwatched','stage18.watched!=input8.process_id||',''),
    ('cancelled review','status==50&&',''),
    ('child', 'active_space142||', ''),
    ('wrong user', '!equal8(stage18.user,user)', '0'),
    ('replaced job', 'root_info142->job_id147==job', '1'),
    ('same size source','memcmp(hash,stage18.package,32)','0'),
    ('stale generation', 'gen!=stage18.generation','0'),
    ('corrupt readback', 'memcmp(hash,stage18.payload,32)','0'),
]
rng = random.Random(180017)
sizes = [1,4087,4088,4089,4096,8176,8193]+[rng.randint(10000,99999) for _ in range(8)]
print("Production broker SHA-256",hashlib.sha256(broker.read_bytes()).hexdigest())
print("Dispatcher arm",dispatch[0].strip())
print("Host adapter only. Injected I/O failures count separately from QEMU.")
with tempfile.TemporaryDirectory() as name:
    d=Path(name)
    flags=['-ffreestanding','-fno-builtin','-fno-stack-protector','-O2','-Wall','-Werror','-Iinclude','-DENGINE_M11','-DENGINE_M14']
    for i,(wanted,old,new) in enumerate([(None,None,None),*changes]):
        if old is not None and source.count(old)+adapter.count(old)!=1:
            raise ValueError(f'not a unique mutation: {old}')
        (d/'run.c').write_bytes((adapter.replace(old,new) if old else adapter).encode())
        (d/'stage18.inc').write_bytes((source.replace(old,new) if old else source).encode())
        dll=d/('t%d.dll'%i)
        if sys.platform=='win32':
            objs=[]
            for unit in [d/'run.c',Path('runtime/sha256.c')]:
                obj=d/(unit.stem+'.obj')
                subprocess.run(['clang','--target=x86_64-pc-windows-msvc',*flags,'-mno-stack-arg-probe','-c',unit,'-o',obj],check=True)
                objs.append(obj)
            subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(dll),*objs],check=True)
        else:
            subprocess.run(['clang',*flags,'-fPIC','-shared',d/'run.c','runtime/sha256.c','-o',dll],check=True)
        lib=c.CDLL(str(dll))
        lib.trial.argtypes=[c.c_char_p,c.c_uint]
        lib.trial.restype=c.c_char_p
        try:
            for n in ([8193] if wanted else sizes):
                data=rng.randbytes(n)
                observed=lib.trial(data,n)
                result=observed.decode() if observed else None
                if result!=wanted:
                    raise RuntimeError((n,wanted,result))
                print('rejected mutation '+wanted if wanted else f'accepted {n} bytes '+hashlib.sha256(data).hexdigest())
        finally:
            if sys.platform=='win32':
                import _ctypes
                _ctypes.FreeLibrary(lib._handle)

print('Checked cancelled, crashed and incomplete reviews, unwatched offers, extra 0x800 argument, job ownership, source/generation changes and window lifecycle.')
print('Checked byte identity, generation-specific path, replay, memory pressure, injected source read, reservation and write failures, cleanup retry, corrupted output and reboot recovery.')
