import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
layouts=layouts.replace("static uint64_t wdf_serial1413;", "")
file=(root/"user/windows8/wdf-context1413.inc").read_text()
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#define MS __attribute__((ms_abi))
typedef struct {unsigned value;} wdf1413_bind;
typedef struct {unsigned value;} wdf1413_globals;
"""
adapters=r"""
static void *feature_module1413=(void *)1;
static unsigned events,allocations,releases,deny;
static uint64_t thread=26;
static uint64_t memory[192];
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
static unsigned wdf_image_access1413(const void *p,size_t n,unsigned flags){return interface_access1413(p,n,flags);}
static unsigned driver_callback1413(const void *image,uintptr_t address){return image&&address>65535;}
static uint64_t tid142(void){return thread;}
static void *calloc8(size_t n,size_t bytes){
 if(deny||n!=1||bytes>sizeof(memory)/2||allocations>=2)return 0;
 uint64_t *data=memory+96*allocations++;
 for(unsigned i=0;i<96;i++)data[i]=0;
 return data;
}
void free8(void *data){if(data==memory||data==memory+96)releases++;}
"""
check=r"""
static const wdf1413_context_type dev_type={40,"dev",448,&dev_type,0};
static const wdf1413_context_type req_type={40,"req",48,&req_type,0};
static void MS cleanup(uint64_t obj){
 uint64_t *data=wdf_typed_context1413(&wdf1413.globals,obj,&req_type);
 if(data&&obj==42&&data[5]==0x82826)events=events*10+1;
}
static void MS destroy(uint64_t obj){
 uint64_t *data=wdf_typed_context1413(&wdf1413.globals,obj,&req_type);
 if(data&&obj==42&&data[5]==0x82826)events=events*10+2;
}
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.init_handle=51;
 wdf1413.device_handle=87;
 wdf1413.adding=1;
 wdf1413.file.owner=thread;
 wdf1413.file.request=42;
 wdf1413_object_attributes da={.size=56,.execution=1,.synchronization=1,.context=&dev_type};
 wdf1413_object_attributes ra={.size=56,.cleanup=(uintptr_t)cleanup,.destroy=(uintptr_t)destroy,
                              .execution=1,.synchronization=1,.context=&req_type};
 wdf_set_exclusive1413(&wdf1413.globals,51,2);
 if(wdf1413.exclusive_error!=wdf_invalid1413||wdf1413.exclusive)return 1;
 wdf_set_exclusive1413(&wdf1413.globals,51,1);
 if(wdf1413.exclusive_error||!wdf1413.exclusive)return 2;
 ra.override=47;
 wdf_set_request_attributes1413(&wdf1413.globals,51,&ra);
 if(wdf1413.request_error!=wdf_invalid1413||wdf1413.request_spec.type)return 3;
 ra.override=56;
 wdf_set_request_attributes1413(&wdf1413.globals,51,&ra);
 if(wdf1413.request_error||wdf1413.request_spec.bytes!=56)return 4;
 wdf1413_context_spec spec;
 if(wdf_parse_attributes1413(&da,&spec))return 5;
 deny=1;
 if(wdf_context_open1413(&wdf1413.device_context,&spec)!=(int32_t)0xc000009au||wdf1413.device_context.data)return 6;
 deny=0;
 if(wdf_context_open1413(&wdf1413.device_context,&spec)||
    wdf_context_open1413(&wdf1413.request_context,&wdf1413.request_spec))return 7;
 uint64_t *dev=wdf_typed_context1413(&wdf1413.globals,87,&dev_type);
 uint64_t *req=wdf_typed_context1413(&wdf1413.globals,42,&req_type);
 if(!dev||!req||dev==req||dev[55]||req[6]||
    wdf_typed_context1413(&wdf1413.globals,87,&req_type))return 8;
 req[5]=0x82826;
 ++thread;
 if(wdf_typed_context1413(&wdf1413.globals,42,&req_type))return 9;
 --thread;
 wdf_context_close1413(42,&wdf1413.request_context);
 if(events!=12||releases!=1||wdf_typed_context1413(&wdf1413.globals,42,&req_type))return 10;
 wdf_context_close1413(87,&wdf1413.device_context);
 if(releases!=2||wdf_typed_context1413(&wdf1413.globals,87,&dev_type))return 11;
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
original,original_hash=compile_run("wdfctx-host",file)
site=" if(context->data)free8(context->data);"
assert file.count(site)==1
mutant,mutant_hash=compile_run("wdfctx-host-mutant",file.replace(site,""))
assert original==0 and mutant==10,(original,mutant)
result=dict(scope="Production typed WDF contexts with allocation, release, owner and memory validation adapters",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Skip freeing context backing storage after cleanup and destroy",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"context-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
