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

typedef B* (__stdcall *Ansi)(B*,const B*);
typedef W* (__stdcall *Wide)(W*,const W*,int);
typedef int (__stdcall *AComp)(const B*,const B*);
typedef int (__stdcall *WComp)(const W*,const W*);
static U out[208];static U *volatile anchor=out;static B seed[128];
static B a[24],b[24],dest[24];static W c[24],d[24],result[24];
static int sign(int x){return (x>0)-(x<0);}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 Ansi cp=(Ansi)GetProcAddress(k32,"lstrcpyA");
 Wide bounded=(Wide)GetProcAddress(k32,"lstrcpynW");
 AComp ca=(AComp)GetProcAddress(k32,"lstrcmpiA");
 WComp cw=(WComp)GetProcAddress(k32,"lstrcmpiW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!cp;out[6]=!!bounded;out[7]=!!ca;out[8]=!!cw;
 if(!cp||!bounded||!ca||!cw)goto report;
 InitCommonControls();
 U k=fresh*32;
 for(U i=0;i<8;i++){
   c[i]=a[i]=(B)('A'+seed[k+i]%26);
   d[i]=b[i]=(B)(a[i]+32);
 }
 a[8]=0x8c;b[8]=0x9c;a[9]=0x9f;b[9]=0xff;a[10]=0xc9;b[10]=0xe9;
 a[11]=b[11]=0x80;a[12]=b[12]=0;a[13]=0xf1;b[13]=0x41;
 c[8]=0x3a3;d[8]=0x3c2;c[9]=0x394;d[9]=0x3b4;
 c[10]=d[10]=0xd801;c[11]=0xdc00;d[11]=0xdc28;
 c[12]='R';d[12]='r';c[13]=d[13]=0;c[14]='A';d[14]='B';
 for(U i=0;i<24;i++)dest[i]=0x9b;
 out[9]=cp(dest+2,a)==dest+2;
 for(U i=0;i<24;i++)out[10+i]=dest[i];
 U caps[]={1,5+seed[k+11]%5,12,14,20};
 for(U j=0;j<5;j++){
    U *p=out+34+j*25;
    for(U i=0;i<24;i++)result[i]=0x98ac;
    p[0]=bounded(result+2,c,(int)caps[j])==result+2;
    for(U i=0;i<24;i++)p[1+i]=result[i];
 }
 out[159]=sign(ca(a,b));out[160]=sign(cw(c,d));
 out[161]=sign(ca(a+8,b+8));out[162]=sign(cw(c+8,d+8));out[163]=sign(cw(c+10,d+10));
 out[164]=sign(ca(a+12,b));out[165]=sign(cw(c,d+13));
 a[11]='C';b[11]='d';c[12]='T';d[12]='u';
 out[166]=sign(ca(a,b));out[167]=sign(ca(b,a));out[168]=sign(cw(c,d));out[169]=sign(cw(d,c));
 c[11]=0xdc01;
 out[170]=sign(cw(c+10,d+10));out[171]=sign(cw(d+10,c+10));
 SetLastError(0);out[172]=!!cp(0,a);out[173]=GetLastError();
 SetLastError(0);out[174]=!!cp(dest+2,0);out[175]=GetLastError();
 SetLastError(0);out[176]=!!bounded(0,c,10);out[177]=GetLastError();
 SetLastError(0);out[178]=!!bounded(result+2,0,10);out[179]=GetLastError();
 SetLastError(0);out[180]=ca(a,0);out[181]=GetLastError();
 SetLastError(0);out[182]=ca(0,b);out[183]=GetLastError();
 SetLastError(0);out[184]=cw(c,0);out[185]=GetLastError();
 SetLastError(0);out[186]=cw(0,d);out[187]=GetLastError();
 SetLastError(0);out[194]=ca(0,0);out[195]=GetLastError();SetLastError(0);out[196]=cw(0,0);out[197]=GetLastError(); out[188]=cp(dest+2,a+12)==dest+2;out[189]=dest[2];out[190]=dest[3];
 out[191]=bounded(result+2,d+13,5)==result+2;out[192]=result[2];out[193]=result[3];

 for(int r=0;r<2;r++){
    for(U i=0;i<24;i++)result[i]=0x98ac;
    SetLastError(0);out[198+3*r]=!!bounded(result+2,c,-r);out[199+3*r]=GetLastError();
    for(U i=0;i<24;i++)out[200+3*r]+=result[i]!=0x98ac;
 }
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
