import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf-class1413.inc").read_text()
fixture=(out/"fcnotify-driver.c").read_text()
fixture="\n".join(line for line in fixture.splitlines() if not line.startswith("IMPORT "))
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
#define MS __attribute__((ms_abi))
typedef binding wdf1413_bind;
typedef void wdf1413_globals;
static void *feature_module1413=(void *)1;
static struct { const binding *binding; } wdf1413;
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
static unsigned interface_access1413(const void *p,size_t bytes,unsigned mask){
 return (uintptr_t)p>=65536&&bytes&&mask;
}
static unsigned wdf_image_access1413(const void *p,size_t bytes,unsigned mask){return interface_access1413(p,bytes,mask);}
static unsigned driver_callback1413(const void *module,uint64_t address){return module&&address>=65536;}
static unsigned driver_execution_level1413(void){return 0;}
static unsigned wdf_globals_live1413(const void *g){return wdf1413.binding&&g==&wdf1413;}
static const int32_t wdf_invalid1413=(int32_t)0xc000000du;
"""
placement=fixture.index("static const void *const *functions;")
setup=fixture[:placement]
test=fixture[placement:]
adapters=r"""
static int32_t WdfVersionBind(wdm1413_driver_object *driver,const wdm1413_unicode_string *path,const binding *info,void **result){
 if(!driver||!path||!info||!result)return wdf_invalid1413;
 static const void *const entries[1]={0};
 *info->table=entries;
 *result=&wdf1413;
 wdf1413.binding=info;
 return 0;
}
static int32_t WdfVersionUnbind(const wdm1413_unicode_string *path,const binding *info,void *g){
 if(!path||info!=wdf1413.binding||!wdf_globals_live1413(g))return wdf_invalid1413;
 wdf_class_close1413();
 *info->table=0;
 globals=0;
 wdf1413.binding=0;
 return 0;
}
#define WdfRegisterClassLibrary(p,s,o) wdf_class_register1413((const void *)(p),s,o)
#define WdfVersionBindClass(b,g,c) wdf_class_bind1413(b,g,(void *)(c))
#define WdfVersionUnbindClass(b,g,c) wdf_class_unbind1413(b,g,(void *)(c))
"""
marker=test.index("static const binding info=")
check=r"""
__declspec(dllexport) uint32_t run(void){
 wdm1413_driver_object driver={0};
 wdm1413_unicode_string path={0};
 return (uint32_t)DriverEntry(&driver,&path);
}
"""
def compile_run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(setup+common+implementation+test[:marker]+adapters+test[marker:]+check)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    lib=ctypes.CDLL(str(dll))
    lib.run.restype=ctypes.c_uint
    return lib.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=compile_run("wdfc-host",source)
site="memset(wdf_class1413.table,0,wdf_class1413.count*sizeof(*wdf_class1413.table));"
assert source.count(site)==1
mutant,mutant_hash=compile_run("wdfc-host-mutant",source.replace(site,""))
assert original==0xc0000194 and mutant==0xc000003e,(hex(original),hex(mutant))
result=dict(scope="Production WDF class implementation, same fixture assertions with host access and KMDF binding adapters",
            normal=hex(original),mutation_result=hex(mutant),normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Leave provider function pointers in detached client table",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"wdf-class-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
