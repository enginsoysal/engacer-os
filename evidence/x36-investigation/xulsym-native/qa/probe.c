#include "prefix.h"
typedef struct {U size,type;H reserved[2];U index,bytes;H base;U flags;H value,address;U reg,scope,tag,len,cap;B name[64];} Info;
_Static_assert(__builtin_offsetof(Info,name)==84,"symbol name");
API H GetCurrentProcess(void);
API U SymInitialize(H,const char*,U);
API U SymCleanup(H);
API U SymFromAddr(H,H,H*,Info*);

static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static H process,mod;
static void check(H pc,U delta,const char*name){
 Info s;for(U i=0;i<sizeof s;i++)((B*)&s)[i]=0xcd;
 s.size=88;s.cap=63;H displacement=(H)-1;
 add(SymFromAddr(process,pc+delta,&displacement,&s));
 if(name){
   add(s.base==mod);add(s.address==pc);add(displacement==delta);
   U i=0;while(name[i]&&name[i]==s.name[i])i++;
   add(name[i]==0&&s.name[i]==0);add(s.len==i);add(s.name[63]==0xcd);
 }
}
void entry(void){
 InitCommonControls();process=GetCurrentProcess();mod=LoadLibraryA("myqa.dll");
 H a=GetProcAddress(mod,"tag"),b=GetProcAddress(mod,"marker243");
 if(!mod||!a||!b||a==b)ExitProcess(81);
 add(a-mod);add(b-mod);
 add(((U(*)(U))a)(42));add(((U(*)(U))b)(15));
 check(a,0,0);add(SymInitialize(process,0,1));
 check(a,0,"tag");check(a,3,"tag");check(b,3,"marker243");
 check(7,0,0);add(SymCleanup(process));check(b,0,0);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
