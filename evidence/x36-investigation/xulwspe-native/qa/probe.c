#include "prefix.h"
typedef struct {U fields[157];} Catalog;
typedef struct {W family,port;U address;B zero[8];} Addr;
typedef struct {U len;const B*bytes;} Buf;
typedef struct {Addr*dest;U size;Buf*buf;U count;Buf control;U flags;} Msg;
API int WSAStartup(W,void*);
API int WSACleanup(void);
API int WSCEnumProtocols(int*,Catalog*,U*,int*);
API int WSAEnumProtocolsW(int*,Catalog*,U*);
API int WSCGetProviderPath(U*,W*,int*,int*);
API int WSCGetProviderInfo(U*,int,B*,H*,U,int*);
API int WSASendMsg(H,Msg*,U,U*,void*,void*);
API H socket(int,int,int);
API int bind(H,Addr*,int);
API int getsockname(H,Addr*,int*);
API int getsockopt(H,int,int,void*,int*);
API int recvfrom(H,B*,int,int,Addr*,int*);
API int closesocket(H);
API H LoadLibraryW(const W*);
API H VirtualQuery(H,void*,H);
static B seed[128]={
#include "seed.h"
};
static U out[512],n;static B wsa[600],received[135];static Catalog info[2],other[2],one,opt;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static U equal(const void*a,const void*b,U count){for(U i=0;i<count;i++)if(((B*)a)[i]!=((B*)b)[i])return 0;return 1;}
static U word(H p){return *(U*)p;}
static U wide(H p){return *(W*)p;}
static U* provider(Catalog*c){return c->fields+5;}
static void pe(H mod){
 if(mod<0x100000000ULL||wide(mod)!=0x5a4d)ExitProcess(81);
 H hdr=mod+word(mod+60);add(word(hdr));add(wide(hdr+4));add(wide(hdr+24));
 H sec=hdr+24+wide(hdr+20),length=0,start=0;U memory[12];for(U i=0;i<wide(hdr+6);i++,sec+=40)if(equal((void*)sec,".text",6)){length=word(sec+8);start=word(sec+12);}
 if(!length||!start||length>60000)ExitProcess(83);
 add(VirtualQuery(mod+start,memory,48));add(memory[9]);
 H p=GetProcAddress(mod,"WSASendMsg");add(p==(H)WSASendMsg);add(p>=mod+start&&p<mod+start+length);
 H f=CreateFileW(DOC L"restart.bin",0x40000000,0,0,1,0,0);U got=0;add(WriteFile(f,(void*)(mod+start),length,&got,0));add(got==length);add(CloseHandle(f));
}
void entry(void){
 InitCommonControls();add(WSAStartup(0x202,wsa));
 U len=0;int err=0;add(WSCEnumProtocols(0,0,&len,&err));add(err);add(len);
 len=sizeof info;add(WSCEnumProtocols(0,info,&len,&err));add(len);
 len=sizeof other;add(WSAEnumProtocolsW(0,other,&len));add(equal(info,other,sizeof info));
 int udp[2]={17,0};len=sizeof one;add(WSCEnumProtocols(udp,&one,&len,&err));add(len);
 add(one.fields[22]);add(one.fields[23]);add(equal(&one,&info[1],sizeof one));
 W path[260];U *guid=provider(&one);U unknown[4]={0};add(!equal(guid,unknown,16));int cap=1;
 add(WSCGetProviderPath(guid,path,&cap,&err));add(err);
 cap=260;add(WSCGetProviderPath(unknown,path,&cap,&err));add(err);
 cap=260;add(WSCGetProviderPath(guid,path,&cap,&err));
 const W*target=L"C:\\Windows\\System32\\ws2_32.dll";add(equal(path,target,sizeof L"C:\\Windows\\System32\\ws2_32.dll"));
 pe(LoadLibraryW(path));
 H count=1;U category=0xffffffff;
 add(WSCGetProviderInfo(guid,0,(B*)&category,&count,0,&err));add(err);
 count=4;add(WSCGetProviderInfo(unknown,0,(B*)&category,&count,0,&err));add(err);
 count=4;add(WSCGetProviderInfo(guid,0,(B*)&category,&count,0,&err));add(count);add(category);
 H s=socket(2,2,17),dest=socket(2,2,17);Addr addr={2,0,0x0100007f,{0}};int size=16;
 add(bind(dest,&addr,size));add(getsockname(dest,&addr,&size));add(size);add(addr.address);add(addr.port!=0);
 int bytes=sizeof opt;add(getsockopt(dest,65535,0x2005,&opt,&bytes));add(bytes);add(equal(guid,provider(&opt),16));
 Buf part[3]={{19,seed},{77,seed+19},{32,seed+96}};Msg msg={&addr,16,part,3,{0,0},0};
 U sent=0;add(WSASendMsg(s,&msg,0,&sent,0,0));add(sent);
 if(sent!=128)ExitProcess(85);
 add(recvfrom(dest,received,135,0,0,0));add(equal(received,seed,128));add(closesocket(s));add(closesocket(dest));add(WSACleanup());
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U put=0;
 if(!WriteFile(t,out,sizeof out,&put,0)||put!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
