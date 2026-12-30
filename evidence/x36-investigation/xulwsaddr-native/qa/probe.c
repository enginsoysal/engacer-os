#include "prefix.h"
typedef struct Info Info;
struct Info{ U flags,family,type,proto;H size;char*canon;B*addr;Info*next;};
API int WSAStartup(W,void*);
API int WSACleanup(void);
API U WSAGetLastError(void);
API void WSASetLastError(U);
API int inet_pton(U,const char*,B*);
API char *inet_ntop(U,const B*,char*,H);
API int getaddrinfo(const char*,const char*,const Info*,Info**);
API void freeaddrinfo(Info*);
static const struct {U family;const char*input;} aa[]={{2,"127.39.1.219"},{2,"0.0.0.0"},{2,"255.255.255.255"},{23,"2001:0DB8:0000:0001:0000:0000:0000:ABCD"},{23,"::1"},{23,"::"},{23,"::ffff:192.0.2.201"},{23,"2001:db8:0:0:2:0:0:3"},{2,"300.2.1.4"},{2,"127.1"},{23,"2001::1::2"},{23,"12:23:1"},{55,"127.0.0.1"}};
static const struct {const char*h,*s;U flags,family,type,proto;} bb[]={{"127.20.30.40","31042",4,2,1,6},{"127.0.0.1","http",4,2,1,6},{"localhost","https",0,2,1,6},{"127.0.0.1","53",4,2,2,17},{"127.0.0.1","http",12,2,1,6},{"not-a-number","443",4,2,1,6},{"127.0.0.1","99999",4,2,1,6},{"127.0.0.1","nosuchlocalserviceqa",4,2,1,6},{"127.0.0.1","80",4,55,1,6},{"127.0.0.1","80",4,2,95,6},{0,"75",1,2,1,6},{0,"76",0,2,1,6}};
static U out[512],n;static B ws[768];
#define add(v) out[n++]=(U)(v)
void entry(void){
 InitCommonControls();add(WSAStartup(0x0202,ws));
 for(U i=0;i<sizeof aa/sizeof aa[0];i++){
  U family=aa[i].family;
  U words[6]={0,0,0,0,0xbabefeed,0x44332211},data[18]={0},shortbuf[18]={0};
  data[16]=0x11223344;shortbuf[16]=0x12345678;
  WSASetLastError(0);
  int ok=inet_pton(family,aa[i].input,(B*)words);
  add(ok);add(WSAGetLastError());add(words[4]);add(words[5]);
  if(ok==1){
   char*s=(char*)data;add(inet_ntop(family,(B*)words,s,64)==s);
   U len=0;while(len<64&&s[len])len++;
   WSASetLastError(0);add(inet_ntop(family,(B*)words,(char*)shortbuf,len)!=0);add(WSAGetLastError());
   for(U j=0;j<4;j++)add(words[j]);
   for(U j=0;j<16;j++)add(data[j]);
  }else n+=23;
  add(data[16]);add(shortbuf[16]);
 }
 for(U i=0;i<sizeof bb/sizeof bb[0];i++){
  Info hints={bb[i].flags,bb[i].family,bb[i].type,bb[i].proto,0,0,0,0},*r=0;
  WSASetLastError(0);add(getaddrinfo(bb[i].h,bb[i].s,&hints,&r));add(WSAGetLastError());add(!!r);
  if(r){
   add(r->family);add(r->type);add(r->proto);add(r->size);
   if(r->size>=8&&r->addr){add(*(U*)r->addr);add(*(U*)(r->addr+4));}else n+=2;
   freeaddrinfo(r);
  }else n+=6;
 }
 add(WSACleanup());out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
