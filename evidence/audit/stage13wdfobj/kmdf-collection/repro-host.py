import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
layouts=source[source.index("enum {\n WDF_PNP_D0_ENTRY1413"):source.index("static unsigned wdf_image_access1413")]
context_source=(root/"user/windows8/wdf-context1413.inc").read_text()
context_source=context_source[:context_source.index("static void MS wdf_set_request_attributes1413")]
file=(root/"user/windows8/wdf-object1413.inc").read_text()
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
static unsigned events,allocations,releases;
static uint64_t thread=26,first_object,second_object;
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
static const wdf1413_context_type type={40,"Counter",16,&type,0};
static uint64_t *typed(uint64_t obj){return wdf_typed_context1413(&wdf1413.globals,obj,&type);}
static void MS cleanup(uint64_t obj){
 uint64_t *d=typed(obj);
 if(d&&obj==first_object&&d[0]==1)events=events*10+1;
 if(d&&obj==second_object&&d[0]==2)events=events*10+3;
}
static void MS destroy(uint64_t obj){
 uint64_t *d=typed(obj);
 if(d&&obj==first_object&&d[0]==1)events=events*10+2;
 if(d&&obj==second_object&&d[0]==2)events=events*10+4;
}
__declspec(dllexport) unsigned run(void){
 const wdf1413_bind binding={0};
 wdf1413.binding=&binding;
 wdf1413.device_handle=7;
 wdf1413.driver_handle=8;
 wdf1413.thread=thread;
 wdf_serial1413=9;
 wdf1413_globals *g=&wdf1413.globals;
 uint64_t collection=0,other=0;
 wdf1413_object_attributes attr={.size=56,.execution=1,.synchronization=1,.parent=7};
 if(wdf_collection_create1413(g,&attr,&collection)||wdf_collection_create1413(g,&attr,&other)||
    wdf_collection_count1413(g,collection))return 1;
 attr.parent=collection;
 attr.context=&type;attr.cleanup=(uintptr_t)cleanup;attr.destroy=(uintptr_t)destroy;
 if(wdf_object_create1413(g,&attr,&first_object)||wdf_object_create1413(g,&attr,&second_object)||
    !typed(first_object)||!typed(second_object))return 2;
 typed(first_object)[0]=1;typed(second_object)[0]=2;
 if(wdf_collection_add1413(g,collection,first_object)||wdf_collection_add1413(g,collection,second_object)||
    wdf_collection_add1413(g,collection,first_object)||wdf_collection_add1413(g,collection,other)||
    !wdf_collection_add1413(g,other,collection)||wdf_collection_count1413(g,collection)!=4||
    wdf_collection_first1413(g,collection)!=first_object||wdf_collection_last1413(g,collection)!=other)return 3;
 wdf_object_delete1413(g,first_object);
 if(!typed(first_object)||events!=1||releases)return 4;
 wdf_collection_remove1413(g,collection,first_object);
 if(!typed(first_object)||events!=1||wdf_collection_item1413(g,collection,1)!=first_object)return 5;
 wdf_collection_remove_at1413(g,collection,1);
 if(typed(first_object)||events!=12||releases!=2)return 6;
 wdf1413.objects_closing=1;
 uint64_t failed=0;
 if(wdf_collection_create1413(g,&attr,&failed)!=wdf_invalid1413||failed)return 7;
 wdf_object_close_children1413(7);
 if(wdf_object_find1413(collection)||wdf_object_find1413(other)||typed(second_object)||
    events!=1234||releases!=allocations)return 8;
 return 0;
}
"""
def compile_run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(common+layouts+adapters+context_source+implementation+check)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    lib=ctypes.CDLL(str(dll))
    lib.run.restype=ctypes.c_uint
    return lib.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=compile_run("wdfobj-host",file)
site=" member->refs++;"
assert file.count(site)==1
mutant,mutant_hash=compile_run("wdfobj-host-mutant",file.replace(site,""))
assert original==0 and mutant==4,(original,mutant)
result=dict(scope="Production WDF collections and typed object lifetime with host allocation and ownership adapters",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Append collection entries without retaining object references",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"collection-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
