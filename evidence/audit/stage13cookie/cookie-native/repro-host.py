import ctypes, hashlib, json, os, subprocess
from pathlib import Path
out=Path(__file__).parent
root=Path(os.environ["ENGACER_SOURCE"]) if "ENGACER_SOURCE" in os.environ else Path(__file__).resolve().parents[4]
source=(root/"user/windows8/loader141.inc").read_text()
body=source[source.index("static const char *driver_cookie1413("):source.index("static uint64_t discard_unstarted_driver141(")]
common=r"""
#include <stdint.h>
#include <stddef.h>
typedef struct { uint8_t *base; uint32_t size; } module141;
static unsigned draws,entropy=1;
static unsigned range141(uint64_t a,uint64_t b,uint64_t size){return a<=size&&b<=size-a;}
void *memcpy(void *dst,const void *src,size_t bytes){
 volatile uint8_t *d=dst;
 const volatile uint8_t *s=src;
 while(bytes--)*d++=*s++;
 return dst;
}
static uint32_t u32(const void *p){uint32_t x;memcpy(&x,p,4);return x;}
static uint64_t u64(const void *p){uint64_t x;memcpy(&x,p,8);return x;}
static int hardware_random8(void *out,unsigned size){
 if(!entropy||size!=8)return 0;
 uint64_t values[]={0,0x2b992ddfa232,0xaabb45312a6173f4};
 if(draws>=3)return 0;
 memcpy(out,&values[draws++],size);
 return 1;
}
"""
check=r"""
static uint8_t image[1024] __attribute__((aligned(8)));
static uint8_t sections[1][40];
static void set32(uint8_t *p,uint32_t value){memcpy(p,&value,4);}
static void set64(uint8_t *p,uint64_t value){memcpy(p,&value,8);}
__declspec(dllexport) unsigned run(void){
 module141 module={image,sizeof(image)};
 uint8_t *config=image+64,*target=image+512;
 set32(config,148);
 set64(config+88,(uintptr_t)target);
 set32(sections[0]+12,512);
 set32(sections[0]+8,64);
 set64(target,0x2b992ddfa232);
 set32(sections[0]+36,0x60000000);
 if(!driver_cookie1413(&module,64,148,sections,1)||draws)return 1;
 set32(sections[0]+36,0xc0000000);
 set64(config+88,(uintptr_t)target+3);
 if(!driver_cookie1413(&module,64,148,sections,1)||draws)return 2;
 set64(config+88,(uintptr_t)target);
 if(!driver_cookie1413(&module,64,147,sections,1)||draws)return 3;
 set32(config+144,0x800);
 if(driver_cookie1413(&module,64,148,sections,1)||draws||u64(target)!=0x2b992ddfa232)return 4;
 set32(config+144,0);
 entropy=0;
 if(!driver_cookie1413(&module,64,148,sections,1)||draws||u64(target)!=0x2b992ddfa232)return 5;
 entropy=1;
 if(driver_cookie1413(&module,64,148,sections,1)||draws!=3||u64(target)!=0x45312a6173f4)return 6;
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
original,original_hash=compile_run("cookie-host",body)
site="memcpy(module->base+target,&cookie,sizeof(cookie));"
assert body.count(site)==1
mutant,mutant_hash=compile_run("cookie-host-mutant",body.replace(site,""))
assert original==0 and mutant==6,(original,mutant)
result=dict(scope="Production cookie parser with deterministic test entropy adapter",
            normal=original,mutation_result=mutant,normal_sha256=original_hash,mutation_sha256=mutant_hash,
            mutation="Skip writing the initialized cookie",
            source_commit=subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip())
(out/"pe-cookie-host.json").write_text(json.dumps(result,indent=2)+"\n")
print(result)
