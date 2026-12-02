#ifdef FRAMEWORK_DLL1412
__declspec(dllexport) unsigned FrameworkValue(void) { return 1412; }
#else
#include <stdint.h>
__declspec(dllimport) unsigned FrameworkValue(void);
__declspec(dllimport) uint64_t GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(uint64_t,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) void ExitProcess(unsigned);
void entry(void) {
    static const char message[]="M1412_PRIVATE_FRAMEWORK_DLL_PASS\n";
    unsigned written=0;
    if(FrameworkValue()!=1412)ExitProcess(1);
    ExitProcess(WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0)
                &&written==sizeof(message)-1?0:2);
}
#endif
