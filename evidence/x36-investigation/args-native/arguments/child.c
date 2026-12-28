/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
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
API U FreeLibrary(H);

API W* GetCommandLineW(void);
API char* GetCommandLineA(void);
API U GetCurrentDirectoryA(U,char*);
API U GetModuleFileNameA(H,char*,U);
static struct { U width,pid,n,m;char cwd[128],module[128],cmd[256],args[8][128],first[64],second[64];U flags[12];} r;
static W path[]=L"child0.bin";
void entry(void){
 char* line=GetCommandLineA(); U i=0;
 if(!line)ExitProcess(33);
 while(line[i]&&i<255){r.cmd[i]=line[i];i++;}
 if(!i||r.cmd[i-1]<'0'||r.cmd[i-1]>'3')ExitProcess(44);
 path[5]=r.cmd[i-1];
 r.width=8*sizeof(H);
 r.pid=GetCurrentProcessId();
 r.n=GetCurrentDirectoryA(128,r.cwd);
 r.m=GetModuleFileNameA(0,r.module,128);
 H dll=LoadLibraryA("msvcrt.dll");
 typedef int (__cdecl *Main)(int*,char***,char***,int,int*);
 typedef char*** (__cdecl *Initial)(void);
 Main mainargs=(Main)GetProcAddress(dll,"__getmainargs");
 char ***p=(char***)GetProcAddress(dll,"__initenv");
 Initial init=(Initial)GetProcAddress(dll,"__p___initenv");
 r.flags[0]=!!mainargs&&!!p&&!!init;
 if(r.flags[0]){
    int count=0,mode=0;char **v=0,**e=0;
    SetLastError(0);
    r.flags[1]=mainargs(&count,&v,&e,1,&mode)==-1;
    r.flags[2]=GetLastError();
    r.flags[3]=mainargs(&count,&v,&e,0,&mode)==0;
    r.flags[4]=count;
    if(v&&count>=0&&count<=8){
       r.flags[5]=v[count]==0;
       for(int j=0;j<count;j++)if(v[j]){
          r.flags[6]++;
          for(U q=0;q<127&&v[j][q];q++)r.args[j][q]=v[j][q];
       }
    }
    r.flags[7]=!!e;
    if(e){
       U z=0;
       for(;z<128&&e[z];z++){
          char *s=e[z],*dest=0;
          if(s[0]=='J'&&s[1]=='O'&&s[2]=='B'&&s[3]=='A'&&s[4]=='R'&&s[5]=='G'&&s[6]=='=')dest=r.first;
          if(s[0]=='Q'&&s[1]=='A'&&s[2]=='=')dest=r.second;
          if(dest)for(U q=0;q<63&&s[q];q++)dest[q]=s[q];
       }
       r.flags[8]=z<128&&e[z]==0;
    }
    r.flags[9]=*p==e;
    r.flags[10]=init()==p;
    r.flags[11]=FreeLibrary(dll);
 }
 H file=CreateFileW(path,0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(file,&r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(file))ExitProcess(66);
 ExitProcess(100+r.width+path[5]-'0');
}
