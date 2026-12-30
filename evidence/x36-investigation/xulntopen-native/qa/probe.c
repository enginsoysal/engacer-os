#include "prefix.h"
typedef struct {W len,max; W *ptr;} Text;
typedef struct {U size;H root;Text *name;U attrs;H sd,qos;} Object;
typedef struct {H status,info;} Io;
API void RtlInitUnicodeString(Text*,const W*);
API void RtlFreeUnicodeString(Text*);
API U RtlDosPathNameToNtPathName_U_WithStatus(const W*,Text*,W**,void*);
API U NtOpenFile(H*,U,Object*,Io*,U,U);
API U NtQueryObject(H,U,void*,U,U*);
API U NtClose(H);
API U QueryDosDeviceW(const W*,W*,U);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
static U copy(W *d,const W*s){U k=0;while(*s)d[k++]=*s++;return k;}
static U same(const B*a,const B*b,U len){for(U i=0;i<len;i++)if(a[i]!=b[i])return 0;return 1;}
#define F DOC L"restart.bin"
static U openit(H *f,Text *s,U grant,U share,U size){
 Io io={0};Object a={size,0,s,64,0,0};*f=0;
 return NtOpenFile(f,grant,&a,&io,share,0x60);
}
static void readback(H h,U len){
 B buf[129];U got=0;
 add(ReadFile(h,buf,129,&got,0));add(got);add(got==len&&same(buf,seed,len));
}
static void inspect(H file,const Text*device){
 H bytes[68];U need=0,required=18+device->len;
 bytes[1]=0x1234;
 add(NtQueryObject(file,1,bytes,8,&need));add(need==required);add(bytes[1]==0x1234);
 for(U i=0;i<68;i++)bytes[i]=0xababababababababULL;
 need=0;add(NtQueryObject(file,1,bytes,required,&need));add(need==required);
 Text*value=(Text*)bytes;
 add(value->ptr==(W*)(bytes+2));add(value->len==device->len&&value->max==device->len+2);
 add(same((B*)(bytes+2),(B*)device->ptr,device->len)&&!((W*)(bytes+2))[device->len/2]);
 add(((B*)bytes)[required]==0xab);
}
void entry(void){
 InitCommonControls();
 U got=0;H f=CreateFileW(F,0x40000000,0,0,1,0,0);
 add(WriteFile(f,seed,128,&got,0));add(got);add(CloseHandle(f));
 Text dos={0},nt={0},s={0};static W b[256],path[256];H h,c;
 add(RtlDosPathNameToNtPathName_U_WithStatus(F,&dos,0,0));
 add(QueryDosDeviceW(L"C:",b,256)>0);
 U off=copy(path,b);copy(path+off,(F)+2);RtlInitUnicodeString(&nt,path);
 add(openit(&h,&dos,0x80000000,0,48));readback(h,128);inspect(h,&nt);
 add(openit(&c,&nt,0x100001,7,48));add(NtClose(h));
 U need;add(NtQueryObject(h,1,b,sizeof b,&need));
 nt.max=nt.len;nt.ptr[nt.len/2]='X';
 add(openit(&h,&nt,0x100003,7,48));inspect(h,&nt);
 add(WriteFile(h,seed+7,105,&got,0));add(got);add(NtClose(h));
 add(openit(&h,&dos,0x100001,7,48));
 B buf[129];add(ReadFile(h,buf,129,&got,0));add(got);add(got==128&&same(buf,seed+7,105)&&same(buf+105,seed+105,23));add(NtClose(h));
 add(openit(&h,&dos,1,7,48));add(openit(&h,&dos,0x100001,7,47));
 nt.len--;add(openit(&h,&nt,0x100001,7,48));
 RtlInitUnicodeString(&s,L"\\??\\C:\\Users\\Owner\\Documents\\missing-native.bin");add(openit(&h,&s,0x100001,7,48));
 RtlInitUnicodeString(&s,L"\\??\\C:\\Users\\Other\\Documents\\missing-native.bin");add(openit(&h,&s,0x100001,7,48));
 RtlFreeUnicodeString(&dos);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
