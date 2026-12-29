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

typedef U (__stdcall *Temp)(U,W*);
typedef U (__stdcall *Mk)(const W*,void*);
typedef U (__stdcall *Unary)(const W*);
static U out[160];static U *volatile anchor=out;static B seed[128];
static Mk mk;static Unary attr,rm,del;
static W path[128],file[128];
#define ALL L"C:\\Users"
#define OWNER ALL L"\\Owner"
#define CHILD OWNER L"\\QA-Directory"
#define OTHER ALL L"\\QASecond"
static void one(U i,const W *str){
 U *r=out+16+i*6;
 SetLastError(0);r[0]=mk(str,0);r[1]=GetLastError();
 SetLastError(0);r[2]=attr(str);r[3]=r[2]==0xffffffff?GetLastError():0;
 SetLastError(0);r[4]=rm(str);r[5]=GetLastError();
}
static void denied(U i,const W *str,U access,U creation){
 SetLastError(0);H f=CreateFileW(str,access,1,0,creation,128,0);
 out[i]=f==(H)-1;out[i+1]=GetLastError();
 if(f!=(H)-1)CloseHandle(f);
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 rm=(Unary)GetProcAddress(k32,"RemoveDirectoryW");
 attr=(Unary)GetProcAddress(k32,"GetFileAttributesW");
 del=(Unary)GetProcAddress(k32,"DeleteFileW");
 Temp temp=(Temp)GetProcAddress(k32,"GetTempPathW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!mk;out[6]=!!rm;out[7]=!!attr;out[8]=!!del;out[9]=!!temp;
 if(!mk||!rm||!attr||!del||!temp)goto report;
 InitCommonControls();
 one(0,ALL);one(1,OWNER);one(2,L"c:\\uSeRS");one(3,L"C:\\UsErS\\owNER");
 one(4,OTHER);one(5,OTHER L"\\new");one(6,L"C:\\QA-not-allowed");
 denied(58,OTHER L"\\other.bin",0x80000000u,3);
 denied(60,OTHER L"\\new.bin",0x40000000u,1);
 denied(62,ALL L"\\new.bin",0x40000000u,1);
 out[64]=mk(CHILD,0);out[65]=attr(CHILD);out[66]=rm(CHILD);
 U t=temp(120,path);out[67]=t;if(t<3||t>85)goto report;
 for(U i=0;i<8;i++)path[t+i]=(W)('A'+seed[i]%26);
 for(U j=0;j<t+8;j++)file[j]=path[j];
 const W suffix[]=L"\\proof.bin";for(U j=0;j<sizeof(suffix)/2;j++)file[t+8+j]=suffix[j];
 if(!fresh){
    out[68]=mk(path,0);
    f=CreateFileW(file,0x40000000u,0,0,1,128,0);
    out[69]=f!=(H)-1;out[70]=WriteFile(f,seed,128,&n,0);out[71]=n;out[72]=CloseHandle(f);
 }
 out[73]=attr(path);
 f=CreateFileW(file,0x80000000u,1,0,3,128,0);
 out[74]=f!=(H)-1;n=0;
 out[75]=ReadFile(f,out+80,128,&n,0);out[76]=n;out[77]=CloseHandle(f);
 if(fresh){out[78]=del(file);out[79]=rm(path);}
 for(U i=0;i<48;i++)out[112+i]=(U)path[i*2]|((U)path[i*2+1]<<16);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
