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
typedef B* (__cdecl *Alloc)(H);
typedef void (__cdecl *Drop)(B*);
struct RTTI{H vptr;B* cached;B data[128];};
struct Frame{H before;struct RTTI r;H after;};
#ifdef _WIN64
#define RIGHT "??1type_info@@UEAA@XZ"
#define WRONG "??1type_info@@UAE@XZ"
typedef void (*Dtor)(struct RTTI*);
#else
#define RIGHT "??1type_info@@UAE@XZ"
#define WRONG "??1type_info@@UEAA@XZ"
typedef void (__thiscall *Dtor)(struct RTTI*);
#endif
static U out[160];
static U* volatile anchor=out;
static B input[128];
static struct Frame frame;
static H fakev[3];
static void inspect(U j,B* neighbor){
 out[j]=!frame.r.cached;
 out[j+1]=frame.before==(H)0xacbade32&&frame.after==(H)0x164262fe;
 out[j+2]=frame.r.vptr==(H)fakev;
 U matched=0,live=0;
 for(U i=0;i<128;i++){matched+=frame.r.data[i]==input[i];live+=neighbor[i]==(B)(input[i]^0xbd);}
 out[j+3]=matched;out[j+4]=live;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 Dtor destroy=(Dtor)GetProcAddress(dll,RIGHT);
 Alloc alloc=(Alloc)GetProcAddress(dll,"malloc");
 Drop drop=(Drop)GetProcAddress(dll,"free");
 out[3]=!!destroy&&!!alloc&&!!drop;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,WRONG);out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 frame.before=0xacbade32;frame.after=0x164262fe;
 frame.r.vptr=(H)fakev;
 B *cache=alloc(128),*neighbor=alloc(128);
 if(!cache||!neighbor)goto done;
 H oldAddr=(H)cache;
 for(U i=0;i<128;i++){frame.r.data[i]=input[i];cache[i]=(B)('a'+input[i]%26);neighbor[i]=input[i]^0xbd;}
 cache[127]=0;
 out[8]=(U)(H)cache;out[9]=(U)(H)neighbor;out[10]=cache!=neighbor;
 frame.r.cached=cache;
 destroy(&frame.r);
 inspect(64,neighbor);
 B *again=alloc(128);
 if(!again)goto done;
 out[11]=(U)(H)again;out[12]=(H)again==oldAddr;
 for(U i=0;i<128;i++)again[i]=input[i]^0xcf;
 destroy(&frame.r);
 inspect(72,neighbor);
 B *third=alloc(128);
 if(!third)goto done;
 out[13]=third!=again&&third!=neighbor;
 for(U i=0;i<128;i++)third[i]=input[i];
 for(U i=0;i<128;i++)out[14]+=again[i]==(B)(input[i]^0xcf);
 inspect(80,neighbor);
 for(U i=0;i<128;i++)((B*)(out+96))[i]=frame.r.data[i];
 for(U i=0;i<128;i++)((B*)(out+128))[i]=neighbor[i];
 drop(third);drop(again);drop(neighbor);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
