import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
file=(root/"user/windows8/wdf-file1413.inc").read_text()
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
static unsigned events,mode;
static uint64_t thread=26,seen_file,seen_request;
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
static unsigned driver_callback1413(const void *image,uintptr_t address){return image&&address>65535;}
static uint64_t tid142(void){return thread;}
void *memset(void *dst,int value,size_t bytes){
 volatile uint8_t *d=dst;
 while(bytes--)*d++=(uint8_t)value;
 return dst;
}
"""
check=r"""
static void MS create(uint64_t device,uint64_t request,uint64_t file){
 if(device!=87||!request||!file||request==file||
    wdf_file_device1413(&wdf1413.globals,file)!=87||
    wdf_create_request_file1413(&wdf1413.globals,request)!=file)return;
 const wdm1413_unicode_string *name=wdf_file_name1413(&wdf1413.globals,file);
 if(!name||name->length)return;
 ++thread;
 if(wdf_file_device1413(&wdf1413.globals,file)||
    wdf_create_request_file1413(&wdf1413.globals,request))return;
 wdf_complete_open1413(&wdf1413.globals,request,(int32_t)0xc0000022u);
 --thread;
 events=1;
 seen_file=file;
 seen_request=request;
 if(mode==4)return;
 wdf_complete_open_info1413(&wdf1413.globals,request,mode==1?(int32_t)0xc0000022u:0,mode==3);
 if(mode==2)wdf_complete_open1413(&wdf1413.globals,request,0);
}
static void MS cleanup(uint64_t file){
 if(file==seen_file&&wdf_file_device1413(&wdf1413.globals,file)==87)events=events*10+2;
}
static void MS close_file(uint64_t file){
 if(file==seen_file&&wdf_file_device1413(&wdf1413.globals,file)==87)events=events*10+3;
}
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.init_handle=51;
 wdf1413.device_handle=87;
 wdf1413.adding=1;
 wdf1413_file_config cfg={.size=sizeof(cfg),.create=(uintptr_t)create,
                         .cleanup=(uintptr_t)cleanup,.close=(uintptr_t)close_file,
                         .forward=1,.file_class=4};
 wdf_set_file_config1413(&wdf1413.globals,51,&cfg,0);
 if(wdf1413.file_error!=wdf_unsupported1413||wdf1413.file_config.size)return 1;
 cfg.forward=2;
 cfg.create=1;
 wdf_set_file_config1413(&wdf1413.globals,51,&cfg,0);
 if(wdf1413.file_error!=wdf_invalid1413||wdf1413.file_config.size)return 2;
 cfg.create=(uintptr_t)create;
 wdf_set_file_config1413(&wdf1413.globals,51,&cfg,0);
 if(wdf1413.file_error||!wdf1413.file_config.size)return 3;
 cfg.close=0;
 uint64_t previous_file=0;
 for(mode=0;mode<5;mode++){
  static const int32_t statuses[]={0,(int32_t)0xc0000022u,(int32_t)0xc000003eu,(int32_t)0xc000003eu,(int32_t)0xc000003eu};
  events=0;
  if(wdf_file_open1413()!=statuses[mode]||events!=1||seen_file==previous_file)return 4;
  if(wdf_create_request_file1413(&wdf1413.globals,seen_request))return 5;
  previous_file=seen_file;
  wdf_file_close1413();
  if(events!=(mode?1u:123u))return 6;
  if(wdf_file_device1413(&wdf1413.globals,seen_file))return 7;
  wdf_file_close1413();
  if(events!=(mode?1u:123u))return 8;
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
original,original_hash=compile_run("wdffile-host",file)
site="  wdf1413.file.completions=2;"
assert file.count(site)==1
mutant,mutant_hash=compile_run("wdffile-host-mutant",file.replace(site,""))
assert original==0 and mutant==4,(original,mutant)
result=dict(scope="Production WDF file lifecycle with simulated owner threads and memory validation",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Treat duplicate open completion as one completion",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"file-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
