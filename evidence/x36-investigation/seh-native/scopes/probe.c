/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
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
API U FreeLibrary(H);
typedef struct {U code,flags;H nested,address;U count;H arg[15];} Record;
typedef struct {Record *record;void *context;} Packet;
typedef int (__stdcall *Callback)(Packet*);
typedef Callback (__stdcall *Install)(Callback);
typedef void (__stdcall *Raise)(U,U,U,H*);
static U out[192];
static U* volatile anchor=out;
static B input[128];
static H args[2];
static Raise raise;
static U test;
static void capture(Packet *packet,U *row){
 if(!packet||!packet->record||!packet->context)ExitProcess(34);
 Record *r=packet->record;
 row[0]=r->code;row[1]=r->flags;row[2]=!!r->nested;row[3]=!!r->address;row[4]=r->count;
 row[5]=(U)r->arg[0];row[6]=(U)r->arg[1];
}
void marker(U n){
 U *r=out+64+32*test;r[0]=10*r[0]+n;
}
static int __stdcall filter(Packet *packet){
 marker(5);capture(packet,out+64+32*test+16);
 return -1;
}
#if !defined(_WIN64)
typedef struct {H previous,function,table;int level;H frame;} Registration;
typedef int (__cdecl *Dispatch)(Record*,Registration*,void*,void*);
Dispatch handler;
__attribute__((naked)) int __cdecl _except_handler3(Record*r,Registration*f,void*c,void*d){
 __asm__ volatile("jmp *_handler");
}
static H current(void){
 H p;__asm__ volatile("movl %%fs:0,%0":"=r"(p));return p;
}
void trigger(U code);
void fail(U code){
 Registration *f=(Registration*)current();
 U *r=out+64+32*test;r[1]=!!f&&f->function==(H)_except_handler3;r[2]=f->level;r[3]=!!f->table;
 raise(code,0,2,args);
}
int accept(U code,void *info){
 U *r=out+64+32*test;marker(4);
 r[4]=code;capture((Packet*)info,r+8);
 return (int)(test%3)-1;
}
#endif
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 raise=(Raise)GetProcAddress(dll,"RaiseException");
 Install install=(Install)GetProcAddress(dll,"SetUnhandledExceptionFilter");
 H crt=LoadLibraryA("msvcrt.dll");
 out[3]=!!raise&&!!install&&!!crt;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(crt,"MissingSeh296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 SetLastError(0);H address=GetProcAddress(crt,"_except_handler3");out[8]=!!address;
 if(!address)out[9]=GetLastError();
 out[10]=!install(filter);
#if !defined(_WIN64)
 if(!address)goto done;
 handler=(Dispatch)address;
 static Record record;static U ctx[179],aux[8];static U storage[10];
 Registration *f=(Registration*)(storage+2);f->level=-1;f->function=address;
 record.code=0xe0410100u;
 out[11]=handler(&record,f,ctx,aux);
 H previous=current();
#endif
 for(test=0;test<4;test++){
   args[0]=out[16+test]^fresh;args[1]=out[30+test];
   U code=0xe0413200u+test+fresh*16;
#if !defined(_WIN64)
   trigger(code);
   out[64+32*test+5]=current()==previous;
#else
   raise(code,0,2,args);
#endif
   marker(6);
 }
 out[12]=install(0)==filter;
 out[13]=FreeLibrary(crt);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}



