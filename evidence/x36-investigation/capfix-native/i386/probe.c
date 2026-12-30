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

typedef U (__stdcall *Getter)(void);
typedef U (__stdcall *Setter)(U);
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameW(H,W*,U);


typedef U (__stdcall *Terminate)(H,U);
typedef U (__stdcall *Duplicate)(H,H,H,H*,U,U,U);
#define SELF ((H)-1)

typedef U (__stdcall *Size)(const W*,U*);
typedef U (__stdcall *Read)(const W*,U,U,void*);
typedef U (__stdcall *Query)(const void*,const W*,void**,U*);
static U out[320];static U *volatile anchor=out;static W app[400];static B buf[8192];
static U load(U i,const char *s){
 H h=LoadLibraryA(s);out[i]=!!h;out[i+1]=h?0:GetLastError();if(h)out[i+2]=GetProcAddress(h,"VerQueryValueW")!=0;
 return !!h;
}
static U *val, count;
static void extract(Query q,const W *name,U i,U stride){
 val=0;count=0;SetLastError(0);
 out[i]=!!q(buf,name,(void**)&val,&count);out[i+1]=out[i]?0:GetLastError();out[i+2]=count;
 if(val&&(B*)val>=buf&&count*stride<=80&&(B*)val+count*stride<=buf+out[20]){
    out[i+3]=1;for(U j=0;j<count*stride;j++)((B*)(out+i+4))[j]=((B*)val)[j];
 }
}
void entry(void){
 U n=0;H f;
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);U fresh=old!=(H)-1;if(fresh)CloseHandle(old);
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;InitCommonControls();
 load(3,"C:\\Users\\Owner\\Documents\\version.dll");
 load(6,sizeof(H)==4?"C:\\Windows\\SysWOW64\\version.dll":"C:\\Windows\\System32\\version.dll");
 H h=LoadLibraryA("VERSION.dll");
 if(!h)goto report;
 Size size=(Size)GetProcAddress(h,"GetFileVersionInfoSizeW");
 Read read=(Read)GetProcAddress(h,"GetFileVersionInfoW");
 Query query=(Query)GetProcAddress(h,"VerQueryValueW");
 if(!size||!read||!query)goto report;
 out[9]=1;out[10]=GetProcAddress(h,"VerQueryValueAbsent")==0;out[11]=GetLastError();
 U at=GetModuleFileNameW(0,app,400);if(at>=360||!at)goto report;
 out[21]=0xabcd;out[20]=size(app,out+21);if(!out[20]||out[20]>=sizeof buf){out[22]=GetLastError();goto report;}
 buf[out[20]]=0xad;out[23]=!!read(app,0,out[20],buf);out[24]=buf[out[20]];out[25]=buf[0]+256u*buf[1];
 if(out[20]>448)ExitProcess(96);for(U j=0;j<out[20];j++)((B*)(out+208))[j]=buf[j];
 extract(query,L"\\",32,1);extract(query,L"\\VarFileInfo\\Translation",56,1);
 extract(query,L"\\StringFileInfo\\040904b0\\FileVersion",80,2);
 extract(query,L"\\stringfileinfo\\040904B0\\productNAME",104,2);
 extract(query,L"\\StringFileInfo\\040904b0\\Missing",128,2);
 buf[0]=2;buf[1]=0;extract(query,L"\\",152,1);
 out[176]=!!read(app,0,0,buf);out[177]=GetLastError();
 B tail[9];for(int i=0;i<8;i++)tail[i]=0x44;tail[8]=0xf1;SetLastError(0);
 out[178]=!!read(app,0,8,tail);out[182]=GetLastError();out[179]=tail[8];for(int i=0;i<8;i++)((B*)(out+180))[i]=tail[i];
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto report;
 const W *names[]={L"plain.exe",L"bad.exe",L"missing.exe"};
 for(unsigned k=0;k<3;++k){
    U a=at,*r=out+184+8*k;
    const W*name=names[k];while(*name)app[a++]=*name++;app[a]=0;
    SetLastError(0);r[0]=size(app,r+2);r[1]=GetLastError();
    buf[0]=187;SetLastError(0);r[3]=!!read(app,0,sizeof buf,buf);r[4]=GetLastError();r[5]=buf[0];
 }

report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);

}
