/* Run against the installed desktop runtime, with a randomized completion key. */
#include <stdint.h>
typedef uint64_t H;
typedef struct {H key,overlap,status;unsigned bytes;} Entry;
#define API __declspec(dllimport)
API int GetProcessPriorityBoost(H,int *);
API int SetProcessPriorityBoost(H,int);
API int WerGetFlags(H,unsigned *);
API int WerSetFlags(unsigned);
API H CreateWaitableTimerA(void *,int,const char *);
API H CreateWaitableTimerExW(void *,const unsigned short *,unsigned,unsigned);
API int SetWaitableTimer(H,const int64_t *,int,void *,void *,int);
API unsigned WaitForSingleObject(H,unsigned);
API H CreateIoCompletionPort(H,H,H,unsigned);
API int PostQueuedCompletionStatus(H,unsigned,H,H);
API int GetQueuedCompletionStatusEx(H,Entry *,unsigned,unsigned *,unsigned,int);
API int GetQueuedCompletionStatus(H,unsigned *,H *,H *,unsigned);
API int CloseHandle(H);
API H GetStdHandle(unsigned);
API unsigned GetLastError(void);
API int WriteFile(H,const void *,unsigned,unsigned *,void *);
API void ExitProcess(unsigned);
static const char marker[]="x64 timer and completion checks passed\n";
static const char *volatile message=marker;
API H LoadLibraryExW(const unsigned short *,H,unsigned);
API void *GetProcAddress(H,const char *);
void entry(void){
 H lib=LoadLibraryExW(L"bcryptprimitives.dll",0,0x800);
 if(!lib)ExitProcess(40);
 int (*rng)(void *,H)=(int (*)(void *,H))GetProcAddress(lib,"ProcessPrng");
 H samples[2]={0};
 if(!rng||rng(0,8)||!rng(samples,sizeof(samples))||samples[0]==samples[1])ExitProcess(41);
 lib=LoadLibraryExW(L"winmm.dll",0,0x800);
 unsigned (*begin)(unsigned)=GetProcAddress(lib,"timeBeginPeriod");
 unsigned (*end)(unsigned)=GetProcAddress(lib,"timeEndPeriod");
 unsigned (*caps)(unsigned *,unsigned)=GetProcAddress(lib,"timeGetDevCaps");
 unsigned range[2];
 if(!begin||!end||!caps||caps(range,8)||range[0]!=10||range[1]!=10)ExitProcess(42);
 if(begin(1)!=97||end(10)!=97||begin(10)||begin(10)||end(10)||end(10)||end(10)!=97)ExitProcess(43);
 int disabled=-1;
 unsigned flags=99;
 if(!GetProcessPriorityBoost(UINT64_MAX,&disabled)||disabled)ExitProcess(30);
 if(!SetProcessPriorityBoost(UINT64_MAX,1)||!GetProcessPriorityBoost(UINT64_MAX,&disabled)||!disabled)ExitProcess(31);
 if(SetProcessPriorityBoost(0,0)||GetLastError()!=6)ExitProcess(32);
 if(!SetProcessPriorityBoost(UINT64_MAX,0)||!GetProcessPriorityBoost(UINT64_MAX,&disabled)||disabled)ExitProcess(33);
 if(WerGetFlags(UINT64_MAX,&flags)||flags||WerSetFlags(0x20))ExitProcess(34);
 if(WerGetFlags(UINT64_MAX,&flags)||flags!=0x20||!WerSetFlags(0x80000000u))ExitProcess(35);
 if(WerGetFlags(UINT64_MAX,&flags)||flags!=0x20||!WerGetFlags(0,&flags)||WerSetFlags(0))ExitProcess(36);
 H a=CreateWaitableTimerA(0,0,"Local\\TimerCheck");
 H b=CreateWaitableTimerExW(0,0,1,0x1f0003);
 H read=CreateWaitableTimerExW(0,0,0,0x100000);
 int64_t due=-200000;
 if(!a||!b||!read||WaitForSingleObject(a,0)!=258)ExitProcess(10);
 if(SetWaitableTimer(read,&due,0,0,0,0)||GetLastError()!=5)ExitProcess(11);
 if(CreateWaitableTimerExW(0,0,4,0x1f0003)||GetLastError()!=87)ExitProcess(12);
 if(!SetWaitableTimer(a,&due,0,0,0,0)||WaitForSingleObject(a,3000)||WaitForSingleObject(a,0)!=258)ExitProcess(13);
 if(!SetWaitableTimer(b,&due,0,0,0,0)||WaitForSingleObject(b,3000)||WaitForSingleObject(b,0))ExitProcess(14);
 if(!CloseHandle(a)||!CloseHandle(b)||!CloseHandle(read))ExitProcess(15);
 H port=CreateIoCompletionPort(UINT64_MAX,0,0,0);
 Entry out[2];
 unsigned n=9;
 if(!port||GetQueuedCompletionStatusEx(port,out,2,&n,0,0)||GetLastError()!=258||n)ExitProcess(20);
 for(unsigned i=0;i<3;i++)if(!PostQueuedCompletionStatus(port,700+i,KEY+i,900+i))ExitProcess(21);
 if(GetQueuedCompletionStatusEx(port,out,0,&n,0,0)||GetLastError()!=87)ExitProcess(22);
 if(!GetQueuedCompletionStatusEx(port,out,2,&n,100,0)||n!=2)ExitProcess(23);
 for(unsigned i=0;i<2;++i){
  if(out[i].key!=KEY+i||out[i].overlap!=900+i||out[i].bytes!=700+i||out[i].status)ExitProcess(24);
 }
 H key,overlap;
 if(!GetQueuedCompletionStatus(port,&n,&key,&overlap,0)||n!=702||key!=KEY+2||overlap!=902)ExitProcess(25);
 if(!CloseHandle(port))ExitProcess(2600+GetLastError());
 if(GetQueuedCompletionStatusEx(port,out,2,&n,0,0))ExitProcess(2700);
 if(GetLastError()!=6)ExitProcess(2800+GetLastError());
 unsigned sent;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(marker)-1,&sent,0)||sent!=sizeof(marker)-1)ExitProcess(27);
 ExitProcess(0);
}
