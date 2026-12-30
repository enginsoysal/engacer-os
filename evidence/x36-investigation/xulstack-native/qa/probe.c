#include "prefix.h"
typedef W (*Capture)(U,U,H*,U*);
API W RtlCaptureStackBackTrace(U,U,H*,U*);
static volatile U steps;
static U out[512],n;static Capture fp[2];
#define add(x) do{U val=(U)(x);out[n++]=val;}while(0)
__declspec(noinline) static void last(Capture f,U skip,U count){
 H frames[6];U hash=0xcafefeed;
 for(U i=0;i<6;i++)frames[i]=0x1234567887654321ULL;
 U read=f(skip,count,&frames[1],count?&hash:0);add(read);add(hash);
 for(U i=0;i<6;i++){add(frames[i]);add(frames[i]>>32);}
 steps++;
}
__declspec(noinline) static void middle(Capture f,U skip,U count){
 last(f,skip,count);steps++;
}
__declspec(noinline) static void outer(Capture f,U skip,U count){
 middle(f,skip,count);steps++;
}
void entry(void){
 InitCommonControls();
 fp[0]=RtlCaptureStackBackTrace;H h=LoadLibraryA("ntdll.dll");fp[1]=(Capture)GetProcAddress(h,"RtlCaptureStackBackTrace");
 for(U k=0;k<2;k++){
   if(!fp[k])ExitProcess(81);
   for(U j=0;j<5;j++)outer(fp[k],j==2?1:0,j<2?3:j==2?2:j==3?1:0);
   add(fp[k](0,3,0,0));
 }
 add(steps);
 out[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
