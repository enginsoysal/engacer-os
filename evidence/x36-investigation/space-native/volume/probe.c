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

typedef U (__stdcall *Space)(const W*,U*,U*,U*,U*);
typedef U (__stdcall *Del)(const W*);
static U out[128];static U *volatile anchor=out;static B seed[128],payload[13000];
static Space space;
static void check(const W *path,U *r){
  for(U i=0;i<6;i++)r[i]=0x57dd2678+i;
  SetLastError(0);
  r[6]=space(path,r+1,r+2,r+3,r+4);r[7]=GetLastError();
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 space=(Space)GetProcAddress(k32,"GetDiskFreeSpaceW");
 Del del=(Del)GetProcAddress(k32,"DeleteFileW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!space;out[6]=!!del;
 if(!space||!del)goto report;
 InitCommonControls();
 const W*path=DOC L"probe-volume.tmp";
 U amount=8193+4096*fresh+seed[7+fresh];
 for(U i=0;i<amount;i++)payload[i]=seed[(i+fresh*43)%128]^(i>>6);
 out[7]=amount;
 check(L"Z:\\",out+8);check(DOC L"challenge.bin",out+16);
 for(U i=0;i<3;i++){
    Sleep(2700);
    check(L"C:\\",out+24+i*32);check(0,out+32+i*32);
    Sleep(2200);
    check(L"C:\\",out+40+i*32);check(0,out+48+i*32);
    Sleep(1200);
    if(i==0){
      H h=CreateFileW(path,0x40000000,0,0,1,128,0);out[120]=h!=(H)-1;
      n=0;out[121]=WriteFile(h,payload,amount,&n,0);out[122]=n;out[123]=CloseHandle(h);
    }else if(i==1){out[124]=del(path);}
 }
 H h=CreateFileW(path,0x80000000,1,0,3,128,0);out[125]=(h==(H)-1);out[126]=GetLastError();if(h!=(H)-1)CloseHandle(h);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
