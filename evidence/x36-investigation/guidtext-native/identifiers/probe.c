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

typedef int (__stdcall *Emit)(const void*,W*,int);
typedef U (__stdcall *Parse)(const W*,void*);
typedef U (__stdcall *Make)(H,const W*,U,const W*,U,U,void*,H*,U*);
typedef U (__stdcall *Set)(H,const W*,U,U,const B*,U);
typedef U (__stdcall *Delete)(H,const W*);
typedef U (__stdcall *Close)(H);
static U out[416];static U *volatile anchor=out;static B seed[128];
static const W key[]=L"Software\\Classes\\QA.Probe.1\\CLSID";
static const W name[]=L"QA.Probe.1";
static W saved[39];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 H k32=LoadLibraryA("KERNEL32.dll");
 H ole=LoadLibraryA("ole32.dll"),adv=LoadLibraryA("advapi32.dll");
 Emit emit=(Emit)GetProcAddress(ole,"StringFromGUID2");
 Parse parse=(Parse)GetProcAddress(ole,"CLSIDFromString");
 Make make=(Make)GetProcAddress(adv,"RegCreateKeyExW");
 Set set=(Set)GetProcAddress(adv,"RegSetValueExW");
 Close close=(Close)GetProcAddress(adv,"RegCloseKey");
 Delete del=(Delete)GetProcAddress(adv,"RegDeleteValueW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(k32,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!emit;out[6]=!!parse;out[7]=!!make;out[8]=!!set;out[9]=!!close;out[10]=!!del;
 if(!emit||!parse||!make||!set||!close||!del)goto report;
 InitCommonControls();
 for(U i=0;i<4;i++){
    W text[42],small[42];U *r=out+64+i*80;
    for(U j=0;j<42;j++){text[j]=0x4ab1;small[j]=0x31c8;}
    const B *in=seed+16*(i+4*fresh);
    r[0]=(U)emit(in,text+1,39);r[1]=(U)emit(in,small+1,38);
    for(U j=0;j<21;j++){
        r[2+j]=(U)text[j*2]|((U)text[j*2+1]<<16);
        r[23+j]=(U)small[j*2]|((U)small[j*2+1]<<16);
    }
    text[39]=0;
    for(U j=1;j<39;j++)if((j%3)&&text[j]>='A'&&text[j]<='F')text[j]+=32;
    r[44]=parse(text+1,r+45);
    text[16]='Z';r[49]=parse(text+1,r+50);
 }
 for(U i=12;i<16;i++)out[i]=~0u;
 out[11]=parse(0,out+12);
 out[16]=parse(L"{1234}",out+17);
 out[21]=parse(L"QANeverRegistered.123",out+22);
 out[26]=parse(name,out+27);
 H h=0;
 out[31]=make((H)0x80000001u,key,0,0,0,0x2001f,0,&h,out+32);
 out[33]=!!h;
 if(h){
    out[34]=(U)emit(seed,saved,39);
    out[35]=fresh?del(h,0):set(h,0,0,1,(const B*)saved,sizeof(saved));
    out[36]=close(h);
 }
 out[37]=parse(name,out+38);
 out[42]=parse(L"{00000000-0000-0000-0000-000000000000}",out+43);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
