__declspec(dllimport) int _crt_atexit(void (*)(void));
__declspec(dllimport) void _c_exit(void),_cexit(void);
__declspec(dllimport) void _register_thread_local_exe_atexit_callback(void (*)(void*,unsigned,void*));
__declspec(dllimport) void ExitProcess(unsigned);
static volatile unsigned events;
static void mark(void){events=events*10+2;}
static void detach(void *a,unsigned b,void *c){events=events*10+(!a&&!b&&!c?1:9);}
void start(void){
 _register_thread_local_exe_atexit_callback(detach);
 if(_crt_atexit(mark))ExitProcess(99);
 _c_exit();
 if(events)ExitProcess(98);
 _cexit();
 unsigned before=events;
 _cexit();
 ExitProcess(before*100+events);
}
