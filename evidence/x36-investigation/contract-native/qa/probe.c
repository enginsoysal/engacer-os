#if MODE==0
#include "prefix.h"
API U GetFileVersionInfoSizeW(const W*,U*);
API U GetFileVersionInfoW(const W*,U,U,void*);
API U VerQueryValueW(const void*,const W*,void**,U*);
API H LocalAlloc(U,H);
API H LocalFree(H);
API H AddVectoredExceptionHandler(U,int(*)(void**));
API U RemoveVectoredExceptionHandler(H);
API void RaiseException(U,U,U,const H*);
API B *malloc(H);
API B *calloc(H,H);
API void free(void*);
API int strcpy_s(char*,H,const char*);
API int strncmp(const char*,const char*,H);
API int atol(const char*);
API int *_errno(void);
static B seed[128]={
#include "seed.h"
};
static volatile U a,b,c;
static int first(void** p){if(!p||*(U*)p[0]!=0xe07a0331)return 0;a++;return 0;}
static int second(void** p){if(!p||*(U*)p[0]!=0xe07a0331)return 0;b++;c=*(U*)((B*)p[0]+32);return -1;}
void entry(void){
 InitCommonControls();anchor[0]=64;out[1]=GetCurrentProcessId();
 U n=GetModuleFileNameW(0,app,400);
 if(!n||n>399)ExitProcess(68);
 out[20]=GetFileVersionInfoSizeW(app,out+21);
 if(out[20]>0&&out[20]<sizeof buf){
    buf[out[20]]=173;out[23]=!!GetFileVersionInfoW(app,0,out[20],buf);out[24]=buf[out[20]];
    out[25]=buf[0]+256u*buf[1];
    extract(VerQueryValueW,L"\\",32,1);extract(VerQueryValueW,L"\\VarFileInfo\\Translation",56,1);
    extract(VerQueryValueW,L"\\StringFileInfo\\040904b0\\FileVersion",80,2);
    extract(VerQueryValueW,L"\\StringFileInfo\\040904b0\\ProductName",104,2);
    out[128]=!!VerQueryValueW(buf,L"\\StringFileInfo\\040904b0\\NotHere",(void**)&val,&count);
    out[129]=!!GetFileVersionInfoW(app,0,8,buf);
 }
 H m=LocalAlloc(0x40,4097);out[130]=!!m;
 if(m){B *x=(B*)m;for(U i=0;i<4097;i++){out[131]+=x[i];x[i]=seed[i%128];}for(U i=0;i<4097;i++)out[132]+=x[i];out[133]=!!LocalFree(m);}
 out[134]=!!LocalFree(0);out[135]=LocalFree(42)==42;out[136]=GetLastError();
 B *p=malloc(8201), *q=calloc(67,129);
 out[140]=!!p;out[141]=!!q;out[142]=p!=q;
 if(p&&q){
   for(U i=0;i<8201;i++)p[i]=seed[i%128];
   for(U i=0;i<67*129;i++){out[143]+=q[i];q[i]=seed[(i+7)%128];}
   for(U i=0;i<8201;i++)out[144]+=p[i];
   free(p);for(U i=0;i<67*129;i++)out[145]+=q[i];free(q);
 }
 free(0);
 char dst[12];dst[9]='X';out[146]=strcpy_s(dst,9,"A-bC1234");out[147]=dst[9];
 for(U i=0;i<9;i++)out[148]=out[148]*31+(B)dst[i];
 out[149]=strcpy_s(dst,3,"Y777");out[150]=dst[0];
 out[151]=strncmp("ab3","ab9",2);out[152]=strncmp("ab3","ab9",3)<0;out[153]=strncmp("ab9","ab3",3)>0;
 const char *seq[]={"  -65x"," +099","2147483647","-2147483648","2147483648","-2147483649","18999119988109988881363","-18446744073709551616","go","+"};
 for(U i=0;i<10;i++){*_errno()=0;out[160+2*i]=atol(seq[i]);out[161+2*i]=*_errno();}
 H h2=AddVectoredExceptionHandler(0,second),h1=AddVectoredExceptionHandler(1,first);
 out[180]=!!h1;out[181]=!!h2;
 if(h2&&h1){
    H param=0x5c123400+seed[5];RaiseException(0xe07a0331,0,1,&param);
    out[182]=a;out[183]=b;out[184]=c;out[185]=!!RemoveVectoredExceptionHandler(h1);
    param++;RaiseException(0xe07a0331,0,1,&param);out[186]=a;out[187]=b;out[188]=c;
    out[189]=!!RemoveVectoredExceptionHandler(h2);out[190]=!!RemoveVectoredExceptionHandler(h2);
 }
 out[191]=!!AddVectoredExceptionHandler(1,0);out[192]=GetLastError();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);n=0;
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
#else
#define F __declspec(dllimport)
F void ExitProcess(unsigned);
F void abort(void);
F void terminate(void);
F unsigned GetFileVersionInfoSizeW(const unsigned short*,unsigned*);
F int AtoL(const char*);
void entry(void){
#if MODE==1
 abort();
#elif MODE==2
 terminate();
#elif MODE==3
 GetFileVersionInfoSizeW(L"unavailable",0);
#elif MODE==4
 AtoL("99");
#endif
 ExitProcess(91);
}
#endif
