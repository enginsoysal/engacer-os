/* Exercise two protected Windows process contexts on a shared VirGL adapter. */
#include <stdint.h>

typedef uint64_t H;
typedef uint16_t W;
__declspec(dllimport) H EngacerGpuCreateContext(void);
__declspec(dllimport) int EngacerGpuClear(H,uint32_t);
__declspec(dllimport) int EngacerGpuReadPixels(H,uint32_t *,unsigned);
__declspec(dllimport) int EngacerGpuDeleteContext(H);
__declspec(dllimport) const W *GetCommandLineW(void);
__declspec(dllimport) H CreateEventW(void *,int,int,const W *);
__declspec(dllimport) H OpenEventW(unsigned,int,const W *);
__declspec(dllimport) int SetEvent(H);
__declspec(dllimport) int CreateProcessW(const W *,W *,void *,void *,int,unsigned,
                                        void *,const W *,void *,void *);
__declspec(dllimport) unsigned WaitForSingleObject(H,unsigned);
__declspec(dllimport) int GetExitCodeProcess(H,unsigned *);
__declspec(dllimport) int CloseHandle(H);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) H GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(H,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);

void entry(void);
void *volatile relocation1413=&entry;
static const W ready_name[]=L"EngacerGpu1413Ready", continue_name[]=L"EngacerGpu1413Continue";
static const char digits[]="0123456789abcdef";

static void check_pixels(H handle,uint32_t color,unsigned code){
    uint32_t pixels[16];
    if(!EngacerGpuReadPixels(handle,pixels,16))ExitProcess(code);
    for(unsigned i=0;i<16;++i)if(pixels[i]!=color)ExitProcess(code+1);
}

static void child_case(const W *text){
    H foreign=0;
    for(unsigned i=0;i<16;++i){
        unsigned value=0;
        while(value<16&&text[i]!=(W)digits[value])++value;
        if(value==16)ExitProcess(81);
        foreign=(foreign<<4)|value;
    }
    if(EngacerGpuClear(foreign,0xff0000ffu)||GetLastError()!=6)ExitProcess(82);
    H own=EngacerGpuCreateContext();
    if(!own||!EngacerGpuClear(own,0xff00ff00u))ExitProcess(83);
    check_pixels(own,0xff00ff00u,84);
    H ready=OpenEventW(0x1f0003,0,ready_name),resume=OpenEventW(0x1f0003,0,continue_name);
    if(!ready||!resume||!SetEvent(ready)||WaitForSingleObject(resume,15000))ExitProcess(86);
    check_pixels(own,0xff00ff00u,87);
    if(!CloseHandle(ready)||!CloseHandle(resume))ExitProcess(89);
    /* Process teardown owns the green context. */
    ExitProcess(0);
}

void entry(void){
    const W *line=GetCommandLineW();
    unsigned size=0;
    while(line[size])++size;
    if(size>=17&&line[size-1]=='!')child_case(line+size-17);
    H own=EngacerGpuCreateContext();
    if(!own||!EngacerGpuClear(own,0xffff0000u))ExitProcess(90);
    check_pixels(own,0xffff0000u,91);
    H ready=CreateEventW(0,1,0,ready_name),resume=CreateEventW(0,1,0,continue_name);
    if(!ready||!resume)ExitProcess(93);
    W command[]=L"\"C:\\Program Files\\7-Zip\\7zFM.exe\" 0000000000000000!";
    unsigned first=sizeof(command)/sizeof(*command)-18;
    for(unsigned i=0;i<16;++i)command[first+i]=(W)digits[(own>>((15-i)*4))&15];
    H startup[13]={104};
    struct { H process,thread; unsigned pid,tid; } child={0};
    if(!CreateProcessW(0,command,0,0,0,0x08000000,0,0,startup,&child))ExitProcess(94);
    if(WaitForSingleObject(ready,15000))ExitProcess(95);
    check_pixels(own,0xffff0000u,96);
    if(!EngacerGpuDeleteContext(own)||EngacerGpuClear(own,0)||GetLastError()!=6)ExitProcess(98);
    unsigned result=~0u;
    if(!SetEvent(resume)||WaitForSingleObject(child.process,15000)||
       !GetExitCodeProcess(child.process,&result))ExitProcess(99);
    if(result)ExitProcess(result);
    if(!CloseHandle(child.process)||!CloseHandle(child.thread)||
       !CloseHandle(ready)||!CloseHandle(resume))ExitProcess(100);
    static const char message[]="M1413_GPU_PROCESS_ISOLATION_PASS\n";
    unsigned written=0;
    if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0)||
       written!=sizeof(message)-1)ExitProcess(101);
    ExitProcess(0);
}
