#include "prefix.h"
API H MonitorFromPoint(H,U);
API int GetMonitorInfoW(H,U*);
API int GetDeviceCaps(H,int);
API H GetDC(H);
API U ReleaseDC(H,H);
API U GetSystemMetrics(U);
API U GetScaleFactorForMonitor(H,U*);
API U GetDpiForMonitor(H,U,U*,U*);
static U out[96],n;
static void add(U u){out[n++]=u;}
#define GUARD 0xbdea0fe1
static void dpi(H m,U kind,U mask){
 U a[4]={GUARD,GUARD,GUARD,GUARD};
 add(GetDpiForMonitor(m,kind,mask&1?a+1:0,mask&2?a+2:0));
 for(U i=0;i<4;i++)add(a[i]);
}
static void scale(H m,U valid){
 U a[3]={GUARD,GUARD,GUARD};
 add(GetScaleFactorForMonitor(m,valid?a+1:0));
 for(U i=0;i<3;i++)add(a[i]);
}
void entry(void){
 InitCommonControls();
 U width=GetSystemMetrics(0),height=GetSystemMetrics(1);
 add(width);add(height);
 H m=MonitorFromPoint(((H)(height/2)<<32)|(width/2),0);
 add(m!=0);add(MonitorFromPoint(((H)(height-1)<<32)|(width-1),0)==m);
 add(MonitorFromPoint(width,0)==0);
 U info[10]={40};add(GetMonitorInfoW(m,info));for(U i=0;i<10;i++)add(info[i]);
 H dc=GetDC(0);add(dc!=0);
 add(GetDeviceCaps(dc,8));add(GetDeviceCaps(dc,10));add(GetDeviceCaps(dc,88));add(GetDeviceCaps(dc,90));add(ReleaseDC(0,dc));
 dpi(m,0,3);scale(m,1);
 dpi(m,1,3);dpi(m,2,3);dpi(m,13,3);
 dpi(m,0,1);dpi(m,0,2);dpi(0,0,3);dpi(m+1,0,3);
 scale(m,0);scale(0,1);scale(m+1,1);
 dpi(m,0,3);scale(m,1);out[95]=n;
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U written=0;
 if(!WriteFile(f,out,sizeof out,&written,0)||written!=sizeof out||!CloseHandle(f))ExitProcess(82);
 ExitProcess(0);
}
