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



typedef U (__stdcall *ReadInt)(const W*,const W*,int,const W*);
static U out[64];static U *volatile anchor=out;static B seed[128];
#define SECTION L"nUMBERS"
#define FILE1 DOC L"numbers.ini"
#define FILE2 DOC L"wide.ini"
static char ascii[]="[Numbers]\r\nDecimal=000000\r\nSigned=  -42  \r\nHex=0x9aB\r\nPlus=+76\r\nTail= 73suffix\r\nBad=bad\r\nBlank=\r\nZero=0\r\nDuplicate=15\r\nDuplicate=61\r\n[Second]\r\nDecimal=912\r\n";
static W wide[]=L"\ufeff[\u03a9]\r\nValue=0x0000\r\nSigned=-98\r\n";
static U put(U i,const W *name,const void *data,U size){
 H f=CreateFileW(name,0x40000000,0,0,2,128,0);out[i]=f!=(H)-1;
 if(!out[i]){out[i+1]=GetLastError();return 0;}
 out[i+1]=WriteFile(f,data,size,out+i+2,0);out[i+3]=CloseHandle(f);return 1;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");



 ReadInt rd=(ReadInt)GetProcAddress(k32,"GetPrivateProfileIntW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"GetPrivateProfileIntQA")==0;out[4]=GetLastError();out[5]=!!rd;
 if(!rd)goto report;
 InitCommonControls();
 int fallback=-(int)(4500+seed[40]);
 out[6]=rd(SECTION,L"decimal",fallback,FILE1);
 out[7]=rd(L"\u03a9",L"Value",fallback,FILE2);
 for(U i=0;i<6;i++)ascii[sizeof("[Numbers]\r\nDecimal=")-1+i]=(char)('0'+(i==0?fresh+1:seed[i+8*fresh]%10));
 for(U i=0;i<4;i++)wide[sizeof(L"\ufeff[\u03a9]\r\nValue=0x")/2-1+i]=L"0123456789ABCDEF"[i==0?fresh+8:seed[i+8*fresh+16]%16];
 if(!put(8,FILE1,ascii,sizeof(ascii)-1)||!put(12,FILE2,wide,sizeof(wide)-2))goto report;
 out[16]=rd(SECTION,L"decimal",fallback,FILE1);
 out[17]=rd(SECTION,L"SIGNED",fallback,FILE1);
 out[18]=rd(SECTION,L"Hex",fallback,FILE1);
 out[19]=rd(SECTION,L"Plus",fallback,FILE1);
 out[20]=rd(SECTION,L"Tail",fallback,FILE1);
 out[21]=rd(SECTION,L"Bad",fallback,FILE1);
 out[22]=rd(SECTION,L"Blank",fallback,FILE1);
 out[23]=rd(SECTION,L"Zero",fallback,FILE1);
 out[24]=rd(SECTION,L"Duplicate",fallback,FILE1);
 out[25]=rd(L"second",L"decimal",fallback,FILE1);
 out[26]=rd(L"NotHere",L"decimal",fallback,FILE1);
 out[27]=rd(SECTION,L"Unknown",fallback,FILE1);
 out[28]=rd(SECTION,L"Unknown",fallback,DOC L"missing.ini");
 out[29]=rd(L"\u03a9",L"Value",fallback,FILE2);
 out[30]=rd(L"\u03a9",L"Signed",fallback,FILE2);
 SetLastError(0);out[31]=rd(0,L"decimal",fallback,FILE1);out[32]=GetLastError();
 SetLastError(0);out[33]=rd(SECTION,0,fallback,FILE1);out[34]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
