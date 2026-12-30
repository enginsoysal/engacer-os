#include "prefix.h"
typedef struct{int bias;W name[32],sd[8];int sb;W dst[32],dd[8];int db;} Z;
typedef struct{Z z;W key[128];B ignore;} D;
_Static_assert(sizeof(Z)==172&&sizeof(D)==432,"layouts");
API U GetTimeZoneInformation(Z*);
API U GetDynamicTimeZoneInformation(D*);
API int GetTimeZoneInformationForYear(W,const D*,Z*);
API int SystemTimeToTzSpecificLocalTime(const Z*,const W*,W*);
API int TzSpecificLocalTimeToSystemTime(const Z*,const W*,W*);
static const W now[8]={2024,2,4,29,23,30,17,420};
static D fixed={{-345,L"Test"}},unknown={{-345,L"Test"},L"QA_Never_A_Zone_987"},utc={{-345,L"Test"},L"UTC"};
static D rel={{300,L"Test",{0,11,0,1,2},0,L"Other",{0,3,0,2,2},-60}};
static U out[1024],n;
#define add(x) out[n++]=(U)(x)
static void convert(const Z*z){
 W*local=(W*)(out+844+12*n);
 SetLastError(0);U ok=SystemTimeToTzSpecificLocalTime(z,now,local);U err=ok?0:GetLastError();add(ok);add(err);
 if(ok)add(TzSpecificLocalTimeToSystemTime(z,local,local+8));else add(0);
}
void entry(void){
 InitCommonControls();
 Z*main=(Z*)(out+64);D*dyn=(D*)(out+108);
 add(GetTimeZoneInformation(main));add(GetDynamicTimeZoneInformation(dyn));
 convert(0);convert(&dyn->z);convert(&fixed.z);convert(&rel.z);
 for(U i=0;i<7;i++){
  if(i==6)rel.ignore=1;
  const D*x=i==0?0:i==1?dyn:i==2?&utc:i==3?&fixed:i==4?&unknown:&rel;
  for(U j=0;j<2;j++){
   Z*dest=(Z*)(out+220+44*(2*i+j));
   SetLastError(0);U ok=GetTimeZoneInformationForYear((W)(2023+j),x,dest);U err=ok?0:GetLastError();add(ok);add(err);
  }
 }
 H t=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U count=0;
 if(!WriteFile(t,out,sizeof out,&count,0)||count!=sizeof out||!CloseHandle(t))ExitProcess(82);
 ExitProcess(0);
}
