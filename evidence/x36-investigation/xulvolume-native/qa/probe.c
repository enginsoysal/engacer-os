#include "prefix.h"
API U QueryDosDeviceW(const W*,W*,U);
API U GetVolumePathNameW(const W*,W*,U);
API U K32GetProcessImageFileNameW(H,W*,U);
API U GetFinalPathNameByHandleW(H,W*,U,U);
API U SetCurrentDirectoryW(const W*);
static const B seed[128]={
#include "seed.h"
};
typedef struct {U r[128];W name[13][128];B read[128];} Report;
static Report report;
static U n;static W scratch[256];
#define add(v) report.r[n++]=(U)(v)
#define bad(v) do{SetLastError(0);add(v);add(GetLastError());}while(0)
void entry(void){
 InitCommonControls();
 W (*names)[128]=report.name;
 for(U i=0;i<13;i++)for(U j=0;j<128;j++)names[i][j]=0x5371;
 add(QueryDosDeviceW(0,names[0],128));add(QueryDosDeviceW(L"C:",names[1],128));add(QueryDosDeviceW(L"c:",names[2],128));
 bad(QueryDosDeviceW(L"Q:",scratch,128));bad(QueryDosDeviceW(L"C:",scratch,2));bad(QueryDosDeviceW(0,scratch,1));
 add(SetCurrentDirectoryW(L"C:\\Users\\Owner\\Documents"));
 add(GetVolumePathNameW(DOC L"restart.bin",names[3],128));add(GetVolumePathNameW(L".\\restart.bin",names[4],128));
 add(GetVolumePathNameW(DOC,names[5],3));add(GetVolumePathNameW(DOC,names[6],4));
 bad(GetVolumePathNameW(L"Q:\\invalid",scratch,128));bad(GetVolumePathNameW(DOC,scratch,2));
 add(K32GetProcessImageFileNameW(~(H)0,names[7],128));
 bad(K32GetProcessImageFileNameW(~(H)0,scratch,2));bad(K32GetProcessImageFileNameW(0,scratch,128));
 H f=CreateFileW(L".\\restart.bin",0xc0000000,0,0,1,0,0);add(f!=~(H)0);
 U count=0;add(WriteFile(f,seed,128,&count,0));add(count);
 for(U i=0;i<3;i++){
  U len=GetFinalPathNameByHandleW(f,names[8+i],128,i*2);add(len);
  add(GetFinalPathNameByHandleW(f,0,0,i*2));
  add(GetFinalPathNameByHandleW(f,scratch,2,i*2));
  if(len<128)add(GetFinalPathNameByHandleW(f,scratch,len,i*2));
 }
 bad(GetFinalPathNameByHandleW(f,scratch,128,1));bad(GetFinalPathNameByHandleW(f,scratch,128,8));
 add(CloseHandle(f));bad(GetFinalPathNameByHandleW(f,scratch,128,0));
 f=CreateFileW(names[8],0x80000000,0,0,3,0,0);add(f!=~(H)0);
 count=0;add(ReadFile(f,report.read,128,&count,0));add(count);add(CloseHandle(f));
 report.r[127]=n;
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(t,&report,sizeof report,&count,0)||count!=sizeof report||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
