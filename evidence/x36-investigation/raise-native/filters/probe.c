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
static U out[160];
static U* volatile anchor=out;
static B input[128];
static H args[15];
static U exists(const W *path){
 H f=CreateFileW(path,0x80000000,1,0,3,0,0);
 if(f==(H)-1)return 0;
 CloseHandle(f);return 1;
}
static void save(const W *path){
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(33);
}
static int __stdcall filter(Packet *packet){
 if(!packet||!packet->record||!packet->context||out[8]>1)ExitProcess(34);
 Record *r=packet->record;
 U *row=out+64+40*out[8]++;
 row[0]=r->code;row[1]=r->flags;row[2]=!!r->nested;row[3]=!!r->address;row[4]=r->count;
 for(U i=0;i<r->count&&i<15;i++){
   row[5+i*2]=(U)r->arg[i];row[6+i*2]=(U)(((unsigned long long)r->arg[i])>>32);
 }
 if(out[5]==2)save(DOC L"fatal.bin");
 return -1;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 U fresh=exists(DOC L"report.bin")+exists(DOC L"restart.bin")+exists(DOC L"fatal.bin");
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Raise raise=(Raise)GetProcAddress(dll,"RaiseException");
 Install install=(Install)GetProcAddress(dll,"SetUnhandledExceptionFilter");
 out[3]=!!raise&&!!install;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingRaise296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<15*sizeof(H);i++)((B*)args)[i]=input[i]^fresh;
 U code=0xe0413100u+fresh;
 if(fresh==3){save(DOC L"unhandled.bin");raise(code,0,0,0);ExitProcess(35);}
 out[9]=!install(filter);
 raise(code,fresh==2,15,args);
 out[10]=1;
 raise(code+16,0,0,0);
 out[11]=1;
 out[12]=install(0)==filter;
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


