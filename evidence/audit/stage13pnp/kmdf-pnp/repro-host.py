import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
pnp=(root/"user/windows8/wdf-pnp1413.inc").read_text()
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
#define MS __attribute__((ms_abi))
typedef struct {unsigned value;} wdf1413_bind;
typedef struct {unsigned value;} wdf1413_globals;
"""
adapters=r"""
static uint64_t driver_usb_session1413=29;
static void *feature_module1413=(void *)1;
static int resume_error;
static unsigned events,mode,resume_count;
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
static unsigned driver_callback1413(const void *image,uintptr_t address){return image&&address>65535;}
static __declspec(noreturn) void fail8(const char *text){(void)text;__builtin_trap();}
static uint64_t sys8(uint64_t op,uint64_t action,uint64_t session,uint64_t out,uint64_t bytes,uint64_t unused){
 if(op!=W8_SYS_USB_INTERFACE1413||out||bytes||unused)return (uint64_t)-1;
 if(action==W8_USB_INTERFACE_RESUME1413&&session==29){resume_count++;return (uint64_t)resume_error;}
 if(action==W8_USB_INTERFACE_CURRENT1413&&!session)return 29;
 return (uint64_t)-1;
}
void *memcpy(void *dst,const void *src,size_t bytes){
 volatile uint8_t *d=dst;
 const volatile uint8_t *s=src;
 while(bytes--)*d++=*s++;
 return dst;
}
"""
check=r"""
static int32_t MS prepare(uint64_t dev,uint64_t raw,uint64_t translated){
 if(dev!=87||!raw||!translated||raw==translated||!resume_count||
    wdf_resource_count1413(&wdf1413.globals,raw)||
    wdf_resource_descriptor1413(&wdf1413.globals,translated,0))return -18;
 events=events*10+1;
 return mode==1?-11:0;
}
static int32_t MS d0(uint64_t dev,unsigned previous){
 if(dev!=87||previous!=5)return -19;
 events=events*10+2;
 return mode==2?-12:0;
}
static int32_t MS init(uint64_t dev){if(dev!=87)return -20;events=events*10+3;return 0;}
static int32_t MS suspend(uint64_t dev){if(dev!=87)return -21;events=events*10+4;return 0;}
static int32_t MS d0exit(uint64_t dev,unsigned next){if(dev!=87||next!=5)return -22;events=events*10+5;return 0;}
static int32_t MS release(uint64_t dev,uint64_t translated){
 if(dev!=87||!wdf_resource_list1413(&wdf1413.globals,translated))return -23;
 events=events*10+6;return 0;
}
static void MS cleanup(uint64_t dev){if(dev==87)events=events*10+7;}
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.init_handle=51;
 wdf1413.device_handle=87;
 wdf1413.adding=1;
 wdf1413_pnp_callbacks cb={.size=sizeof(cb),.callbacks={
   [WDF_PNP_PREPARE1413]=(uintptr_t)prepare,[WDF_PNP_D0_ENTRY1413]=(uintptr_t)d0,
   [WDF_PNP_MANAGED_INIT1413]=(uintptr_t)init,[WDF_PNP_MANAGED_SUSPEND1413]=(uintptr_t)suspend,
   [WDF_PNP_D0_EXIT1413]=(uintptr_t)d0exit,[WDF_PNP_RELEASE1413]=(uintptr_t)release,
   [WDF_PNP_MANAGED_CLEANUP1413]=(uintptr_t)cleanup}};
 cb.callbacks[WDF_PNP_PREPARE1413]=1;
 wdf_set_pnp1413(&wdf1413.globals,51,&cb);
 if(wdf1413.pnp_error!=wdf_invalid1413||wdf1413.pnp.size)return 1;
 cb.callbacks[WDF_PNP_PREPARE1413]=(uintptr_t)prepare;
 wdf_set_pnp1413(&wdf1413.globals,51,&cb);
 if(wdf1413.pnp_error||!wdf1413.pnp.size)return 2;
 cb.callbacks[WDF_PNP_PREPARE1413]=0;
 resume_error=-6;
 if(wdf_pnp_start1413()!=(int32_t)0xc000009du||events||wdf1413.prepared)return 3;
 resume_error=0;
 for(mode=0;mode<3;mode++){
  static const int expected_status[]={0,-11,-12};
  static const unsigned expected_events[]={1234567,16,126};
  events=0;
  if(wdf_pnp_start1413()!=expected_status[mode])return 4;
  uint64_t stale=wdf1413.translated_resources;
  wdf_pnp_stop1413();
  if(events!=expected_events[mode])return 5;
  if(wdf_resource_list1413(&wdf1413.globals,stale)||wdf1413.in_d0||wdf1413.prepared||wdf1413.managed)return 6;
  wdf_pnp_stop1413();
  if(events!=expected_events[mode])return 7;
 }
 return 0;
}
"""
def compile_run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(common+layouts+adapters+implementation+check)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    lib=ctypes.CDLL(str(dll))
    lib.run.restype=ctypes.c_uint
    return lib.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=compile_run("pnp-host",pnp)
site=" if(call)((int32_t(MS*)(uint64_t,uint64_t))call)(device,wdf1413.translated_resources);"
assert pnp.count(site)==1
mutant,mutant_hash=compile_run("pnp-host-mutant",pnp.replace(site,""))
assert original==0 and mutant==5,(original,mutant)
result=dict(scope="Production WDF PnP callbacks with test USB syscall and image access adapters",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Skip ReleaseHardware during stop and failure unwind",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"pnp-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
