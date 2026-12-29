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

typedef U (__stdcall *Copy)(const W*,const W*,int);
typedef U (__stdcall *Attr)(const W*);
typedef U (__stdcall *Set)(const W*,U);
typedef U (__stdcall *Del)(const W*);
static U out[96];static U *volatile anchor=out;static B seed[128],payload[9100],seen[9200];
static const W *const paths[]={DOC L"copy-original.bin",DOC L"copy-short.bin",DOC L"copy-normal.bin",DOC L"copy-overwrite.bin",DOC L"copy-existing.bin",DOC L"copy-readonly.bin",DOC L"bulk-src.bin",DOC L"bulk-dst.bin"};
static void generate(U k,U size){
 for(U i=0;i<size;i++)payload[i]=seed[(i*3+k*13)%128]^(i>>4)^k;
}
static U write_seed(U k,U size){
 H f=CreateFileW(paths[k],0x40000000,0,0,1,128,0);if(f==(H)-1)return 0;
 generate(k,size);U n=0;
 U ok=WriteFile(f,payload,size,&n,0);return CloseHandle(f)&&ok&&n==size;
}
static U verify(U target,U k,U size){
 H f=CreateFileW(paths[target],0x80000000,1,0,3,128,0);if(f==(H)-1)return 0;
 U n=0;U ok=ReadFile(f,seen,sizeof seen,&n,0);if(!CloseHandle(f)||!ok||n!=size)return 0;
 generate(k,size);
 for(U i=0;i<size;i++)if(seen[i]!=payload[i])return 0;
 return 1;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 Copy copy=(Copy)GetProcAddress(k32,"CopyFileW");
 Attr attr=(Attr)GetProcAddress(k32,"GetFileAttributesW");
 Set set=(Set)GetProcAddress(k32,"SetFileAttributesW");
 Del del=(Del)GetProcAddress(k32,"DeleteFileW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!copy;out[6]=!!attr;out[7]=!!set;out[8]=!!del;
 if(!copy||!attr||!set||!del)goto report;
 InitCommonControls();
 U a=8251+seed[0],b=257+seed[1];out[9]=a;out[10]=b;
 if(!fresh){
   out[11]=write_seed(0,a);out[12]=write_seed(1,b);
   out[13]=write_seed(4,b);out[14]=write_seed(5,b);
   out[15]=set(paths[1],2);out[16]=set(paths[5],1);
   out[17]=copy(paths[0],paths[2],1);
   out[18]=copy(paths[0],paths[3],1);out[19]=verify(3,0,a);
   SetLastError(0);out[20]=copy(paths[0],paths[4],1);out[21]=GetLastError();
   SetLastError(0);out[22]=copy(paths[0],paths[5],0);out[23]=GetLastError();
   SetLastError(0);out[24]=copy(paths[0],paths[0],0);out[25]=GetLastError();
   SetLastError(0);out[26]=copy(DOC L"missing-copy.bin",paths[4],0);out[27]=GetLastError();
   out[28]=copy(paths[1],paths[3],0);
   SetLastError(0);out[29]=copy(paths[6],paths[7],1);out[30]=out[29]?0:GetLastError();
 }
 out[31]=verify(0,0,a);out[32]=verify(1,1,b);
 out[33]=verify(2,0,a);out[34]=verify(3,1,b);
 out[35]=verify(4,4,b);out[36]=verify(5,5,b);
 for(U i=0;i<8;i++)out[37+i]=attr(paths[i]);
 if(fresh){
   out[45]=set(paths[5],128);
   for(U i=0;i<8;i++){
      out[46+i]=del(paths[i]);SetLastError(0);
      out[54+i]=attr(paths[i]);out[62+i]=GetLastError();
   }
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
