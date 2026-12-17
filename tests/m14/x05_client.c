/* Independent x64 client. Print observed return values. The host checks them. */
#include <stdint.h>
#include "target.h"
typedef uint64_t H;
typedef struct {unsigned short family,port;unsigned address;H pad;} Addr;
typedef struct {int flags,family,type,protocol;H length,canonical;Addr *addr;H next;} Info;
#define API __declspec(dllimport)
API H GetStdHandle(unsigned);
API int WriteFile(H,const void *,unsigned,unsigned *,void *);
API void ExitProcess(unsigned);
API H LoadLibraryExW(const unsigned short *,H,unsigned);
API void *GetProcAddress(H,const char *);
API int CancelIoEx(H,void *);
API void Sleep(unsigned);
API unsigned GetLastError(void);
static void show(const char *key,unsigned n){
 char line[64];unsigned size=0,written=0;
 while(*key)line[size++]=*key++;
 line[size++]='=';
 char digits[12];unsigned i=0;
 do{digits[i++]='0'+n%10;n/=10;}while(n);
 while(i)line[size++]=digits[--i];
 line[size++]='\n';
 if(!WriteFile(GetStdHandle(-11),line,size,&written,0)||written!=size)ExitProcess(90);
}
#define IMPORT(ret,fn,args) ret (*fn) args=GetProcAddress(lib,#fn);if(!fn)ExitProcess(__LINE__)
static unsigned char guid[]={0xb9,7,0xa2,0x25,0xf3,0xdd,0x60,0x46,0x8e,0xe9,0x76,0xe5,0x8c,0x74,6,0x3e};
void entry(void){
 H lib=LoadLibraryExW(L"ws2_32.dll",0,0x800);
 if(!lib)ExitProcess(10);
 IMPORT(int,WSAStartup,(unsigned short,void*));
 IMPORT(H,socket,(int,int,int));
 IMPORT(int,bind,(H,Addr*,int));
 IMPORT(int,connect,(H,Addr*,int));
 IMPORT(int,closesocket,(H));
 IMPORT(int,WSAGetLastError,(void));
 IMPORT(int,GetAddrInfoW,(const unsigned short*,const unsigned short*,Info*,Info**));
 IMPORT(void,FreeAddrInfoW,(Info*));
 IMPORT(int,WSAIoctl,(H,unsigned,void*,unsigned,void*,unsigned,unsigned*,void*,void*));
 IMPORT(int,WSAGetOverlappedResult,(H,void*,unsigned*,int,unsigned*));
 char buf[512];
 if(WSAStartup(0x202,buf))ExitProcess(11);
 Info hint={0,2,1,6},*list=0;
 int err=GetAddrInfoW(target,0,&hint,&list);
 show("lookup",err);
 if(err||!list)ExitProcess(12);
 Addr peer=*list->addr;
 FreeAddrInfoW(list);
 show("address",peer.address);
 for(unsigned test=0;test<4;test++){
  unsigned port=base_port+(test==1?1:test==2?2:0);
  peer.port=(port>>8)|(port<<8);
  H h=socket(2,1,6);
  if(h==(H)-1)ExitProcess(13);
  if(test==3){
   int result=connect(h,&peer,16);
   show("retry",result?WSAGetLastError():0);
  }else{
   int (*begin)(H,Addr*,int,void*,unsigned,unsigned*,void*)=0;
   unsigned bytes=0,flags=0;
   Addr local={2,0,0,0};
   if(bind(h,&local,16))ExitProcess(17);
   H ov[4]={0};
   if(WSAIoctl(h,0xc8000006u,guid,16,&begin,8,&bytes,0,0)||!begin)ExitProcess(14);
   if(begin(h,&peer,16,0,0,0,ov)||WSAGetLastError()!=997)ExitProcess(15);
   if(test==1){
    Sleep(250);
    show("cancel_request",CancelIoEx(h,ov));
   }
   int result=WSAGetOverlappedResult(h,ov,&bytes,1,&flags);
   unsigned error=result?0:WSAGetLastError();
   show(test==0?"refusal":test==1?"cancel":"timeout",error);
  }
  if(closesocket(h))ExitProcess(16);
 }
 ExitProcess(0);
}
