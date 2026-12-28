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
typedef struct {H process,thread;U pid,tid;} PI;
typedef U (__stdcall *Spawn)(const char*,char*,void*,void*,U,U,void*,const char*,void*,PI*);
API H CreateEventW(void*,U,U,const W*);
API U WaitForMultipleObjects(U,H*,U,U);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U GetModuleFileNameA(H,char*,U);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static char cmd[256],app[128];
static U startup[26];
static PI pi;
static U append(char*to,U j,const char*f){while(*f)to[j++]=*f++;to[j]=0;return j;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Spawn spawn=(Spawn)GetProcAddress(dll,"CreateProcessA");
 out[3]=!!spawn;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingSpawn296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 H crt=LoadLibraryA("msvcrt.dll");
 char* volatile *pa=(char* volatile *)GetProcAddress(crt,"_acmdln");
 W* volatile *pw=(W* volatile *)GetProcAddress(crt,"_wcmdln");
 if(!pa||!pw)goto done;
 static char aa[]="parent";static W ww[]=L"parent";
 *pa=aa;*pw=ww;
 startup[0]=sizeof(H)==4?68:104;
 U at=GetModuleFileNameA(0,app,128);
 if(at>=105)goto done;
 while(at&&app[at-1]!='\\')at--;
 if(!at)goto done;
 append(app,at,"vanished.exe");
 SetLastError(0);out[8]=spawn(app,0,0,0,0,0,0,0,startup,&pi);
 out[9]=GetLastError();out[10]=!!pi.process||!!pi.thread||!!pi.pid;
 for(U k=0;k<2;k++){
   append(app,at,k?"other.exe":"same.exe");
   cmd[0]='"';
   U j=append(cmd,1,app);
   j=append(cmd,j,"\" \"two words\" \"\" C:\\folder\\item a\\\"b \"tail\\\\\" ");
   for(U q=0;q<16;q++)cmd[j++]='A'+(input[16*k+q]&15);
   cmd[j++]=' ';cmd[j++]='0'+fresh*2+k;cmd[j]=0;
   U *row=out+64+16*k;
   SetLastError(0);
#ifdef _WIN64
   typedef U (__stdcall *Wide)(const W*,W*,void*,void*,U,U,void*,const W*,void*,PI*);
   Wide wide=(Wide)GetProcAddress(dll,"CreateProcessW");
   W env[]=L"JOBARG=________________\0QA=two words\0";
   W line[256];
   for(U q=0;q<16;q++)env[7+q]='A'+(input[16*k+q]&15);
   for(U q=0;q<=j;q++)line[q]=cmd[q];
   if(wide)row[0]=wide(0,line,0,0,0,0x400,env,L"C:\\Users\\Owner\\Documents",startup,&pi);
#else
   row[0]=spawn(k?app:0,cmd,0,0,0,0,0,"C:\\Users\\Owner\\Documents",startup,&pi);
   #endif
   if(!row[0]){row[1]=GetLastError();continue;}
   row[2]=!!pi.process&&!!pi.thread&&pi.process!=pi.thread;
   row[3]=pi.pid;row[4]=pi.tid;
   if(k){
      H event=0;
      for(U i=0;i<256;i++){
        event=CreateEventW(0,0,1,0);if(!event)break;
        if(sizeof(H)!=4||((U)event&0x0fffffffu)==((U)pi.process&0x1fffffffu))break;
        CloseHandle(event);event=0;
      }
      out[100]=(U)event;out[101]=(U)pi.process;
      H pair[2]={pi.process,event};
      out[102]=WaitForMultipleObjects(2,pair,1,10000);
      out[103]=WaitForSingleObject(event,0);
      out[104]=CloseHandle(event);
   }
   row[5]=WaitForSingleObject(pi.process,10000);
   if(row[5])row[10]=GetLastError();
   row[6]=GetExitCodeProcess(pi.process,row+7);
   row[8]=CloseHandle(pi.thread);row[9]=CloseHandle(pi.process);
 }
 out[105]=*pa==aa;out[106]=*pw==ww;out[107]=FreeLibrary(crt);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
