#include "prefix.h"
API U GetFileTime(H,H*,H*,H*);
API U SetFileTime(H,const H*,const H*,const H*);
API U ReplaceFileA(const char*,const char*,const char*,U,void*,void*);
API U ReplaceFileW(const W*,const W*,const W*,U,void*,void*);
API U GetFileAttributesW(const W*);
static const B seed[128]={
#include "seed.h"
};
static U out[512],n;
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
#define AC "C:\\Users\\Owner\\Documents\\"
static const char*d[]={AC "a0",AC "a1"},*s[]={AC "s0",AC "s1"};
static const W*dw[]={DOC L"a0",DOC L"a1",DOC L"a2",DOC L"a3"};
static const W*sw[]={DOC L"s0",DOC L"s1",DOC L"s2",DOC L"s3"};
static const W*bw[]={DOC L"b0",DOC L"b1",DOC L"b2",DOC L"b3"};
static H stamp(U k){return 132818784000000000ULL+(k+1)*36000000000ULL;}
static void create(const W*p,U k){
 U count=0;H f=CreateFileW(p,0xc0000000,0,0,1,0,0);
 add(WriteFile(f,seed+k,111-k,&count,0));add(count);add(CloseHandle(f));
 f=CreateFileW(p,0xc0000000,0,0,3,0,0);
 H cr=stamp(k),wr=stamp(k+14);
 add(SetFileTime(f,&cr,0,&wr));add(CloseHandle(f));
}
static void check(const W*p,U k,U created){
 H f=CreateFileW(p,0x80000000,7,0,3,0,0);H c=0,w=0;B buf[128];U read=0;
 add(GetFileTime(f,&c,0,&w));add(c==stamp(created));add(w==stamp(k+14));add(ReadFile(f,buf,128,&read,0));
 U ok=read==111-k;for(U i=0;i<111-k&&ok;i++)if(buf[i]!=seed[i+k])ok=0;add(ok);add(CloseHandle(f));
}
static void absent(const W*p){add(GetFileAttributesW(p)==0xffffffff);add(GetLastError());}
void entry(void){
 InitCommonControls();U cold=GetFileAttributesW(DOC L"report.bin")!=0xffffffff;
 for(U i=0;i<4;i++){
   if(!cold){
     create(dw[i],i);create(sw[i],i+4);
     H h=CreateFileW(dw[i],0x80000000,0,0,3,0,0);
     add(ReplaceFileW(dw[i],sw[i],bw[i],0,0,0));add(GetLastError());add(CloseHandle(h));
     add(ReplaceFileW(dw[i],DOC L"Absent99",bw[i],0,0,0));add(GetLastError());
     check(dw[i],i,i);check(sw[i],i+4,i+4);absent(bw[i]);
     if(i<2)add(ReplaceFileA(d[i],s[i],i?AC "b1":0,0,0,0));
     else add(ReplaceFileW(dw[i],sw[i],i==3?bw[i]:0,0,0,0));
   }
   check(dw[i],i+4,i);absent(sw[i]);if(i&1)check(bw[i],i,i);else absent(bw[i]);
 }
 out[511]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
