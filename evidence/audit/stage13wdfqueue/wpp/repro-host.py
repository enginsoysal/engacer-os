import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["LOCALAPPDATA"])/"EngacerOS/Audits/full-6f4fc9b1"
body=(root/"user/windows8/wpp1413.inc").read_text()
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#define MS __attribute__((ms_abi))
typedef unsigned lock142;
static void lock_enter142(lock142 *lock){++*lock;}
static void lock_leave142(lock142 *lock){--*lock;}
static unsigned used;
static char captured[4096];
static struct { wdm1413_driver_object *driver; const wdm1413_unicode_string *registry; } wdf1413;
void *memcpy(void *dst,const void *src,size_t bytes){
 volatile uint8_t *d=dst;
 const volatile uint8_t *s=src;
 while(bytes--)*d++=*s++;
 return dst;
}
void *memset(void *dst,int value,size_t bytes){
 volatile uint8_t *d=dst;
 while(bytes--)*d++=(uint8_t)value;
 return dst;
}
static unsigned char ring[8192] __attribute__((aligned(16)));
static unsigned ring_live, fail_alloc;
static void *calloc8(size_t n,size_t size){
 if(fail_alloc||ring_live||!size||n>sizeof(ring)/size)return 0;
 ring_live=1;
 return memset(ring,0,n*size);
}
static void free8(void *value){
 if(value==ring&&ring_live)ring_live=0;
}
static unsigned interface_access1413(const void *p,size_t bytes,unsigned mask){
 return (uintptr_t)p>=65536&&bytes&&mask;
}
static unsigned wdf_image_access1413(const void *p,size_t bytes,unsigned mask){
 return interface_access1413(p,bytes,mask);
}
static unsigned wdf_registry_matches1413(const wdm1413_unicode_string *registry){return registry==wdf1413.registry;}
static unsigned driver_execution_level1413(void){return 0;}
static uint64_t sys8(uint64_t op,uint64_t data,uint64_t size,uint64_t c,uint64_t d,uint64_t e){
 if(op==W8_SYS_TIME&&data==1)return 123456789;
 if(op!=W8_SYS_OUTPUT||!data||size>sizeof(captured)-used-1||c||d||e)return UINT64_MAX;
 memcpy(captured+used,(const void *)(uintptr_t)data,size);
 used+=(unsigned)size;
 captured[used]=0;
 return size;
}
"""
check=r"""
__declspec(dllexport) const char *observed(void){return captured;}
__declspec(dllexport) unsigned run(void){
 wdm1413_driver_object driver={0};
 wdm1413_unicode_string registry={0};
 struct {uint64_t header[8];wpp1413_control_tail tail;} control={0};
 uint8_t guid[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
 wdf1413.driver=&driver;
 wdf1413.registry=&registry;
 fail_alloc=1;
 wpp_start1413(&control,&driver,&registry);
 if(control.tail.context||ring_live)return 5;
 fail_alloc=0;
 wpp_start1413(&control,&driver,&registry);
 uint64_t context=control.tail.context;
 if(!context)return 1;
 wpp1413_settings config={.size=16,.enabled=1,.timestamp=1,.precise=0};
 wpp_configure1413(&control,&config);
 for(unsigned i=0;i<20;i++){
  uint32_t payload=0x87549fd3u+i;
  wpp_trace1413(context,4,3,guid,100+i,&payload,sizeof(payload),&i,sizeof(i),(void *)0);
 }
 wpp_trace1413(context,4,3,guid,201,(void *)(uintptr_t)1,(size_t)4,(void *)0);
 wpp_replay1413(&control,40,0,4);
 wpp_replay1413(&control,41,0x40000000u,3);
 wpp_replay1413(guid,41,0x40000000u,4);
 if(used)return 2;
 wpp_replay1413(&control,42,0x40000000u,4);
 config.enabled=0;
 wpp_configure1413(&control,&config);
 wpp_trace1413(context,4,3,guid,202,&context,sizeof(context),(void *)0);
 wpp_replay1413(&control,43,0x40000000u,4);
 wpp_stop1413(&control,&driver);
 if(control.tail.context||ring_live)return 3;
 wpp_start1413(&control,&driver,&registry);
 if(!control.tail.context||control.tail.context==context)return 4;
 wpp_trace1413(context,4,3,guid,203,&context,sizeof(context),(void *)0);
 wpp_replay1413(&control,44,0x40000000u,4);
 wpp_stop1413(&control,&driver);
 return ring_live?6:0;
}
"""
def compile_run(name,source):
    src=out/(name+".c")
    src.write_text(common+source+check,encoding="ascii")
    obj=out/(name+".obj")
    dll=out/(name+".dll")
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(src),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    module=ctypes.CDLL(str(dll))
    module.run.restype=ctypes.c_uint
    module.observed.restype=ctypes.c_char_p
    assert module.run()==0
    return module.observed().decode().splitlines(),hashlib.sha256(dll.read_bytes()).hexdigest()
expected=[]
for i in range(4,20):
    field=i.to_bytes(4,"little").hex()
    payload=(0x87549fd3+i).to_bytes(4,"little").hex()
    expected.append(f"WPP 000000000000002a {123450000:016x} 00000003 04 {100+i:04x} 0102030405060708090a0b0c0d0e0f10 {payload} {field}")
site="wpp1413.records[wpp1413.next]=entry;"
assert body.count(site)==1
normal,normal_hash=compile_run("host-wpp",body)
mutant,mutant_hash=compile_run("host-wpp-mutant",body.replace(site,"entry.data[0]^=1; "+site))
assert normal==expected,(normal,expected)
assert mutant!=expected and len(mutant)==len(expected)
report=dict(source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip(),
            normal_sha256=normal_hash,mutated_sha256=mutant_hash,expected=expected,observed=normal,
            mutated_first=mutant[0],mutation="Flip one payload bit before each record is stored",
            scope="Production source compiled with host syscall, lock and ownership adapters")
(out/"wpp-host.json").write_text(json.dumps(report,indent=2)+"\n")
print("Production trace matched all 16 records and the payload mutation failed the same comparison.")
