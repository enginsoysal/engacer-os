/* Independent x64 client. Use the same allocation size for rejected and accepted requests. */
#include <stdint.h>
#define API __declspec(dllimport)
API void *VirtualAlloc(void *,uint64_t,unsigned,unsigned);
API int VirtualFree(void *,uint64_t,unsigned);
API unsigned GetLastError(void);
API void ExitProcess(unsigned);
API uint64_t GetStdHandle(unsigned);
API int WriteFile(uint64_t,const void*,unsigned,unsigned*,void*);
API unsigned GetModuleFileNameW(uint64_t,unsigned short*,unsigned);
API unsigned short *GetCommandLineW(void);
API int CreateProcessW(const unsigned short*,unsigned short*,void*,void*,int,unsigned,void*,const unsigned short*,void*,void*);
API int CloseHandle(uint64_t);
API unsigned WaitForSingleObject(uint64_t,unsigned);
API void Sleep(unsigned);

static void check(int ok,unsigned code){if(!ok)ExitProcess(code);}
static void output(const char *s,unsigned len){
 unsigned n=0;
 check(WriteFile(GetStdHandle((unsigned)-11),s,len,&n,0)&&n==len,60);
}
#define SAY(s) output(s,sizeof(s)-1)

#ifdef CHILDREN
static void slots(void){
 const unsigned short *args=GetCommandLineW();
 for(unsigned i=0;args&&args[i];i++)
  if(args[i]==' '&&args[i+1]=='-'&&args[i+2]=='w'){
   Sleep(4000);
   ExitProcess(0);
   return;
  }
 unsigned short image[512],cmd[540];
 unsigned n=GetModuleFileNameW(0,image,512);
 check(n&&n<512,70);
 struct {unsigned size,pad;uint64_t reserved,desktop,title;unsigned x,y,width,height,columns,rows,fill,flags;
         unsigned short show,reserved_bytes;unsigned pad2;uint64_t reserved_data,input,output,error;} startup={0};
 struct {uint64_t process,thread;unsigned pid,tid;} child[3]={0};
 startup.size=sizeof(startup);
 startup.flags=0x100;
 startup.input=GetStdHandle((unsigned)-10);
 startup.output=GetStdHandle((unsigned)-11);
 startup.error=GetStdHandle((unsigned)-12);
 for(unsigned i=0;i<3;i++){
  unsigned at=0;cmd[at++]='"';
  for(unsigned j=0;j<n;j++)cmd[at++]=image[j];
  cmd[at++]='"';cmd[at++]=' ';cmd[at++]='-';cmd[at++]='w';cmd[at]=0;
  int ok=CreateProcessW(image,cmd,0,0,1,0x08000000,0,0,&startup,&child[i]);
  if(i<2)check(ok,71+i);
  else check(!ok&&GetLastError()==8,73);
 }
 for(unsigned i=0;i<2;i++){
  check(!WaitForSingleObject(child[i].process,20000),74);
  check(CloseHandle(child[i].thread)&&CloseHandle(child[i].process),75);
 }
 SAY("third child denied with error 8 while service, parent and two children occupied slots\n");
}
#endif
void entry(void){
#ifdef CHILDREN
 slots();
#else
 const uint64_t bytes=4194304;
 for(unsigned i=0;i<HINTS;i++){
  uintptr_t hint=UINT64_C(0x200000000)+((uint64_t)i<<22);
  check(!VirtualAlloc((void*)hint,bytes,0x2000,4)&&GetLastError()==487,41);
 }
 void *base=VirtualAlloc(0,bytes,0x2000,4);
 check(base!=0,42);
 volatile uint8_t *p=VirtualAlloc(base,bytes,0x1000,4);
 check(p==base,43);
 for(unsigned i=0;i<TOUCH;i++)p[4096*i]=(uint8_t)(i+19);
 for(unsigned i=0;i<TOUCH;i++)check(p[4096*i]==(uint8_t)(i+19),44);
 check(VirtualFree(base,0,0x8000),45);
 SAY("verified reserve, commit, write, read and release\n");
#endif
 ExitProcess(0);
}
