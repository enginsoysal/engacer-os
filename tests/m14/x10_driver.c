/* Test-only caller for an installed command line tool. No file writes or
 * generated output. Only the guest child can create the requested project. */
#include <stdint.h>
typedef uint16_t W;
typedef uint64_t H;
typedef struct {H process,thread;unsigned pid,tid;} info;
#define API __declspec(dllimport)
API int CreateProcessW(const W*,W*,void*,void*,int,unsigned,void*,const W*,void*,info*);
API unsigned WaitForSingleObject(H,unsigned);
API int GetExitCodeProcess(H,unsigned*);
API int CloseHandle(H);
API unsigned GetLastError(void);
API __declspec(noreturn) void ExitProcess(unsigned);
static W command[]=L"\"C:\\Program Files\\CMake\\bin\\cmake.exe\" -S \"C:\\Users\\Owner\\Documents\\fixture\" -B \"C:\\Users\\Owner\\Documents\\result\" -G \"MinGW Makefiles\" -DCMAKE_MAKE_PROGRAM=\"C:/Program Files/CMake/mingw32-make.exe\"";
static uint64_t startup[13]={104};
void entry(void){
 info child;
 if(!CreateProcessW(0,command,0,0,0,0x08000000,0,0,startup,&child))
  ExitProcess(0x10000|GetLastError());
 if(WaitForSingleObject(child.process,480000)!=0)ExitProcess(0x20000);
 unsigned code;
 if(!GetExitCodeProcess(child.process,&code))ExitProcess(0x30000|GetLastError());
 if(!CloseHandle(child.process)||!CloseHandle(child.thread))ExitProcess(0x40000);
 ExitProcess(code);
}
