/* Synthetic Win64 scheduling probe; never executed on the host. */
typedef unsigned long long U;
typedef struct {U debug;int lock,recursion;U owner,semaphore,spin;} CRITICAL;
__declspec(dllimport) U CreateThread(void*,U,void*,void*,unsigned,unsigned*);
__declspec(dllimport) unsigned ResumeThread(U);
__declspec(dllimport) void ExitProcess(unsigned);
__declspec(dllimport) unsigned WaitForMultipleObjects(unsigned,const U*,int,unsigned);
__declspec(dllimport) int GetExitCodeThread(U,unsigned*);
__declspec(dllimport) unsigned GetCurrentThreadId(void);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) unsigned TlsAlloc(void);
__declspec(dllimport) int TlsSetValue(unsigned,U);
__declspec(dllimport) U TlsGetValue(unsigned);
__declspec(dllimport) int TlsFree(unsigned);
__declspec(dllimport) void Sleep(unsigned);
__declspec(dllimport) int CloseHandle(U);
__declspec(dllimport) void InitializeCriticalSection(CRITICAL*);
__declspec(dllimport) void EnterCriticalSection(CRITICAL*);
__declspec(dllimport) void LeaveCriticalSection(CRITICAL*);
__declspec(dllimport) U GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(U,const void*,unsigned,unsigned*,void*);
__declspec(dllimport) U CreateEventW(void*,int,int,const unsigned short*);
__declspec(dllimport) U OpenEventW(unsigned,int,const unsigned short*);
__declspec(dllimport) int SetEvent(U);
__declspec(dllimport) U CreateSemaphoreW(void*,int,int,const unsigned short*);
__declspec(dllimport) int ReleaseSemaphore(U,int,int*);
__declspec(dllimport) unsigned WaitForSingleObject(U,unsigned);
__declspec(dllimport) U CreateWaitableTimerW(void*,int,const unsigned short*);
__declspec(dllimport) int SetWaitableTimer(U,const long long*,int,void*,void*,int);
__declspec(dllimport) int CancelWaitableTimer(U);
static U wake_event;
static CRITICAL gate;
static unsigned tls,counter,ids[4];
static unsigned worker(void*arg){
 unsigned n=(unsigned)(U)arg;
 if(n==4){Sleep(30);if(!SetEvent(wake_event))ExitProcess(30);return 91;}
 if(TlsGetValue(tls))ExitProcess(31);ids[n]=GetCurrentThreadId();if(!TlsSetValue(tls,100+n))ExitProcess(11);
 for(unsigned i=0;i<40;++i){EnterCriticalSection(&gate);EnterCriticalSection(&gate);++counter;LeaveCriticalSection(&gate);LeaveCriticalSection(&gate);Sleep(10);if(TlsGetValue(tls)!=100+n)ExitProcess(12);}
 return 20+n;
}
#ifdef PREEMPTION_PROBE
__declspec(dllimport) int GetThreadPriority(U);
__declspec(dllimport) int SetThreadPriority(U,int);
static U priority_release,priority_ready[2];
static unsigned dispatch_count,dispatch_order[2];
static unsigned priority_worker(void *arg) {
 unsigned id=(unsigned)(U)arg;
 if(!SetEvent(priority_ready[id])||WaitForSingleObject(priority_release,5000)!=0)
  ExitProcess(61);
 unsigned slot=__atomic_fetch_add(&dispatch_count,1u,__ATOMIC_RELAXED);
 if(slot>=2)ExitProcess(62);
 dispatch_order[slot]=id;
 return 80u+id;
}
static void check_priority(unsigned high) {
 dispatch_count=0;
 priority_release=CreateEventW(0,1,0,0);
 priority_ready[0]=CreateEventW(0,1,0,0);
 priority_ready[1]=CreateEventW(0,1,0,0);
 if(!priority_release||!priority_ready[0]||!priority_ready[1])ExitProcess(63);
 U threads[2];
 for(unsigned i=0;i<2;++i){
  int priority=i==high?2:-2;
  threads[i]=CreateThread(0,0,priority_worker,(void*)(U)i,4,0);
  if(!threads[i]||GetThreadPriority(threads[i])!=0||!SetThreadPriority(threads[i],priority)
     ||GetThreadPriority(threads[i])!=priority)ExitProcess(64);
 }
 if(ResumeThread(threads[0])!=1||ResumeThread(threads[1])!=1
    ||WaitForMultipleObjects(2,priority_ready,1,5000)!=0||dispatch_count
    ||!SetEvent(priority_release)||WaitForMultipleObjects(2,threads,1,5000)!=0)
  ExitProcess(65);
 char trace[]="M142_PRIORITY_ORDER ? ?\n";
 trace[20]=(char)('0'+dispatch_order[0]);
 trace[22]=(char)('0'+dispatch_order[1]);
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),trace,sizeof(trace)-1,&written,0)
    ||written!=sizeof(trace)-1)ExitProcess(66);
 if(dispatch_count!=2||dispatch_order[0]!=high||dispatch_order[1]==high)ExitProcess(67);
 for(unsigned i=0;i<2;++i){
  unsigned code;
  if(!GetExitCodeThread(threads[i],&code)||code!=80u+i
     ||!CloseHandle(threads[i])||!CloseHandle(priority_ready[i]))ExitProcess(68);
 }
 if(!CloseHandle(priority_release))ExitProcess(69);
}
static unsigned turn;
static unsigned exchange(unsigned mine) {
 for (unsigned round=0;round<16;++round) {
  while (__atomic_load_n(&turn,__ATOMIC_ACQUIRE)!=mine) {}
  __atomic_store_n(&turn,1u-mine,__ATOMIC_RELEASE);
 }
 return 70u+mine;
}
static unsigned partner(void *ignored) {
 (void)ignored;
 return exchange(1);
}
static void check_preemption(void) {
 U thread=CreateThread(0,0,partner,0,0,0);
 if(!thread||exchange(0)!=70||WaitForSingleObject(thread,5000)!=0)ExitProcess(50);
 unsigned result;
 if(!GetExitCodeThread(thread,&result)||result!=71||!CloseHandle(thread))ExitProcess(51);
 static const char message[]="M142_CPU_ONLY_32_HANDOFFS_PASS\n";
 unsigned written;
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&written,0)
    ||written!=sizeof(message)-1)ExitProcess(52);
}
#endif
void entry(void);
void* volatile relocation_anchor=&entry;
void entry(void){
#ifdef PREEMPTION_PROBE
 check_preemption();
 check_priority(0);
 check_priority(1);
#endif
 tls=TlsAlloc();if(tls==~0u)ExitProcess(1);
 InitializeCriticalSection(&gate);TlsSetValue(tls,42);
 U threads[4];unsigned main_id=GetCurrentThreadId();
 for(unsigned i=0;i<4;++i){threads[i]=CreateThread(0,0,worker,(void*)(U)i,4,0);if(!threads[i])ExitProcess(2);}
 if(WaitForMultipleObjects(4,threads,1,0)!=258)ExitProcess(3);
 for(unsigned i=0;i<4;++i)if(ResumeThread(threads[i])!=1)ExitProcess(4);
 unsigned join=WaitForMultipleObjects(4,threads,1,10000);if(join!=0){char debug[80]="M142_JOIN_DEBUG ";unsigned values[3]={join,GetLastError(),counter},at=16;for(unsigned i=0;i<3;++i){for(unsigned n=0;n<8;++n){unsigned digit=(values[i]>>(28-4*n))&15;debug[at++]=(char)(digit<10?'0'+digit:'a'+digit-10);}debug[at++]=' ';}debug[at++]='\n';unsigned wrote;WriteFile(GetStdHandle((unsigned)-11),debug,at,&wrote,0);ExitProcess(5);}
 if(counter!=160||TlsGetValue(tls)!=42)ExitProcess(6);
 for(unsigned i=0;i<4;++i){unsigned code;if(!GetExitCodeThread(threads[i],&code)||code!=20+i||!ids[i]||ids[i]==main_id)ExitProcess(7);for(unsigned j=0;j<i;++j)if(ids[i]==ids[j])ExitProcess(8);if(!CloseHandle(threads[i]))ExitProcess(9);}
 for(unsigned repeat=0;repeat<24;++repeat){U h=CreateThread(0,0,worker,0,0,0);if(!h||WaitForSingleObject(h,10000)!=0||!CloseHandle(h)||CloseHandle(h))ExitProcess(32);}
 U events[2]={CreateEventW(0,0,1,0),CreateEventW(0,0,0,0)};
 if(!events[0]||!events[1]||WaitForMultipleObjects(2,events,1,0)!=258||WaitForSingleObject(events[0],0)!=0||WaitForSingleObject(events[0],0)!=258)ExitProcess(33);
 if(!SetEvent(events[1])||WaitForMultipleObjects(2,events,0,0)!=1)ExitProcess(34);
 static const unsigned short name[]={'M','1','4','2',0};U named=CreateEventW(0,1,0,name),opened=OpenEventW(0x100002,0,name);
 if(!named||!opened||named==opened||!CloseHandle(named)||!SetEvent(opened)||WaitForSingleObject(opened,0)!=0||WaitForSingleObject(opened,0)!=0||!CloseHandle(opened))ExitProcess(35);
 wake_event=events[1];U producer=CreateThread(0,0,worker,(void*)(U)4,0,0);
 if(!producer||WaitForSingleObject(wake_event,1000)!=0||WaitForSingleObject(producer,1000)!=0||!CloseHandle(producer))ExitProcess(36);
 U sem=CreateSemaphoreW(0,1,2,0);int previous=-1;
 if(!sem||WaitForSingleObject(sem,0)!=0||WaitForSingleObject(sem,0)!=258||!ReleaseSemaphore(sem,2,&previous)||previous||ReleaseSemaphore(sem,1,0)||WaitForSingleObject(sem,0)!=0||WaitForSingleObject(sem,0)!=0||WaitForSingleObject(sem,0)!=258||!CloseHandle(sem))ExitProcess(37);
 U timer=CreateWaitableTimerW(0,0,0);long long due=-200000;
 if(!timer||!SetWaitableTimer(timer,&due,0,0,0,0)||WaitForSingleObject(timer,1000)!=0||WaitForSingleObject(timer,0)!=258)ExitProcess(38);
 due=-100000;if(!SetWaitableTimer(timer,&due,10,0,0,0)||WaitForSingleObject(timer,1000)!=0||WaitForSingleObject(timer,1000)!=0||!CancelWaitableTimer(timer)||WaitForSingleObject(timer,30)!=258||!CloseHandle(timer))ExitProcess(39);
 if(!CloseHandle(events[0])||!CloseHandle(events[1]))ExitProcess(40);
 if(!TlsFree(tls))ExitProcess(10);
 static const char idle[]="M142_SLEEP_IDLE_BEGIN\n";unsigned idle_wrote;WriteFile(GetStdHandle((unsigned)-11),idle,sizeof(idle)-1,&idle_wrote,0);Sleep(1000);
 static const char ok[]="M142_THREADS_TLS_WAIT_SLEEP_LOCK_PASS\n";unsigned wrote;WriteFile(GetStdHandle((unsigned)-11),ok,sizeof(ok)-1,&wrote,0);ExitProcess(0);
}
