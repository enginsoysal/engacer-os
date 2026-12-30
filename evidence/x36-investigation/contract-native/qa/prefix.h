/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef U (__stdcall *Getter)(void);
typedef U (__stdcall *Setter)(U);
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameW(H,W*,U);


typedef U (__stdcall *Terminate)(H,U);
typedef U (__stdcall *Duplicate)(H,H,H,H*,U,U,U);
#define SELF ((H)-1)

typedef U (__stdcall *Size)(const W*,U*);
typedef U (__stdcall *Read)(const W*,U,U,void*);
typedef U (__stdcall *Query)(const void*,const W*,void**,U*);
static U out[256];static U *volatile anchor=out;static W app[400];static B buf[8192];
static U *val, count;
static void extract(Query q,const W *name,U i,U stride){
 val=0;count=0;SetLastError(0);
 out[i]=!!q(buf,name,(void**)&val,&count);out[i+1]=out[i]?0:GetLastError();out[i+2]=count;
 if(val&&(B*)val>=buf&&count*stride<=80&&(B*)val+count*stride<=buf+out[20]){
    out[i+3]=1;for(U j=0;j<count*stride;j++)((B*)(out+i+4))[j]=((B*)val)[j];
 }
}
