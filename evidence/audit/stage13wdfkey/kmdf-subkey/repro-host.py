import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
file=(root/"user/windows8/wdf-registry1413.inc").read_text()
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
#define MS __attribute__((ms_abi))
typedef struct {unsigned value;} wdf1413_bind;
typedef struct {unsigned value;} wdf1413_globals;
typedef uint16_t WCHAR;
"""
adapters=r"""
static uint64_t driver_usb_session1413=43;
static unsigned attempts,close_count,linked=1,query_mode,child_opens;
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
static unsigned wdf_object_scope1413(const wdf1413_globals *g){return wdf_globals_live1413(g);}
static unsigned wdf_physical_device1413(const wdf1413_globals *g,uint64_t d){return wdf_globals_live1413(g)&&d==89;}
static __declspec(noreturn) void fail8(const char *text){(void)text;__builtin_trap();}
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
static uint64_t sys8(uint64_t op,uint64_t action,uint64_t session,uint64_t out,uint64_t bytes,uint64_t unused){
 if(op!=W8_SYS_USB_INTERFACE1413||action!=W8_USB_INTERFACE_QUERY1413||session!=43||
    bytes!=sizeof(w8_usb_interface1413)||unused||!linked)return (uint64_t)-6;
 w8_usb_interface1413 *snapshot=(void *)(uintptr_t)out;
 *snapshot=(w8_usb_interface1413){.controller_bdf=0x44,.port=7,.route=0x12,
                                  .vendor=0x403,.product=0x6001,.revision=0x701,
                                  .interface_number=1,.serial_units=2,.serial={0x41,0x5c}};
 return 0;
}
static unsigned same(const WCHAR *a,const WCHAR *b){
 while(*a==*b&&*a){++a;++b;}
 return *a==*b;
}
static int64_t driver_config_registry1413(unsigned op,w8_registry_request143 *request,w8_registry_result143 *result){
 static const WCHAR path[]=u"Software\\Engacer\\Devices\\USB\\000000440000000700000012\\04036001070101\\0041005C";
 if(op==2){
  if(request->root!=0x80000001u||
     !same((const void *)(uintptr_t)request->name,path)||(request->access&~0x20019u))return -13;
  result->handle=++attempts+500;
  return 0;
 }
 if(op==1){
  ++child_opens;
  if(request->root!=502)return -6;
  if(!same((const void *)(uintptr_t)request->name,u"Sub"))return -2;
  if(request->access!=0x20019u)return -5;
  result->handle=++attempts+500;
  return 0;
 }
 if(request->root<501||request->root>500+attempts)return -6;
 if(op==5){close_count++;return 0;}
 if(op!=4||request->bytes!=4||!same((const void *)(uintptr_t)request->name,u"Known"))return -2;
 *(uint32_t *)(uintptr_t)request->data=0x5cfbd012u;
 result->bytes=4;
 result->type=query_mode?3:4;
 return 0;
}
"""
check=r"""
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.init_handle=51;
 wdf1413.adding=1;
 wdf1413_globals *g=&wdf1413.globals;
 uint64_t key=9;
 if(wdf_fdo_open_registry1413(g,51,1,2,0,&key)!=(int32_t)0xc0000022u||key||attempts)return 1;
 linked=0;
 if(wdf_fdo_open_registry1413(g,51,1,1,0,&key)!=(int32_t)0xc000009du||key||attempts)return 2;
 linked=1;
 if(wdf_fdo_open_registry1413(g,51,1,0x80000000u,0,&key)||!key||attempts!=1)return 3;
 const WCHAR text[]=u"KnownWithExtraData";
 const wdm1413_unicode_string name={.length=10,.maximum_length=sizeof(text),.buffer=(uintptr_t)text};
 uint32_t value=14;
 query_mode=1;
 if(wdf_registry_query_ulong1413(g,key,&name,&value)!=(int32_t)0xc0000024u||value!=14)return 4;
 query_mode=0;
 if(wdf_registry_query_ulong1413(g,key,&name,&value)||value!=0x5cfbd012u)return 5;
 wdf_registry_close1413(g,key);
 if(close_count!=1||wdf_registry_query_ulong1413(g,key,&name,&value)!=(int32_t)0xc0000008u)return 6;
 uint64_t reopened=0;
 if(wdf_device_open_registry1413(g,89,1,1,0,&reopened)||reopened==key||!reopened)return 7;
 const WCHAR child_name[]=u"SubTAIL";
 const WCHAR escaped_name[]=u"..\\Sub";
 const WCHAR unknown_name[]=u"NoSuch";
 const wdm1413_unicode_string child={.length=6,.maximum_length=sizeof(child_name),.buffer=(uintptr_t)child_name};
 const wdm1413_unicode_string escape={.length=12,.maximum_length=sizeof(escaped_name),.buffer=(uintptr_t)escaped_name};
 const wdm1413_unicode_string unknown={.length=12,.maximum_length=sizeof(unknown_name),.buffer=(uintptr_t)unknown_name};
 uint64_t cap=99;
 if(wdf_registry_open_child1413(g,reopened,&escape,1,0,&cap)!=wdf_invalid1413||cap||child_opens)return 8;
 if(wdf_registry_open_child1413(g,reopened,&unknown,1,0,&cap)!=(int32_t)0xc0000034u||cap||child_opens!=1)return 9;
 if(wdf_registry_open_child1413(g,reopened,&child,0x20019,0,&cap)||!cap||child_opens!=2)return 10;
 wdf_registry_close1413(g,reopened);
 if(wdf_registry_query_ulong1413(g,cap,&name,&value)||value!=0x5cfbd012u)return 11;
 wdf_registry_close_all1413();
 if(close_count!=3||wdf_registry_query_ulong1413(g,cap,&name,&value)!=(int32_t)0xc0000008u)return 12;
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
original,original_hash=compile_run("wdfkey-host",file)
site="wdf_registry_open_capability1413(1,wdf_registry_keys1413[slot].capability,path,access,result)"
assert file.count(site)==1
mutant,mutant_hash=compile_run("wdfkey-host-mutant",file.replace(site,"wdf_registry_open_capability1413(1,0x80000001u,path,access,result)"))
assert original==0 and mutant==9,(original,mutant)
result=dict(scope="Production WDF relative registry adapter with scoped parent broker and syscall substitutes",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Discard the parent capability when opening a relative key",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"subkey-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
