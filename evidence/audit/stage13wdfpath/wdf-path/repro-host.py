import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/wdf1413.inc").read_text()
body=source[source.index("static unsigned wdf_registry_matches1413"):source.index("static unsigned wdf_globals_live1413")]
common=r"""
#include <stdint.h>
#include <stddef.h>
#include <engine/windows/wdm1413.h>
static struct { const wdm1413_unicode_string *registry; } wdf1413;
static unsigned interface_access1413(const void *p,size_t n,unsigned flags){return (uintptr_t)p>65535&&n&&flags;}
int memcmp(const void *a,const void *b,size_t n){
 const uint8_t *x=a,*y=b;
 for(size_t i=0;i<n;++i)if(x[i]!=y[i])return x[i]-y[i];
 return 0;
}
"""
check=r"""
__declspec(dllexport) unsigned run(void){
 uint16_t source[]={0x0153,0x9824,0x6751,0x33,0};
 uint16_t text[]={0x0153,0x9824,0x6751,0x33,0xAA,0};
 wdm1413_unicode_string original={8,sizeof(source),0,(uintptr_t)source};
 wdm1413_unicode_string copy={8,sizeof(text),0,(uintptr_t)text};
 wdf1413.registry=&original;
 if(!wdf_registry_matches1413(&original)||!wdf_registry_matches1413(&copy))return 1;
 text[2]^=1;
 if(wdf_registry_matches1413(&copy))return 2;
 text[2]^=1;
 copy.maximum_length=7;
 if(wdf_registry_matches1413(&copy))return 3;
 copy.maximum_length=sizeof(text);
 copy.buffer=1;
 if(wdf_registry_matches1413(&copy))return 4;
 copy.buffer=(uintptr_t)text;
 copy.length=6;
 if(wdf_registry_matches1413(&copy))return 5;
 wdf1413.registry=0;
 if(wdf_registry_matches1413(&copy))return 6;
 return 0;
}
"""
def compile_run(name,implementation):
    c=out/(name+".c")
    obj=c.with_suffix(".obj")
    dll=c.with_suffix(".dll")
    c.write_text(common+implementation+check)
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding","-fno-builtin",
                    "-fno-stack-protector","-Wall","-Wextra","-Werror","-I",str(root/"include"),str(c),"-o",str(obj)],check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0","/out:"+str(dll),str(obj)],check=True)
    lib=ctypes.CDLL(str(dll))
    lib.run.restype=ctypes.c_uint
    return lib.run(),hashlib.sha256(dll.read_bytes()).hexdigest()
original,original_hash=compile_run("wdfpath-host",body)
site="!memcmp(value,(const void *)(uintptr_t)owned->buffer,path->length)"
assert body.count(site)==1
mutant,mutant_hash=compile_run("wdfpath-host-mutant",body.replace(site,"1"))
assert original==0 and mutant==2,(original,mutant)
result=dict(scope="Production counted registry path matching with host access adapter",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Ignore copied registry path contents after checking length",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"wdf-path-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
