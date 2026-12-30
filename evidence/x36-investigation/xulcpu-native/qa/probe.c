#include "prefix.h"
API U GetSystemCpuSetInformation(void*,U,U*,H,U);
API U WTSGetActiveConsoleSessionId(void);
API U GetProcessAffinityMask(H,H*,H*);
API void GetSystemInfo(void*);
API U ProcessIdToSessionId(U,U*);
API H GetCurrentProcess(void);
static U r[512],n;
#define add(x) do{U val=(U)(x);r[n++]=val;}while(0)
static void query(U size,H process,U flags){
 H buf[10],required=0xcafefeed00badbadULL;
 for(U i=0;i<10;i++)buf[i]=0xababababababababULL;
 SetLastError(0xbeba);
 U ok=GetSystemCpuSetInformation(size?(void*)&buf[1]:0,size,(U*)&required,process,flags);
 U err=GetLastError();
 add(ok);add(ok?0:err);add(required>>32);add((!flags&&process!=0x5bad)?(U)required:0);
 U intact=1;
 for(U i=0;i<80;i++)if(i<8||i>=8+(ok?32:0))if(((B*)buf)[i]!=0xab)intact=0;
 add(intact);
 if(ok)for(U i=0;i<8;i++)add(((U*)&buf[1])[i]);
}
void entry(void){
 InitCommonControls();
 H info[8]={0},pm=0,sm=0,p=GetCurrentProcess();U sess=0xffffffff;
 GetSystemInfo(info);add(info[3]);add(info[3]>>32);add(info[4]);
 add(GetProcessAffinityMask(p,&pm,&sm));add(pm);add(pm>>32);add(sm);add(sm>>32);
 add(ProcessIdToSessionId(GetCurrentProcessId(),&sess));add(sess);add(WTSGetActiveConsoleSessionId());
 query(0,0,0);query(1,p,0);query(16,0,0);query(31,p,0);query(32,p,0);query(64,0,0);query(64,p,1);query(64,0x5bad,0);
 r[511]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,r,sizeof r,&count,0)||count!=sizeof r||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
