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

typedef int (__cdecl *FmtA)(char*,const char*,...);
typedef int (__cdecl *FmtW)(W*,const W*,...);
typedef const char* (__stdcall *NextA)(const char*);
typedef const W* (__stdcall *NextW)(const W*);
typedef const W* (__stdcall *PrevW)(const W*,const W*);
static U out[144];static U *volatile anchor=out;static B seed[128];
static char ascii[]="Ab Z";static W wide[]={65,0x0301,66,0xd83d,0xde42,90,0};
static char a[1026],longa[1026];static W b[1026],longb[1026];
static void reset(void){for(U i=0;i<1026;i++){a[i]='?';b[i]=0x1234;}}
static void check_empty(U offset){
 U left=!a[0],right=!b[0];for(U i=1;i<1026;i++){left&=a[i]=='?';right&=b[i]==0x1234;}
 out[offset]=left;out[offset+1]=right;
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 InitCommonControls();
 H user=LoadLibraryA("USER32.dll");
 FmtA fa=(FmtA)GetProcAddress(user,"wsprintfA");FmtW fw=(FmtW)GetProcAddress(user,"wsprintfW");
 NextA na=(NextA)GetProcAddress(user,"CharNextA");NextW nw=(NextW)GetProcAddress(user,"CharNextW");
 PrevW pw=(PrevW)GetProcAddress(user,"CharPrevW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!fa;out[6]=!!fw;out[7]=!!na;out[8]=!!nw;out[9]=!!pw;
 for(U i=5;i<=9;i++)if(!out[i])goto report;
 U k=fresh*8;
 int neg=-12345-seed[k],small=0x5ab+seed[k+4],u=457+seed[k+3],ch=65+seed[k+5]%26,q=-77-seed[k+6];
 U big=0xb08d0000u+(U)(seed[k+1]*256+seed[k+2]);
 unsigned long long large=0x8123fedc00000000ULL|big;
 reset();
 out[10]=fa(a,"%s|%d|%08X|%06u|%04x|%%|%c|%i|%#x|%I64u|%.3s","R&D",neg,big,u,small,ch,q,small,large,"R&D!");
 out[11]=fw(b,L"%s|%d|%08X|%06u|%04x|%%|%c|%i|%#x|%I64u|%.3s",L"\u00c5v\u00e9\u6587",neg,big,u,small,ch,q,small,large,L"\u00c5v\u00e9\u6587!");
 for(U i=0;i<96;i++){((char*)(out+64))[i]=a[i];((W*)(out+88))[i]=b[i];}
 for(U i=0;i<=4;i++)out[12+i]=(U)(na(ascii+i)-ascii);
 for(U i=0;i<=6;i++){out[17+i]=(U)(nw(wide+i)-wide);out[24+i]=(U)(pw(wide,wide+i)-wide);}
 reset();SetLastError(0);out[31]=fa(a,"Q%f",0ULL);out[32]=GetLastError();
 SetLastError(0);out[33]=fw(b,L"Q%f",0ULL);out[34]=GetLastError();check_empty(35);
 for(U i=0;i<1024;i++){longa[i]='a'+seed[i&127]%26;longb[i]=0x100+seed[i&127];}
 longa[1023]=0;longb[1023]=0;
 reset();out[37]=fa(a,"%s",longa);out[38]=fw(b,L"%s",longb);
 U left=1,right=1;
 for(U i=0;i<1024;i++){left&=a[i]==longa[i];right&=b[i]==longb[i];}
 out[39]=left;out[40]=right;out[41]=a[1024]=='?'&&b[1024]==0x1234;
 longa[1023]='Y';longb[1023]='Y';reset();
 SetLastError(0);out[42]=fa(a,"%s",longa);out[43]=GetLastError();
 SetLastError(0);out[44]=fw(b,L"%s",longb);out[45]=GetLastError();check_empty(46);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
