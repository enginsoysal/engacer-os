/* Independent x64 client. Only the server can supply the HTTP response. */
#include <stdint.h>
typedef uint64_t H;
typedef struct {unsigned short family,port;unsigned address;H pad;} Addr;
#define API __declspec(dllimport)
API H GetStdHandle(unsigned);
API int WriteFile(H,const void *,unsigned,unsigned *,void *);
API void ExitProcess(unsigned);
API H LoadLibraryExW(const unsigned short *,H,unsigned);
API void *GetProcAddress(H,const char *);
static const char request[]="GET / HTTP/1.1\r\nHost: localhost:13133\r\nConnection: close\r\n\r\n";
static const char *volatile data=request;
static char reply[4096];
void entry(void){
 H lib=LoadLibraryExW(L"ws2_32.dll",0,0x800);
 if(!lib)ExitProcess(10);
 int (*startup)(unsigned short,void*)=GetProcAddress(lib,"WSAStartup");
 H (*open_socket)(int,int,int)=GetProcAddress(lib,"socket");
 int (*connect)(H,Addr*,int)=GetProcAddress(lib,"connect");
 int (*send)(H,const void*,int,int)=GetProcAddress(lib,"send");
 int (*recv)(H,void*,int,int)=GetProcAddress(lib,"recv");
 int (*close_socket)(H)=GetProcAddress(lib,"closesocket");
 char info[512];
 if(!startup||!open_socket||!connect||!send||!recv||!close_socket||startup(0x202,info))ExitProcess(11);
 Addr endpoint={2,(13133>>8)|((13133&255)<<8),0x0100007f,0};
 H h=open_socket(2,1,6);
 if(h==(H)-1||connect(h,&endpoint,16))ExitProcess(12);
 if(send(h,data,sizeof(request)-1,0)!=sizeof(request)-1)ExitProcess(13);
 unsigned total=0;
 while(total<sizeof(reply)){
  int n=recv(h,reply+total,sizeof(reply)-total,0);
  if(n<0)ExitProcess(14);
  if(!n)break;
  total+=n;
 }
 unsigned written=0;
 if(close_socket(h)||!total||!WriteFile(GetStdHandle(-11),reply,total,&written,0)||written!=total)ExitProcess(15);
 ExitProcess(0);
}
