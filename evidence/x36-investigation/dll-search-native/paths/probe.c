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
typedef U (__stdcall *Flags)(U);
typedef U (__stdcall *Dir)(const W*);
typedef U (__stdcall *Name)(H,W*,U);
typedef U (__cdecl *Marker)(U);
static U out[256];
static U* volatile anchor=out;
static B input[128];
static W plugins[512];
static void load(U i,const char *name){
 U *r=out+64+i*6;
 SetLastError(0);
 H lib=LoadLibraryA(name);r[0]=!!lib;r[1]=GetLastError();
 if(lib){
  Marker m=(Marker)GetProcAddress(lib,"marker36");r[2]=!!m;
  if(m)r[3]=m(out[16+i]);
  r[4]=FreeLibrary(lib);
 }
}
static void check(U i){
 load(2*i,"peer.dll");
 load(2*i+1,"marker.dll");
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("kernel32.dll");out[2]=!!dll;










 Flags flags=(Flags)GetProcAddress(dll,"SetDefaultDllDirectories");
 Dir dir=(Dir)GetProcAddress(dll,"SetDllDirectoryW");
 Name name=(Name)GetProcAddress(dll,"GetModuleFileNameW");
 out[3]=flags&&dir&&name;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"SetDllDirectoryW_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 U len=name(0,plugins,512);
 if(!len||len>490)ExitProcess(74);
 while(len&&plugins[len-1]!=L'\\')--len;
 if(!len)ExitProcess(75);
 for(U i=0;i<8;i++)plugins[len+i]=L"plugins"[i];
 out[8]=len;
 check(0);
 out[9]=dir(plugins);check(1);
 out[10]=flags(0x400);check(2);
 SetLastError(0);out[11]=flags(0x20);out[12]=GetLastError();check(3);
 out[13]=flags(0x200);check(4);
 out[14]=flags(0x800);check(5);
 out[15]=flags(0x1000);check(6);
 out[48]=dir(L"");check(7);
 out[49]=dir(plugins);check(8);
 out[50]=dir(0);check(9);
 out[51]=dir(plugins);out[52]=flags(0x400);check(10);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


