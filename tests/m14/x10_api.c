/* Standalone Windows x64 probe. No CMake output creation. */
#include <stdint.h>
typedef uint64_t H;
typedef uint16_t W;
#define API __declspec(dllimport)
API H LoadLibraryW(const W*);
API void *GetProcAddress(H,const char*);
API H CreateFileW(const W*,unsigned,unsigned,void*,unsigned,unsigned,H);
API int CloseHandle(H);
API int IsValidLocale(unsigned,unsigned);
API int IsValidLocaleName(const W*);
API __declspec(noreturn) void ExitProcess(unsigned);
typedef unsigned (*ctl)(H,H,void*,void*,H*,unsigned,void*,unsigned,void*,unsigned);
typedef uint16_t (*shortfn)(uint16_t);
typedef uint32_t (*longfn)(uint32_t);
API H CreateSemaphoreA(void*,int,int,const char*);
API unsigned WaitForSingleObject(H,unsigned);
API int ReleaseSemaphore(H,int,int*);
void entry(void){
 if(CreateSemaphoreA(0,2,1,0))ExitProcess(1);
 H sem=CreateSemaphoreA(0,1,1,0);
 if(!sem||WaitForSingleObject(sem,0)||WaitForSingleObject(sem,0)!=258||
    !ReleaseSemaphore(sem,1,0)||WaitForSingleObject(sem,0)||!CloseHandle(sem))ExitProcess(2);
 if(!IsValidLocale(0x409,1)||!IsValidLocale(0x7f,2)||IsValidLocale(0xffffffff,1)||
    IsValidLocale(0x409,99)||!IsValidLocaleName(u"EN-us")||IsValidLocaleName(u"unknown"))ExitProcess(10);
 H ws=LoadLibraryW(u"ws2_32.dll"),nt=LoadLibraryW(u"ntdll.dll");
 if(!ws||!nt)ExitProcess(11);
 const char *names[]={"htonl","htons","ntohl","ntohs","WSAStartup","WSACleanup"};
 unsigned ids[]={8,9,14,15,115,116};
 for(unsigned i=0;i<6;++i){
  void *fn=GetProcAddress(ws,names[i]);
  if(!fn||fn!=GetProcAddress(ws,(const char*)(uintptr_t)ids[i]))ExitProcess(20+i);
  if(i==0||i==2){if(((longfn)fn)(0x76543210)!=0x10325476)ExitProcess(30+i);}
  if(i==1||i==3){if(((shortfn)fn)(0xcafe)!=0xfeca)ExitProcess(30+i);}
 }
 ctl call=(ctl)GetProcAddress(nt,"NtDeviceIoControlFile");
 if(!call)ExitProcess(40);
 H fd=CreateFileW(u"C:\\Users\\Owner\\Documents\\fixture\\CMakeLists.txt",0x80000000,1,0,3,0,0);
 if(fd==UINT64_MAX)ExitProcess(41);
 H status[2]={99,99};
 uint16_t value=99;
 if(call(fd,0,0,0,status,0x9003c,0,0,&value,1)!=0xc0000023u||
    status[0]!=0xc0000023u||status[1]||value!=99)ExitProcess(42);
 if(call(fd,0,0,0,status,0x9003c,0,0,&value,2)||status[0]||status[1]!=2||value)ExitProcess(43);
 if(!CloseHandle(fd))ExitProcess(44);
 if(call(fd,0,0,0,status,0x9003c,0,0,&value,2)!=0xc0000008u)ExitProcess(45);
 ExitProcess(0);
}
