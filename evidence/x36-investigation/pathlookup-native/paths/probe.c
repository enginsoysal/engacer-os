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

typedef U (__stdcall *Short)(const W*,W*,U);
typedef U (__stdcall *Search)(const W*,const W*,const W*,U,W*,W**);
typedef U (__stdcall *Mk)(const W*,void*);
typedef U (__stdcall *Del)(const W*);
#define A DOC L"QA Alpha"
#define BETA DOC L"QA Second"
#define LEAF L"R\u00e9sum\u00e9 \u03a9 long file"
#define SUFFIX L".bin"
#define FILEA A L"\\" LEAF SUFFIX
#define FILEB BETA L"\\" LEAF SUFFIX
static const W *const paths[]={FILEA,FILEB};
static U out[1088];static U *volatile anchor=out;static B seed[128];
static Short shortname;static Search search;
static W dest[96];
static void one(U i,const W *dirs,const W *leaf,const W *ext,U cap,int inplace){
 U *r=out+32+i*64;
 W *part=dest+95;
 for(U j=0;j<96;j++)dest[j]=0x6acd;
 if(inplace){U j=0;do {dest[1+j]=leaf[j];}while(leaf[j++]);leaf=dest+1;}
 SetLastError(0);
 if(!dirs)r[0]=shortname(leaf,cap?dest+1:0,cap);
 else r[0]=search(dirs,leaf,ext,cap,cap?dest+1:0,&part);
 r[1]=r[0]?0:GetLastError();
 r[2]=part?(U)(((H)part-(H)(dest+1))/2):0xffffffffu;
 for(U j=0;j<48;j++)r[3+j]=(U)dest[j*2]|((U)dest[j*2+1]<<16);
 if(r[0]&&r[0]<cap){
    H f=CreateFileW(dest+1,0x80000000u,1,0,3,128,0);r[51]=f!=(H)-1;
    U n=0;r[52]=ReadFile(f,r+55,32,&n,0);r[53]=n;r[54]=CloseHandle(f);
 }
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 shortname=(Short)GetProcAddress(k32,"GetShortPathNameW");
 search=(Search)GetProcAddress(k32,"SearchPathW");
 Mk mk=(Mk)GetProcAddress(k32,"CreateDirectoryW");
 Del rmdir=(Del)GetProcAddress(k32,"RemoveDirectoryW");
 Del del=(Del)GetProcAddress(k32,"DeleteFileW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!shortname;out[6]=!!search;out[7]=!!mk;out[8]=!!rmdir;out[9]=!!del;
 if(!shortname||!search||!mk||!rmdir||!del)goto report;
 InitCommonControls();
 if(!fresh){
   out[10]=mk(A,0);out[11]=mk(BETA,0);
   for(U i=0;i<2;i++){
      f=CreateFileW(paths[i],0x40000000,0,0,1,128,0);
      U *r=out+12+i*4;r[0]=f!=(H)-1;n=0;
      r[1]=WriteFile(f,seed+i*32,32,&n,0);r[2]=n;r[3]=CloseHandle(f);
   }
 }
 const W *ab=A L";" BETA,*ba=BETA L";" A;
 if(fresh){const W *swap=ab;ab=ba;ba=swap;}
 one(0,0,FILEA,0,0,0);one(1,0,FILEA,0,3,0);
 one(2,0,FILEA,0,94,0);one(3,0,FILEB,0,94,1);
 one(4,0,A L"\\absent.bin",0,94,0);
 one(5,ab,LEAF,SUFFIX,94,0);
 one(6,ba,LEAF,SUFFIX,94,0);
 one(7,ab,LEAF SUFFIX,L".wrong",94,0);
 one(8,ab,LEAF,SUFFIX,0,0);
 one(9,ab,LEAF,SUFFIX,4,0);
 one(10,A,FILEB,L".wrong",94,0);
 one(11,A L"\\missing;" BETA,LEAF,SUFFIX,94,0);
 one(12,ab,L"absent",SUFFIX,94,0);
 one(13,ab,LEAF,L"bin",94,0);
 one(14,ab,LEAF,SUFFIX,94,1);
 one(15,0,A L"\\RESUME~1.BIN",0,94,0);
 if(fresh){
   out[20]=del(FILEA);out[21]=del(FILEB);out[22]=rmdir(A);out[23]=rmdir(BETA);
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
