"""Exercise the production pool with an instrumented mapping adapter."""
import ctypes
import json
import os
from pathlib import Path
import subprocess
import sys

out = Path(__file__).parent
root = Path(os.environ["LOCALAPPDATA"])/"EngacerOS/Audits/full-6f4fc9b1"
if len(sys.argv) == 3:
    module = ctypes.CDLL(sys.argv[1])
    module.run.argtypes = [ctypes.c_uint]
    module.run.restype = ctypes.c_uint
    raise SystemExit(module.run(int(sys.argv[2])))

loader = (root/"user/windows8/loader141.inc").read_text()
body = loader.split("/* Driver-private resident pages outside the Win32 VirtualAlloc ranges. */",1)[1]
body = body.split('#include "wdm-interface1413.inc"',1)[0]
adapters = r"""
#include <stdint.h>
#include <stddef.h>
#define MS __attribute__((ms_abi))
#define W8_SYS_MAP 1
#define W8_SYS_UNMAP 2
typedef unsigned lock142;
static void lock_enter142(lock142 *lock){++*lock;}
static void lock_leave142(lock142 *lock){--*lock;}
static unsigned maps,unmaps;
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
__declspec(noreturn) static void fail8(const char *text){
 (void)text;
 ExitProcess(29);
}
static int sys8(unsigned call,uint64_t addr,unsigned bytes,unsigned access,unsigned a,unsigned b){
 if(addr!=0x138000000ull||bytes!=8192||a||b)return -1;
 if(call==W8_SYS_MAP&&access==3&&maps==unmaps){++maps;return 0;}
 if(call==W8_SYS_UNMAP&&!access&&maps==unmaps+1){++unmaps;return 0;}
 return -1;
}
"""
checks = r"""
__declspec(dllexport) unsigned run(unsigned mode){
 void *memory=driver_pool_allocate1413(0x40,4097,0x446d664bu);
 if(!memory||maps!=1||unmaps)return 21;
 if(mode==1){
  driver_pool_free1413(memory,0xfedcbau);
  return 22;
 }
 driver_pool_free1413(memory,0);
 if(unmaps!=1)return 23;
 if(mode==2){
  driver_pool_free1413(memory,0);
  return 24;
 }
 void *reused=driver_pool_allocate1413(0x40,4097,0x416d664bu);
 if(reused!=memory||maps!=2)return 25;
 driver_pool_free1413(reused,0x416d664bu);
 driver_pool_close1413();
 return unmaps==2?0:26;
}
"""
def compile_pool(name, source):
    src, obj, dll = (out/(name+extension) for extension in (".c",".obj",".dll"))
    src.write_text(adapters+source+checks, encoding="ascii")
    subprocess.run(["clang","--target=x86_64-pc-windows-msvc","-c","-O2","-ffreestanding",
                    "-Wall","-Wextra","-Werror",str(src),"-o",str(obj)], check=True)
    subprocess.run(["lld-link","/dll","/noentry","/nodefaultlib","/timestamp:0",
                    "/out:"+str(dll),str(obj),str(out/"kernel32.lib")], check=True)
    return dll

def probe(dll, mode):
    return subprocess.run([sys.executable,__file__,str(dll),str(mode)],
                          stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL).returncode & 0xffffffff

stock = compile_pool("pool-host-stock",body)
stock_checks = [probe(stock,mode) for mode in range(3)]
assert stock_checks == [0,29,29]
guard = "(tag&&driver_pool1413[slot].tag!=tag)"
assert body.count(guard)==1
previous = compile_pool("pool-host-tag-required",body.replace(guard,"driver_pool1413[slot].tag!=tag"))
mutated = probe(previous,0)
assert mutated == 29
(out/"pool-host.json").write_text(json.dumps({
    "revision": subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip(),
    "zero_tag_and_tagged_free": stock_checks[0],
    "wrong_tag": stock_checks[1],
    "double_free": stock_checks[2],
    "mutation_requires_a_tag": mutated,
    "guard_exit_code": 29,
    "scope": "Production pool code, host mapping and lock adapters"
},indent=2)+chr(10))
print("Stock: zero-tag and tagged frees each unmap the full allocation; wrong tag and double free stop at the guard.")
print("Mutation: requiring a nonzero tag again rejects the valid zero-tag free.")
