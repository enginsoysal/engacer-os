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

typedef U (__stdcall *Temp)(const W*,const W*,U,W*);
typedef U (__stdcall *Folder)(U,W*);
typedef U (__stdcall *Full)(const W*,U,W*,W**);
typedef U (__stdcall *Del)(const W*);
typedef struct {U fields[80];W path[5][264];B content[128];} Report;
static Report out;static U *volatile anchor=out.fields;static B seed[128];
static W aux[264],pre[]=L"AzzLongPrefix";
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 Full full=(Full)GetProcAddress(k32,"GetFullPathNameW");
 Folder temp=(Folder)GetProcAddress(k32,"GetTempPathW");
 Temp make=(Temp)GetProcAddress(k32,"GetTempFileNameW");
 Del del=(Del)GetProcAddress(k32,"DeleteFileW");
 U *o=out.fields;
 anchor[0]=sizeof(H)*8;o[1]=GetCurrentProcessId();o[2]=fresh;
 o[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;o[4]=GetLastError();
 o[5]=!!full;o[6]=!!temp;o[7]=!!make;o[8]=!!del;
 if(!full||!temp||!make||!del)goto report;
 InitCommonControls();
 U k=fresh*32;
 pre[1]='A'+seed[k]%26;pre[2]='a'+seed[k+1]%26;
 for(U i=0;i<264;i++){aux[i]=0x6acd;for(U j=0;j<5;j++)out.path[j][i]=0x6acd;}
 W *base=out.path[0],*absolute=out.path[1],*manual=out.path[2],*a=out.path[3],*b=out.path[4];
 W *part=(W*)1;
 const W *name=DOC L".\\Missing\\..\\sample.txt";
 o[9]=temp(260,base);
 o[10]=full(name,0,0,0);
 o[11]=full(name,o[10]-1,aux,&part);o[12]=part==0;o[13]=aux[0];o[14]=aux[o[10]<263?o[10]:263];
 o[15]=full(name,260,absolute,&part);o[16]=part?(U)(((H)part-(H)absolute)/2):0;
 U ident=0x9a00|seed[k+2];
 o[17]=make(base,L"ZedLong",ident,manual);
 H h=CreateFileW(manual,0x80000000,1,0,3,128,0);o[18]=(h==(H)-1);o[19]=GetLastError();if(h!=(H)-1)CloseHandle(h);
 o[20]=make(base,pre,0,a);o[21]=make(base,pre,0,b);
 if(!o[20]||!o[21])goto report;
 Sleep(3700);
 for(U i=0;i<2;i++){
    h=CreateFileW(i?b:a,0x80000000,1,0,3,128,0);o[22+4*i]=h!=(H)-1;
    n=99;o[23+4*i]=ReadFile(h,out.content,1,&n,0);o[24+4*i]=n;o[25+4*i]=CloseHandle(h);
 }
 h=CreateFileW(a,0x40000000,0,0,3,128,0);o[30]=h!=(H)-1;
 n=0;o[31]=WriteFile(h,seed,128,&n,0);o[32]=n;o[33]=CloseHandle(h);
 h=CreateFileW(a,0x80000000,1,0,3,128,0);o[34]=h!=(H)-1;
 n=0;o[35]=ReadFile(h,out.content,128,&n,0);o[36]=n;o[37]=CloseHandle(h);
 Sleep(3700);
 o[38]=del(a);o[39]=del(b);
 for(U i=0;i<2;i++){
    h=CreateFileW(i?b:a,0x80000000,1,0,3,128,0);o[40+2*i]=(h==(H)-1);o[41+2*i]=GetLastError();if(h!=(H)-1)CloseHandle(h);
 }
 SetLastError(0);o[44]=make(0,pre,0,aux);o[45]=GetLastError();
 SetLastError(0);o[46]=make(base,0,0,aux);o[47]=GetLastError();
 SetLastError(0);o[48]=make(base,pre,0,0);o[49]=GetLastError();
 SetLastError(0);o[50]=full(0,260,aux,0);o[51]=GetLastError();
 SetLastError(0);o[52]=full(name,260,0,0);o[53]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,&out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
