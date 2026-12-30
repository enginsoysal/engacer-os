#include "prefix.h"
API int *_errno(void);
API U _control87(U,U);
API int fegetround(void);
API int strerror_s(char*,H,int);
API H _set_invalid_parameter_handler(H);
API void _invalid_parameter_noinfo(void);
API void _wassert(const W*,const W*,U);
API void perror(const char*);
API H signal(U,H);
API int raise(int);
API U GetModuleFileNameW(H,W*,U);
API U SetEnvironmentVariableW(const W*,const W*);
API U GetEnvironmentVariableW(const W*,W*,U);
API U CreateProcessW(const W*,W*,void*,void*,U,U,void*,const W*,void*,void*);
API U WaitForSingleObject(H,U);
API U GetExitCodeProcess(H,U*);
API U CreatePipe(H*,H*,void*,U);
static struct {U size;void*security;U inherit;} sa={24,0,1};
static U si[26]={104},index;
static struct {H p,t;U pid,tid;} pi;
static W path[512],v[512];
static struct {U words[112];char text[8][80];B pipe[1024];} r;
static volatile U badcount,badargs,sigcount,lastsig,subtype;
static void invalid(const W*x,const W*f,const W*src,U line,H p){badcount++;if(x||f||src||line||p)badargs++;}
static void cb(int i){sigcount++;lastsig=i;}
static void fp(int i,int type){sigcount++;lastsig=i;subtype=type;}
static void add(U u){r.words[index++]=u;}
static void exercise(U sig,H fn){
 H old=signal(sig,fn);add(!old);
 if(old==~(H)0){add(*_errno());return;}
 add(raise(sig));add(sigcount);add(lastsig);add(subtype);
 add(signal(sig,1)==0);add(raise(sig));add(sigcount);add(signal(sig,0)==1);
}
void entry(void){
 InitCommonControls();
 U n=0;
 if(GetEnvironmentVariableW(L"QA_RT_XUL",v,512)){
  *_errno()=2;perror("missing-data");
  _wassert(L"counter == 1729",L"qa-fixture.c",831);ExitProcess(82);
 }
 U orig=_control87(0,0);
 for(U i=1;i<=4;i++){
    add(_control87((i&3)<<8,0x300)&0x300);add(fegetround());add(_control87(0,0)&0x300);
    U csr;__asm__ volatile ("stmxcsr %0":"=m"(csr));add((csr>>13)&3);
 }
 _control87(orig,0x300);
 U err[8]={0,2,9,13,22,34,2,13};
 for(U i=0;i<8;i++)add(strerror_s(r.text[i],i==7?1:i==6?5:80,err[i]));
 H prior=_set_invalid_parameter_handler((H)invalid);
 add(!prior);_invalid_parameter_noinfo();add(badcount);add(badargs);
 add(_set_invalid_parameter_handler(prior)==(H)invalid);
 exercise(2,(H)cb);exercise(8,(H)fp);
 if(!GetModuleFileNameW(0,path,512))ExitProcess(95);
 H rd=0,wr=0;
 if(!CreatePipe(&rd,&wr,&sa,0))ExitProcess(96);
 si[15]=0x100;((H*)si)[10]=rd;((H*)si)[11]=wr;((H*)si)[12]=wr;
 add(SetEnvironmentVariableW(L"QA_RT_XUL",L"1"));
 U launched=CreateProcessW(path,0,0,0,1,0,0,0,si,&pi);
 add(launched);
 if(launched){
  add(WaitForSingleObject(pi.p,60000));
  U status=0;add(GetExitCodeProcess(pi.p,&status));add(status);CloseHandle(pi.t);CloseHandle(pi.p);
 }
 CloseHandle(wr);
 if(launched)add(ReadFile(rd,r.pipe,sizeof r.pipe,&n,0));
 add(n);CloseHandle(rd);
 r.words[111]=index;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,&r,sizeof r,&written,0)||written!=sizeof r||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
