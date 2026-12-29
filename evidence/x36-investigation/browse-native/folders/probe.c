/* Synthetic native shell browse caller with independent path/content checks. */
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
typedef struct {H owner,root;W*display;const W*title;U flags;H callback,param;int image;} Info;
_Static_assert(sizeof(Info)==(sizeof(H)==4?32:64),"ABI");
static U out[1024];static U *volatile anchor=out;static W scratch[300],name[300];
static Info opts;
static int __stdcall callback(H a,U b,H c,H d){out[25]++;return 0;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H dll=LoadLibraryA("SHELL32.dll"),ole=LoadLibraryA("ole32.dll");out[2]=!!dll;out[4]=!!ole;
 H (__stdcall *browse)(Info*)=(void*)GetProcAddress(dll,"SHBrowseForFolderW");
 U (__stdcall *resolve)(H,W*)=(void*)GetProcAddress(dll,"SHGetPathFromIDListW");
 void (__stdcall *release)(H)=(void*)GetProcAddress(ole,"CoTaskMemFree");
 out[3]=browse&&resolve&&release;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"UnknownBrowseMethod");out[7]=GetLastError();
 if(!out[3])goto done;
 opts.flags=0x1000;opts.display=scratch;
 SetLastError(0);out[8]=!!browse(&opts);out[9]=GetLastError();
 opts.flags=1;opts.callback=(H)callback;
 SetLastError(0);out[10]=!!browse(&opts);out[11]=GetLastError();opts.callback=0;
 for(U i=0;i<3;i++){
  U pos=32+i*300;
  opts.display=(W*)(out+pos);
  opts.display[0]=0x1234;opts.display[259]=0x5678;
  SetLastError(0);H id=browse(&opts);
  out[12+2*i]=!!id;out[13+2*i]=GetLastError();
  if(id){
   W*path=(W*)(out+pos+132);
   out[18+i]=resolve(id,path);release(id);
   if(out[18+i]&&i<2){
    U j=0;while(j<260&&path[j]){name[j]=path[j];j++;}
    if(j&&j<260){
     const W*tail=L"\\challenge.bin";for(U k=0;k<15;k++)name[j+k]=tail[k];
     H f=CreateFileW(name,0x80000000,1,0,3,0,0);
     U at=932+i*40;out[at]=f!=(H)-1;
     if(out[at]){out[at+1]=ReadFile(f,out+at+4,128,out+at+2,0);out[at+3]=CloseHandle(f);}
    }
   }
  }
 }
 done:
 out[24]=FreeLibrary(ole);out[26]=FreeLibrary(dll);
 U n=0;H file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
