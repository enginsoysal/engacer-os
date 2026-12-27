from pathlib import Path
import tempfile,subprocess as sp,sys,shutil
w=Path(__file__).resolve().parent
src=Path(sys.argv[1]).resolve()
pin='ce81129c57fdfbf690bebc210a8db97d926cc5e7'
if sp.check_output(['git','rev-parse','HEAD'],cwd=src,text=True).strip()!=pin: raise ValueError('revision')
sp.run(['git','diff','--exit-code','HEAD','--','include','*.c'],cwd=src,check=True)
d=w/'out';d.mkdir(exist_ok=True)
shutil.copytree(src/'include',d/'include',dirs_exist_ok=True)
for f in ['decode.c','ops.c','ops2.c','prim_ops.c']:
    shutil.copyfile(src/f,d/f)
p=d/'include/x86emu_int.h'
s=p.read_text()
old='#if defined(__i386__) || defined (__x86_64__)'
if s.count(old)!=1: raise ValueError('platform')
p.write_text(s.replace(old,'#if 0 /* disable native IO and timestamps */'))
(d/'stdlib.h').write_text('#include <stddef.h>\nvoid abort(void);\n')
(d/'stdio.h').write_text('#include <stddef.h>\n')
(d/'string.h').write_text('#include <stddef.h>\nvoid *memcpy(void*,const void*,size_t);\nvoid *memset(void*,int,size_t);\nsize_t strlen(const char*);\n')
(d/'time.h').write_text('typedef long long time_t;\ntime_t time(time_t*);\n')
(d/'kernel32.def').write_text('LIBRARY KERNEL32.dll\nEXPORTS\nGetProcessHeap\nHeapAlloc\nHeapFree\nExitProcess\nGetTickCount\nCreateFileW\nReadFile\nWriteFile\nGetFileSizeEx\nSetFilePointerEx\nCloseHandle\nLoadLibraryA\nGetProcAddress\nFreeLibrary\nMultiByteToWideChar\nWideCharToMultiByte\nAreFileApisANSI\nGetCurrentProcessId\nGetCurrentThreadId\nGetACP\nGetOEMCP\nSetFileApisToOEM\nGetLastError\nInitializeCriticalSection\nEnterCriticalSection\nTryEnterCriticalSection\nLeaveCriticalSection\nDeleteCriticalSection\n')
def run(*a):sp.run(list(map(str,a)),check=True)
run('lld-link','/lib','/machine:x64','/def:'+str(d/'kernel32.def'),'/out:'+str(d/'kernel32.lib'))
objects=[]
for f in [*sorted(d.glob('*.c')),w/'reader.c',Path('runtime/sha256.c'),Path('user/windows8/msi_db.c')]:
    obj=d/(f.stem+'.obj')
    run('clang','--target=x86_64-pc-windows-msvc','-O2','-std=gnu17','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-ffunction-sections','-fdata-sections','-I',d,'-Iinclude','-Iuser/windows8','-c',f,'-o',obj)
    objects.append(obj)
run('lld-link','/machine:x64','/nodefaultlib','/entry:entry','/subsystem:console','/opt:ref','/timestamp:0','/out:'+str(w/'reader.exe'),*objects,d/'kernel32.lib')
