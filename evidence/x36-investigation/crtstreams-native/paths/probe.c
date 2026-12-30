#include "prefix.h"
typedef void* F;
API int _wchdir(const W*);API W*_wgetcwd(W*,int);
API int _wrename(const W*,const W*);API int _wremove(const W*);API int _wrmdir(const W*);
API void _lock_file(F);API void _unlock_file(F);
API F _fsopen(const char*,const char*,int);API F _wfsopen(const W*,const W*,int);
API F fopen(const char*,const char*);API int fclose(F);API int fflush(F);API int fputc(int,F);API int fgetc(F);API int _fileno(F);
API void free(void*);API int *_errno(void);
API U CreateDirectoryW(const W*,void*);
API U GetCurrentThreadId(void);API U GetExitCodeThread(H,U*);API U WaitForSingleObject(H,U);
API H CreateThread(void*,H,U(*)(void*),void*,U,U*);
static const B seed[128]={
#include "seed.h"
};
static U r[128];static volatile U phase;
static int eq(const W*a,const W*b){if(!a||!b)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static U worker(void*p){
 r[45]=GetCurrentThreadId(); phase=1;
 _lock_file(p);phase=2;r[46]=fputc(seed[7],p);
 _unlock_file(p);phase=3;return 0x261200+seed[2];
}
#define SUB DOC L"QApath"
static W cwd[512];
void entry(void){
 InitCommonControls();
 r[0]=CreateDirectoryW(SUB,0);
 r[1]=_wchdir(SUB);
 r[2]=_wgetcwd(cwd,512)==cwd;r[3]=eq(cwd,SUB);
 W*x=_wgetcwd(0,0);r[4]=eq(x,SUB);if(x)free(x);
 *_errno()=0;r[5]=!_wgetcwd(cwd,3);r[6]=*_errno();
 *_errno()=0;r[7]=_wchdir(L"Missing-dir");r[8]=*_errno();
 r[9]=eq(_wgetcwd(cwd,512),SUB);
 *_errno()=0;F out=_wfsopen(L"stage.bin",L"wb",0x10);r[10]=!!out;r[11]=*_errno();
 if(!out)goto finish;
 r[12]=_fileno(out)>=3;
 *_errno()=0;F bad=_fsopen("stage.bin","rb",0x40);r[13]=!bad;r[14]=*_errno();if(bad)fclose(bad);
 _lock_file(out);_lock_file(out);
 for(U i=0;i<128;i++)r[15]+=fputc(seed[i],out)==seed[i];
 r[16]=fputc(10,out);r[17]=fputc(26,out);r[18]=fputc(255,out);r[19]=fflush(out);
 U child=0;H t=CreateThread(0,0,worker,out,0,&child);
 if(!t)ExitProcess(82);
 for(U i=0;i<5000&&!phase;i++)Sleep(1);
 r[20]=phase;r[21]=WaitForSingleObject(t,175);r[22]=phase;
 _unlock_file(out);
 r[23]=WaitForSingleObject(t,175);r[24]=phase;
 _unlock_file(out);
 r[25]=WaitForSingleObject(t,30000);r[26]=phase;
 r[27]=GetExitCodeThread(t,&r[28]);r[29]=CloseHandle(t);
 r[30]=GetCurrentThreadId();r[31]=child;
 r[32]=fclose(out);
 F a=_fsopen("stage.bin","rb",0x20),b=fopen("stage.bin","rb");
 r[33]=!!a;r[34]=!!b;r[35]=a&&b&&_fileno(a)!=_fileno(b);
 *_errno()=0;bad=_wfsopen(L"stage.bin",L"ab",0x40);r[36]=!bad;r[37]=*_errno();if(bad)fclose(bad);
 if(a){r[38]=fgetc(a);r[39]=fclose(a);}
 if(b){for(U i=0;i<128;i++)r[40]+=fgetc(b)==seed[i];r[41]=fgetc(b);r[42]=fgetc(b);r[43]=fgetc(b);r[44]=fgetc(b);r[47]=fgetc(b);r[48]=fclose(b);}
 *_errno()=0;bad=_fsopen("stage.bin","rb",0x99);r[49]=!bad;r[50]=*_errno();if(bad)fclose(bad);
 r[51]=_wrename(L"stage.bin",DOC L"restart.bin");
 *_errno()=0;r[52]=_wremove(L"stage.bin");r[53]=*_errno();
 F c=fopen("remove.bin","wb");
 if(c){r[54]=fputc(77,c);r[55]=fclose(c);r[56]=_wremove(L"remove.bin");}
 *_errno()=0;bad=_wfsopen(L"C:\\Users\\Other\\QA-denied.bin",L"wb",0x40);r[57]=!bad;r[58]=*_errno();if(bad)fclose(bad);
 r[59]=_wchdir(DOC);r[60]=_wrmdir(SUB);
 *_errno()=0;r[61]=_wrmdir(SUB);r[62]=*_errno();
 *_errno()=0;r[63]=_wremove(0);r[64]=*_errno();
finish:;
 U n=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
