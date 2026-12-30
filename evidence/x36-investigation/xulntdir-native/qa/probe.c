#include "prefix.h"
typedef struct {W len,max; W *ptr;} Text;
typedef struct {U size;H root;Text *name;U attrs;H sd,qos;} Object;
typedef struct {H status,info;} Io;
API void RtlInitUnicodeString(Text*,const W*);
API U NtOpenDirectoryObject(H*,U,Object*);
API U NtQueryDirectoryObject(H,void*,U,B,B,U*,U*);
API U NtOpenFile(H*,U,Object*,Io*,U,U);
API U NtClose(H);
API U QueryDosDeviceW(const W*,W*,U);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
typedef struct {Text name,type;} Item;
static H buf[96];
static U equal(Text *s, const W *name,U length){
 if((H)s->ptr<(H)buf||(H)s->ptr>=(H)buf+length||s->len>s->max||s->len%2||s->max>(H)buf+length-(H)s->ptr)return 0;
 U i=0;while(name[i]){if(2*i>=s->len||name[i]!=s->ptr[i])return 0;i++;}return s->len==2*i;
}
static U readitem(Item *i,U length){
 if(equal(&i->type,L"Directory",length)){
   if(equal(&i->name,L"??",length))return 1;
   if(equal(&i->name,L"Device",length))return 2;
 }
 if(equal(&i->type,L"SymbolicLink",length)&&equal(&i->name,L"C:",length))return 4;
 if(equal(&i->type,L"Device",length)&&equal(&i->name,L"EngacerVolume",length))return 8;
 return 0;
}
static U openat(H *h, const W*path,U grant){
 Text s;RtlInitUnicodeString(&s,path);Object a={48,0,&s,64,0,0};*h=0;return NtOpenDirectoryObject(h,grant,&a);
}
static U readset(H h,U one,U restart,U *pos,U count){
 U len=0;
 for(U i=0;i<96;i++)buf[i]=0xccccccccccccccccULL;
 add(NtQueryDirectoryObject(h,buf,752,one,restart,pos,&len));
 add(len>=count*32&&len<=752&&buf[94]==0xccccccccccccccccULL&&buf[95]==buf[94]);
 if(len>752)return 0;
 U mask=0;for(U i=0;i<count;i++)mask|=readitem((Item*)buf+i,len);
 return mask;
}
static U next(H h,U*pos){U len=0;return NtQueryDirectoryObject(h,buf,752,1,0,pos,&len);}
void entry(void){
 InitCommonControls();
 H h=0;U pos=0,len=0;
 add(openat(&h,L"\\",3));
 add(NtQueryDirectoryObject(h,buf,4,1,1,&pos,&len));add(len>4);
 U a=readset(h,1,1,&pos,1),b=readset(h,1,0,&pos,1);
 add(a|b);add(next(h,&pos));U again=readset(h,1,1,&pos,1);add(again==a);
 add(readset(h,0,1,&pos,2));add(next(h,&pos));add(NtClose(h));add(next(h,&pos));
 add(openat(&h,L"\\Device",2));add(next(h,&pos));add(NtClose(h));
 add(openat(&h,L"\\XMiss",1));
 add(openat(&h,L"\\??",1));add(readset(h,0,1,&pos,1));add(next(h,&pos));add(NtClose(h));
 add(openat(&h,L"\\Device",1));add(readset(h,0,1,&pos,1));
 static W nt[256],dev[256];U got=0;
 add(QueryDosDeviceW(L"C:",dev,256)>0);
 U off=0;while(L"\\Device\\"[off]){nt[off]=L"\\Device\\"[off];off++;}
 Item*i=(Item*)buf;
 if(equal(&i->name,L"EngacerVolume",752))for(U k=0;k<i->name.len/2;k++)nt[off++]=i->name.ptr[k];
 add(next(h,&pos));add(NtClose(h));
 U valid=dev[off]==0;for(U k=0;k<off;k++)if(nt[k]!=dev[k])valid=0;add(valid);
 const W *dos=DOC L"restart.bin";
 for(U k=2;dos[k];k++)nt[off++]=dos[k];
 H file=CreateFileW(dos,0x40000000,0,0,1,0,0);add(WriteFile(file,seed,128,&got,0));add(got);add(CloseHandle(file));
 Text name;RtlInitUnicodeString(&name,nt);Object attr={48,0,&name,64,0,0};Io io={0};
 add(NtOpenFile(&h,0x100001,&attr,&io,7,0x60));B bytes[128];add(ReadFile(h,bytes,128,&got,0));add(got);
 valid=got==128;for(U k=0;k<128;k++)if(bytes[k]!=seed[k])valid=0;add(valid);add(NtClose(h));
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
