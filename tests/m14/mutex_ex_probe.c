#include <stdint.h>
typedef void *handle;
typedef uint16_t wide;
__declspec(dllimport) handle CreateMutexExW(const void *,const wide *,unsigned,unsigned);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) unsigned WaitForSingleObject(handle,unsigned);
__declspec(dllimport) int ReleaseMutex(handle);
__declspec(dllimport) int CloseHandle(handle);
__declspec(dllimport) handle CreateThread(void *,uintptr_t,unsigned (*)(void *),void *,unsigned,unsigned *);
__declspec(dllimport) int GetExitCodeThread(handle,unsigned *);
__declspec(dllimport) handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
static unsigned worker(void *mutex){
    unsigned result=WaitForSingleObject(mutex,0);
    if(!result&&!ReleaseMutex(mutex))return 999;
    return result;
}
static unsigned run_worker(handle mutex){
    handle thread=CreateThread(0,0,worker,mutex,0,0);
    unsigned result=999;
    if(!thread||WaitForSingleObject(thread,5000)||!GetExitCodeThread(thread,&result)||!CloseHandle(thread))
        ExitProcess(88);
    return result;
}
void entry(void);
void *volatile relocation=&entry;
void entry(void){
    static const wide name[]={'E','n','g','a','c','e','r','M','u','t','e','x','E','x','T','e','s','t',0};
    handle owner=CreateMutexExW(0,name,1,0x100000);
    if(!owner)ExitProcess(81);
    handle alias=CreateMutexExW(0,name,1,1);
    if(!alias||GetLastError()!=183)ExitProcess(82);
    if(WaitForSingleObject(alias,0)!=UINT32_MAX||GetLastError()!=5)ExitProcess(83);
    if(run_worker(owner)!=258||!ReleaseMutex(owner)||run_worker(owner)!=0)ExitProcess(84);
    if(!CloseHandle(alias)||!CloseHandle(owner))ExitProcess(85);
    static const char message[]="M14_MUTEX_EX_PASS\n";
    unsigned wrote=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&wrote,0)||
       wrote!=sizeof(message)-1)ExitProcess(86);
    ExitProcess(0);
}
