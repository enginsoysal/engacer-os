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

typedef U (__stdcall *Wr)(const W*,const W*,const W*,const W*);
typedef U (__stdcall *Rd)(const W*,const W*,const W*,W*,U,const W*);
static U out[800];static U *volatile anchor=out;static B seed[128];
static Wr wr;static Rd rd;
static W text[]=L"DATA-\u00e9\u03a9\u4eca-XXXXXXXX";
#define ONE DOC L"plain.ini"
#define TWO DOC L"wide.ini"
#define FIRST L"First"
#define OTHER L"Second"
#define ITEM L"Colour"
static void check(U i,const W *sec,const W *key,const W *file,U cap){
 U *r=out+32+i*32;
 W buf[60];for(U j=0;j<60;j++)buf[j]=0x41b7;
 r[0]=rd(sec,key,L"absent",buf+1,cap,file);
 for(U j=0;j<30;j++)r[j+1]=(U)buf[j*2]|((U)buf[j*2+1]<<16);
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 wr=(Wr)GetProcAddress(k32,"WritePrivateProfileStringW");
 rd=(Rd)GetProcAddress(k32,"GetPrivateProfileStringW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!wr;out[6]=!!rd;
 if(!wr||!rd)goto report;
 InitCommonControls();
 for(U i=0;i<8;i++)text[9+i]=(W)('A'+seed[i]%26);
 if(!fresh){
    const W initial[]=L"\ufeff[Base]\r\nNote=\u5171\u6709\r\n";
    f=CreateFileW(TWO,0x40000000,0,0,1,128,0);out[7]=f!=(H)-1;
    out[8]=WriteFile(f,initial,sizeof(initial)-2,&n,0);out[9]=n;out[10]=CloseHandle(f);
    out[11]=wr(FIRST,ITEM,L"initial",ONE);
    out[12]=wr(FIRST,L"Keep",L"Saved",ONE);
    out[13]=wr(OTHER,ITEM,L"OtherValue",ONE);
    out[14]=wr(FIRST,ITEM,text,ONE);
    out[15]=wr(FIRST,ITEM,text,TWO);
    out[16]=wr(OTHER,L"Del",L"gone",TWO);
 }
 SetLastError(0);out[17]=wr(0,ITEM,L"bad",ONE);out[18]=GetLastError();
 SetLastError(0);out[19]=wr(L"",ITEM,L"bad",ONE);out[20]=GetLastError();
 SetLastError(0);out[21]=wr(FIRST,L"",L"bad",ONE);out[22]=GetLastError();
 check(0,L"fIrST",L"coLoUr",ONE,40);check(1,OTHER,ITEM,ONE,40);
 check(2,FIRST,L"Keep",ONE,40);check(3,L"base",L"NOTE",TWO,40);
 check(4,FIRST,ITEM,TWO,40);check(5,FIRST,L"missing",ONE,40);
 check(6,0,0,ONE,40);check(7,FIRST,0,ONE,40);
 check(8,0,0,ONE,7);check(9,FIRST,0,ONE,4);
 check(10,FIRST,ITEM,ONE,6);check(11,FIRST,ITEM,ONE,1);
 check(12,0,0,TWO,40);check(13,0,0,ONE,2);
 check(14,FIRST,0,ONE,2);check(15,FIRST,0,ONE,13);
 if(fresh){
   out[23]=wr(L"FIRST",L"colour",0,ONE);
   out[24]=wr(L"second",0,0,ONE);
   out[25]=wr(L"second",0,0,TWO);
   out[26]=wr(L"Base",L"Note",L"\u00e9nd",TWO);
   check(16,FIRST,ITEM,ONE,40);check(17,FIRST,L"Keep",ONE,40);
   check(18,OTHER,ITEM,ONE,40);check(19,FIRST,0,ONE,40);
   check(20,0,0,ONE,40);check(21,0,0,TWO,40);
   check(22,L"base",L"note",TWO,40);check(23,FIRST,ITEM,TWO,40);
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
