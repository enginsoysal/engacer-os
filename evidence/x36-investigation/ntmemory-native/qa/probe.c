#include "prefix.h"
typedef void *(*copyfn)(void*,const void*,H);
typedef void *(*setfn)(void*,int,H);
typedef int (*cmpfn)(const void*,const void*,H);
typedef H (*rtlfn)(const void*,const void*,H);
API void *memset(void*,int,H);
API void *memmove(void*,const void*,H);
API void *memcpy(void*,const void*,H);
API int memcmp(const void*,const void*,H);
API H RtlCompareMemory(const void*,const void*,H);
API H GetModuleHandleA(const char*);
static B buf[600],src[600];static U rows[500];
static const B seed[128]={
#include "seed.h"
};
static U fnv(void){U h=2166136261u;for(U i=0;i<600;i++)h=(h^buf[i])*16777619u;return h;}
static const U widths[]={0,1,7,16,31,255,519,520,521,569};
static int sign(int i){return (i>0)-(i<0);}
void entry(void){
 InitCommonControls();
 H mod=GetModuleHandleA("ntdll.dll");
 rows[0]=!!mod;rows[1]=!!GetProcAddress(mod,"ntdllNoSuchMethod");
 for(U pass=0;pass<2;pass++){
  copyfn cp=pass?(copyfn)GetProcAddress(mod,"memcpy"):memcpy;
  copyfn mv=pass?(copyfn)GetProcAddress(mod,"memmove"):memmove;
  setfn fill=pass?(setfn)GetProcAddress(mod,"memset"):memset;
  cmpfn cmp=pass?(cmpfn)GetProcAddress(mod,"memcmp"):memcmp;
  rtlfn same=pass?(rtlfn)GetProcAddress(mod,"RtlCompareMemory"):RtlCompareMemory;
  if(!cp||!mv||!fill||!cmp||!same)continue;
  for(U i=0;i<10;i++){
   U*n=rows+2+20*(pass*10+i);U len=widths[i];
   for(U j=0;j<600;j++){buf[j]=0xac;src[j]=seed[j%128]^j;}
   n[0]=len;n[1]=fill(buf+5,i==7?0:0x1af,len)==buf+5;n[2]=fnv();
   n[3]=cp(buf+5,src+9,len)==buf+5;n[4]=fnv();
   n[5]=cmp(buf+5,src+9,len);n[6]=same(buf+5,src+9,len);
   buf[5+len/2]^=128;
   n[7]=sign(cmp(buf+5,src+9,len));n[8]=sign(cmp(src+9,buf+5,len));n[9]=same(buf+5,src+9,len);
   n[10]=mv(buf+11,buf+5,len)==buf+11;n[11]=fnv();
   n[12]=mv(buf+5,buf+11,len)==buf+5;n[13]=fnv();
   n[14]=mv(buf+5,buf+5,len)==buf+5;n[15]=fnv();
  }
 }
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,rows,402*4,&written,0)||written!=402*4||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
