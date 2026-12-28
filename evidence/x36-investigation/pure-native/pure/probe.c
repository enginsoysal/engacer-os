#include "startup.h"
typedef struct {H process,thread;U pid,tid;} PI;
typedef struct {U size;H descriptor;U inherit;} Security;
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U CreatePipe(H*,H*,Security*,U);
API U SetHandleInformation(H,U,U);
API U CreateProcessW(W*,W*,void*,void*,U,U,void*,W*,Start*,PI*);
static Security sa={sizeof(Security),0,1};
static Start st;
static PI pi;
static H h[6];
static W same[]=L"same.exe",other[]=L"other.exe";
static U out[512];
static U* volatile anchor=out;
static B input[128];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 out[3]=!!GetProcAddress(dll,"GetStartupInfoA")&&!!GetProcAddress(dll,"GetStartupInfoW");out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingStart296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 collect(out+64);
 for(U k=0;k<2;k++){
   U *r=out+144+176*k;
   for(U i=0;i<6;i+=2)if(!CreatePipe(h+i,h+i+1,&sa,0))ExitProcess(37);
   for(U i=0;i<6;i++){
      if(i!=0&&i!=3&&i!=5&&!SetHandleInformation(h[i],1,0))ExitProcess(38);
      r[i]=(U)h[i];
   }
   st.size=sizeof(st);st.flags=0x100;st.input=h[0];st.output=h[3];st.error=h[5];
   r[6]=CreateProcessW(0,k?other:same,0,0,1,0,0,0,&st,&pi);
   if(!r[6]){r[7]=GetLastError();continue;}
   r[8]=pi.pid;
   r[9]=CloseHandle(h[0])&&CloseHandle(h[3])&&CloseHandle(h[5]);
   for(U i=0;i<128;i++)input[i]=((B*)(out+16))[i]^fresh^(k*0x3c);
   input[0]=(B)(1+fresh);
   r[10]=WriteFile(h[1],input,128,r+11,0);
   r[12]=CloseHandle(h[1]);
   r[13]=WaitForSingleObject(pi.process,180000);
   r[14]=GetExitCodeProcess(pi.process,r+15);
   r[16]=CloseHandle(pi.thread)&&CloseHandle(pi.process);
   r[17]=ReadFile(h[2],r+32,400,r+18,0);r[19]=CloseHandle(h[2]);
   r[20]=ReadFile(h[4],r+132,128,r+21,0);r[22]=CloseHandle(h[4]);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
