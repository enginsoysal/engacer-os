import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
context_source=(root/"user/windows8/wdf-context1413.inc").read_text()
context_source=context_source[:context_source.index("static void MS wdf_set_request_attributes1413")]
registry=(root/"user/windows8/wdf-registry1413.inc").read_text()
strings=(root/"user/windows8/wdf-string1413.inc").read_text()
file=(root/"user/windows8/wdf-object1413.inc").read_text()
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#include <engine/windows8.h>
#include <engine/windows/usb_interface1413.h>
typedef uint16_t WCHAR;
#define MS __attribute__((ms_abi))
typedef struct {unsigned value;} wdf1413_bind;
typedef struct {unsigned value;} wdf1413_globals;
"""
adapters=r"""
static void *feature_module1413=(void *)1;
static unsigned allocations,releases;
static uint64_t thread=26;
static uint64_t memory[16][128];
static unsigned wdf_globals_live1413(const wdf1413_globals *g){return wdf1413.binding&&g==&wdf1413.globals;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
static unsigned wdf_image_access1413(const void *p,size_t n,unsigned flags){return interface_access1413(p,n,flags);}
static unsigned driver_callback1413(const void *image,uintptr_t address){return image&&address>65535;}
static uint64_t tid142(void){return thread;}
static __declspec(noreturn) void fail8(const char *text){(void)text;__builtin_trap();}
void *memset(void *dst,int value,size_t bytes){
 volatile uint8_t *d=dst;
 while(bytes--)*d++=(uint8_t)value;
 return dst;
}
void *memmove(void *dst,const void *src,size_t bytes){
 volatile uint8_t *d=dst;
 const volatile uint8_t *s=src;
 if((uintptr_t)d<=(uintptr_t)s){while(bytes--)*d++=*s++;}
 else while(bytes){bytes--;d[bytes]=s[bytes];}
 return dst;
}
static void *calloc8(size_t n,size_t bytes){
 if(n!=1||bytes>sizeof(memory[0])||allocations>=16)return 0;
 uint64_t *data=memory[allocations++];
 memset(data,0,sizeof(memory[0]));
 return data;
}
static void free8(void *data){
 for(unsigned i=0;i<16;i++)if(data==memory[i]){releases++;return;}
 fail8("invalid test allocation");
}
"""
check=r"""
static uint64_t driver_usb_session1413=43;
static unsigned malformed;
void *memcpy(void *dst,const void *src,size_t bytes){
 volatile uint8_t *d=dst;
 const volatile uint8_t *s=src;
 while(bytes--)*d++=*s++;
 return dst;
}
static void *alloc8(size_t bytes){return calloc8(1,bytes);}
static unsigned wdf_physical_device1413(const wdf1413_globals *g,uint64_t d){return wdf_globals_live1413(g)&&d==7;}
static uint64_t sys8(uint64_t op,uint64_t action,uint64_t session,uint64_t out,uint64_t bytes,uint64_t unused){
 if(op!=W8_SYS_USB_INTERFACE1413||action!=W8_USB_INTERFACE_QUERY1413||session!=43||
    bytes!=sizeof(w8_usb_interface1413)||unused)return (uint64_t)-6;
 w8_usb_interface1413 *snapshot=(void *)(uintptr_t)out;
 *snapshot=(w8_usb_interface1413){.controller_bdf=0x44,.port=7,.vendor=0x403,.product=0x6001};
 return 0;
}
static int64_t driver_config_registry1413(unsigned op,w8_registry_request143 *request,w8_registry_result143 *result){
 static const WCHAR good[]={1,2,3,0,4,0,0};
 static const WCHAR bad[]={1,2,3,0,0,4,0,0};
 if(op==2){if(request->root!=0x80000001u||request->access!=0x20001u)return -5;result->handle=99;return 0;}
 if(request->root!=99)return -6;
 if(op==5)return 0;
 if(op!=4)return -87;
 result->type=7;
 result->bytes=malformed?sizeof(bad):sizeof(good);
 if(request->bytes<result->bytes)return -234;
 memcpy((void *)(uintptr_t)request->data,malformed?bad:good,result->bytes);
 return 0;
}
"""
check2=r"""
static const wdf1413_context_type type={40,"Counter",16,&type,0};
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.device_handle=7;
 wdf1413.driver_handle=8;
 wdf1413.thread=thread;
 wdf_serial1413=9;
 wdf1413_globals *g=&wdf1413.globals;
 uint64_t collection=0,key=0;
 wdf1413_object_attributes attr={.size=56,.execution=1,.synchronization=1,.parent=7};
 if(wdf_collection_create1413(g,&attr,&collection)||wdf_device_open_registry1413(g,7,1,0x1f0000u,0,&key))return 1;
 attr.parent=collection;
 const WCHAR name[]=u"Test";
 const wdm1413_unicode_string value={.length=8,.maximum_length=10,.buffer=(uintptr_t)name};
 if(wdf_registry_query_multi1413(g,key,&value,&attr,collection)||
    wdf_collection_count1413(g,collection)!=2)return 2;
 uint64_t item=wdf_collection_first1413(g,collection);
 wdm1413_unicode_string got={0};
 wdf_string_get1413(g,item,&got);
 const WCHAR *text=(void *)(uintptr_t)got.buffer;
 if(got.length!=6||!text||text[0]!=1||text[1]!=2||text[2]!=3||text[3])return 3;
 malformed=1;
 if(wdf_registry_query_multi1413(g,key,&value,&attr,collection)!=(int32_t)0xc000003eu||
    wdf_collection_count1413(g,collection)!=2||wdf_collection_first1413(g,collection)!=item||releases!=2)return 4;
 attr.context=&type;
 uint64_t plain=0;
 if(wdf_object_create1413(g,&attr,&plain))return 5;
 const uint8_t *ctx=wdf_typed_context1413(g,plain,&type);
 if(!ctx||wdf_context_object1413(g,ctx)!=plain||wdf_context_object1413(g,ctx+1))return 6;
 wdf_object_close_children1413(7);
 wdf_registry_close_all1413();
 if(wdf_context_object1413(g,ctx)||releases!=allocations)return 7;
 return 0;
}
"""
def compile_run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(common+layouts+adapters+context_source+file+check+registry+implementation+check2)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-Wno-unused-function","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    lib=ctypes.CDLL(str(dll))
    lib.run.restype=ctypes.c_uint
    return lib.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=compile_run("wdfstr-host",strings)
site=" if(status<0)while(collection->count>first){"
assert strings.count(site)==1
mutant,mutant_hash=compile_run("wdfstr-host-mutant",strings.replace(site," if(status<0&&first>collection->count)while(collection->count>first){"))
assert original==0 and mutant==4,(original,mutant)
result=dict(scope="Production WDF string and owner lookup with host USB and registry adapters",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Leave a partially decoded string appended to the collection on failure",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"string-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
