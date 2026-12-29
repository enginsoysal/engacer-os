typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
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
API U GetModuleFileNameW(H,W*,U);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API void Sleep(U);
API U GetTickCount(void);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
typedef struct {U size,mask;H owner;const W *verb,*file,*params,*dir;U show;H instance,id,list,key;U hot;H icon,process;} Info;
_Static_assert(sizeof(Info)==(sizeof(H)==4?60:112),"SDK");
static Info calls[5];
static U out[80];
static U* volatile anchor=out;
static W path[260],missing[260],param[36],proof[]=DOC L"peer0.bin";
static unsigned char seed[128];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H dll=LoadLibraryA("SHELL32.dll");
 U (__stdcall *fn)(Info*)=(void*)GetProcAddress(dll,"ShellExecuteExW");
 if(!fn)ExitProcess(82);
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(dll,"ShellExecuteExDefinitelyAbsent")==0;out[4]=GetLastError();
 U k=GetModuleFileNameW(0,path,260);
 while(k&&path[k-1]!='\\'&&path[k-1]!='/')--k;
 if(!k||k>240)ExitProcess(93);
 for(U j=0;j<k;j++)missing[j]=path[j];
 for(U j=0;j<9;j++)path[k+j]=L"peer.exe"[j];
 for(U j=0;j<11;j++)missing[k+j]=L"absent.exe"[j];
 for(U i=0;i<5;i++){
  Info *v=&calls[i];U *r=out+8+i*10;
  U id=fresh*2+(i==4);
  param[0]='q';param[1]='0'+id;
  for(U j=0;j<16;j++){U b=seed[id*16+j];param[j*2+2]=L"0123456789abcdef"[b>>4];param[j*2+3]=L"0123456789abcdef"[b&15];}
  v->size=sizeof(Info)-(i==0);v->mask=i==4?0x400:0x440;
  v->verb=i==1?L"print":i==4?0:L"oPeN";v->file=i==2?missing:path;v->params=param;v->show=1;
  if(i>=3)out[64+i-3]=GetTickCount();
  SetLastError(0);r[0]=fn(v);r[1]=GetLastError();r[2]=v->instance>32;r[3]=v->process!=0;
  if(v->process){
   out[66]=GetTickCount();
   out[67]=WaitForSingleObject(v->process,10000);
   out[68]=GetTickCount();
   out[69]=GetExitCodeProcess(v->process,&out[70]);
   r[4]=out[67]==258?WaitForSingleObject(v->process,110000):out[67];
   out[71]=GetTickCount();
   r[5]=GetExitCodeProcess(v->process,&r[6]);r[7]=CloseHandle(v->process);
   r[8]=CloseHandle(v->process);r[9]=GetLastError();
  }
  if(i>=3){
   out[72+i-3]=GetTickCount();
   proof[sizeof(proof)/sizeof(W)-6]='0'+id;
   for(U j=0;j<250;j++){f=CreateFileW(proof,0x80000000,1,0,3,0,0);if(f!=(H)-1){out[58+i]=CloseHandle(f);break;}Sleep(10);}
  }
 }
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
