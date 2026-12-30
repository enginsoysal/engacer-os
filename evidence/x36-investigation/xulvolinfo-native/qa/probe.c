#include "prefix.h"
API U GetVolumeInformationW(const W*,W*,U,U*,U*,U*,W*,U);
static U r[512],n;
#define add(x) do{U val=(U)(x);r[n++]=val;}while(0)
static void query(const W*path,U labelcap,U fscap){
 W label[10],fs[10];for(U i=0;i<10;i++)label[i]=fs[i]=0xabc4;
 U serial=0,flags=0,limit=0;
 SetLastError(0);U ok=GetVolumeInformationW(path,label+1,labelcap,&serial,&limit,&flags,fs+1,fscap);
 add(ok);add(ok?0:GetLastError());
 U bad=label[0]!=0xabc4||fs[0]!=0xabc4;
 for(U i=1;i<10;i++)if((i>labelcap&&label[i]!=0xabc4)||(i>fscap&&fs[i]!=0xabc4))bad=1;
 add(bad);
 if(ok){add(serial);add(flags);add(limit);add(label[1]);add(fs[1]);add(fs[2]);add(fs[3]);}
}
void entry(void){
 InitCommonControls();
 H old=CreateFileW(DOC L"report.bin",0x80000000,0,0,3,0,0);U cold=old!=~(H)0;
 if(cold)CloseHandle(old);
 add(cold);query(L"C:\\",8,8);query(0,8,8);query(L"c:\\",1,3);
 query(L"Q:\\",8,8);query(L"C:\\",8,2);query(0,0,8);
 U serial=0;add(GetVolumeInformationW(0,0,0,&serial,0,0,0,0));add(serial);
 add(GetVolumeInformationW(L"C:\\",0,0,0,0,0,0,0));r[511]=n;
 H t=CreateFileW(cold?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,r,sizeof r,&count,0)||count!=sizeof r||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
