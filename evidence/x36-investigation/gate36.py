"""Independent cold-start extension to the X25 fixture from X36.
Use the real syscall dispatcher through the DLL branch, with a current
simulated owner and simulated call/return frame. No guest code executes.
Run from source checkout: python gate36.py
"""
from pathlib import Path
fixture=Path('tests/m14/x25_host.py').read_text()
exec(fixture[:fixture.index('mutants=')])
source+=r"""
#include <stdlib.h>
#define app_context_current1410(x) 1
#define pe32_finish_filter1410(...) (abort(),0)
#define pe32_pipe28(...) (abort(),0)
#define pe32_spawn27(...) (abort(),0)
#define pe32_temp32(...) (abort(),0)
#define pe32_directory27(...) (abort(),0)
#define pe32_process_handle27(...) (abort(),0)
#define pe32_thread24(...) (abort(),0)
"""
source+=portion(calls,'static uint32_t dispatch_pe321410(',' case X86_TICKS24:')+' default:abort();}}\n'
tests=replace(tests,' return pe32_dll25(&f,api,args);',r"""
 if(api==X86_LOAD_A36){
  uint32_t thunk=pe32_find_api1410("KERNEL32.dll","LoadLibraryA");
  if(!thunk||word(thunk+1)!=PE32_GATE_FIRST1410+api||(word(thunk+7)&0xffffff)!=0x0004c2)__builtin_trap();
  f.rax=word(thunk+1);
  f.rip=thunk+7;
  if(user8(f.rsp+4,args,4,1))__builtin_trap();
  return dispatch_pe321410(&f);
 }
 return pe32_dll25(&f,api,args);
""")
tests=replace(tests,' start(X86_LOAD25,TEXT,0);\n uint32_t leaf=',r"""
 CHECK(!user8(TEXT+512,"maple.dll",10,1),"name");
 start(X86_LOAD_A36,TEXT+512,0);
 uint32_t leaf=""")
tests=replace(tests,'resume(1)==root&&caller(X86_LOAD25),"return"','resume(1)==root&&caller(X86_LOAD_A36),"return"')
mutants=[("leaf attach","case X86_LOAD_A36:case X86_LOAD25:","case X86_LOAD_A36:return 0;case X86_LOAD25:")]
exec(fixture[fixture.index('with tempfile.TemporaryDirectory() as tmp:'):])
