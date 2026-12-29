/* Synthetic Windows ABI caller. Targets confined to a fresh subfolder on a disposable disk. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define ROOT DOC L"OwnedFop"
#define BASE ROOT L"\\"
#define FILEA BASE L"alpha.bin"
#define TREE BASE L"target"
#define INNER TREE L"\\child"
#define LEAF INNER L"\\leaf.bin"
#define FIRST TREE L"\\first.bin"
#define CONTROL BASE L"control.bin"
#define BLOCKED BASE L"locked.bin"
#define BAD ((H)-1)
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
API U CreateDirectoryW(const W*,void*);
API U GetFileAttributesW(const W*);
static U out[160];static U *volatile anchor=out;static B input[128],cmp[128];
static U deny[17]={0x80040001,0,0,0,20,0x00300002,2,
 0x00140001,6,0x101,0x01000000,0,
 0x00140000,0x10000000,0x101,0x01000000,0};
#if !defined(_WIN64)
#pragma pack(push,1)
#endif
typedef struct {H owner;U op;const W *from,*to;W flags;U aborted;H maps,title;} Op;
#if !defined(_WIN64)
#pragma pack(pop)
#endif
_Static_assert(sizeof(Op)==(sizeof(H)==4?30:56),"ABI size");
_Static_assert(__builtin_offsetof(Op,aborted)==(sizeof(H)==4?18:36),"ABI aborted");
static U (__stdcall *remove_files)(Op*);
static U (__stdcall *set)(const W*,U,void*);
static void attempt(const W *path,U i){
 Op t;
 t.owner=t.maps=t.title=0;t.op=3;t.from=path;t.to=0;t.flags=0x614;t.aborted=51;
 out[i]=remove_files(&t);out[i+1]=t.aborted;
}
static U write_data(const W*path){
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);
 U n=0;if(f==BAD)return 0;
 U success=WriteFile(f,input,128,&n,0);
 return CloseHandle(f)&&success&&n==128;
}
static U matches(const W*path){
 H f=CreateFileW(path,0x80000000,1,0,3,0,0);U n=0;
 if(f==BAD)return 0;
 U success=ReadFile(f,cmp,128,&n,0);
 if(!CloseHandle(f)||!success||n!=128)return 0;
 for(U i=0;i<128;i++)if(input[i]!=cmp[i])return 0;
 return 1;
}
static U missing(const W*path){
 H f=CreateFileW(path,0x80000000,1,0,3,0,0);
 if(f!=BAD){CloseHandle(f);return 0;}
 return GetLastError();
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=BAD;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("SHELL32.dll"),sec=LoadLibraryA("ADVAPI32.dll");out[2]=!!dll;out[4]=!!sec;
 remove_files=(void*)GetProcAddress(dll,"SHFileOperationW");
 set=(void*)GetProcAddress(sec,"SetFileSecurityW");
 out[3]=remove_files&&set;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"UnknownOp");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 if(!fresh){
  out[8]=CreateDirectoryW(ROOT,0);out[9]=CreateDirectoryW(TREE,0);out[10]=CreateDirectoryW(INNER,0);
  out[11]=write_data(FILEA);out[12]=write_data(LEAF);out[13]=write_data(FIRST);
  out[14]=write_data(CONTROL);out[15]=write_data(BLOCKED);
  out[48]=set(BLOCKED,4,deny);
 }
 out[49]=matches(FILEA);out[50]=matches(LEAF);out[51]=matches(FIRST);
 out[52]=matches(CONTROL);out[53]=matches(BLOCKED);
 if(out[49]&&out[50]&&out[51]&&out[52]&&out[53]){
  attempt(BASE L"absent.bin\0",60);
  attempt(FILEA L"\0" BASE L"*.bin\0",62);out[64]=matches(FILEA);
  attempt(FILEA L"\0relative\0",65);out[67]=matches(FILEA);
  attempt(BLOCKED L"\0",68);out[70]=matches(BLOCKED);
  if(fresh){
   attempt(FILEA L"\0" TREE L"\0",71);
   out[73]=missing(FILEA);out[74]=missing(LEAF);out[75]=missing(FIRST);
   out[76]=GetFileAttributesW(INNER);out[77]=GetFileAttributesW(TREE);
  }
  out[78]=matches(CONTROL);out[79]=matches(BLOCKED);
 }
 done:
 out[56]=FreeLibrary(dll);out[57]=FreeLibrary(sec);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
