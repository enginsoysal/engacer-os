import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
body=source[source.index("static void wdf_release_objects1413(void)"):].replace(
    source[source.index("static void wdf_unload1413(void)"):source.index("static int32_t MS wdf_entry_failure1413")],"")
preamble=r"""
#include <stddef.h>
#include <stdint.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
#define MS __attribute__((ms_abi))
typedef struct {uint32_t size;} wdf1413_bind;
typedef struct {uint64_t driver;} wdf1413_globals;
static struct {
 const wdf1413_bind *binding;
 wdf1413_globals globals;
 uint64_t driver_handle,device_handle;
 unsigned adding,idle_configured;
} wdf1413;
static uint64_t driver_usb_session1413=7;
static unsigned timeouts;
static int32_t wdf_invalid1413=(int32_t)0xc000000du;
static unsigned driver_execution_level1413(void){return 0;}
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
int memcmp(const void *a,const void *b,size_t n){
 const uint8_t *x=a,*y=b;
 for(size_t i=0;i<n;++i)if(x[i]!=y[i])return x[i]-y[i];
 return 0;
}
static uint64_t sys8(uint64_t op,uint64_t action,uint64_t session,uint64_t timeout,uint64_t d,uint64_t e){
 if(op==W8_SYS_USB_INTERFACE1413&&action==W8_USB_INTERFACE_IDLE_TIMEOUT1413&&session==7&&!timeout&&!d&&!e)++timeouts;
 return 0;
}
"""
check=r"""
__declspec(dllexport) unsigned run(void){
 uint8_t id[16]={0xc5,0x3f,0xd8,0x91,0x6f,0x3d,0x6d,0x4e,0xb6,0x9e,0x0e,0xa2,0x6c,0xd3,0x82,0xe7};
 wdf1413_bind info={4};
 wdf1413_entry_failure_interface query={.type=id,.size=sizeof(query)};
 id[15]^=1;
 if(wdf_query_loader1413(&query)!=(int32_t)0xc00002b9u||query.notify)return 1;
 id[15]^=1;
 query.size--;
 if(wdf_query_loader1413(&query)!=wdf_invalid1413||query.notify)return 2;
 query.size++;
 if(wdf_query_loader1413(&query)||!query.notify||query.notify(&info,&wdf1413.globals)!=wdf_invalid1413)return 3;
 wdf1413.binding=&info;
 wdf1413.driver_handle=wdf1413.globals.driver=51;
 wdf1413.idle_configured=1;
 if(query.notify(&info,(void *)(uintptr_t)1)!=wdf_invalid1413||wdf1413.driver_handle!=51)return 4;
 if(query.notify(&info,&wdf1413.globals))return 5;
 if(wdf1413.driver_handle||wdf1413.globals.driver||wdf1413.idle_configured||timeouts!=1)return 6;
 return 0;
}
"""
def run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(preamble+implementation+check)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    library=ctypes.CDLL(str(dll))
    library.run.restype=ctypes.c_uint
    return library.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=run("wdfq-host",body)
site=" wdf1413.driver_handle=0;"
assert body.count(site)==1
mutant,mutant_hash=run("wdfq-host-mutant",body.replace(site,""))
assert original==0 and mutant==6,(original,mutant)
result=dict(scope="Production WDF query, provisional object release and failure callback with host adapters",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Leave provisional driver handle live after cleanup",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"wdf-query-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
