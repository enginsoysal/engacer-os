#include "prefix.h"
#include "cases.h"
API char*_Getmonths(void);API W*_W_Getmonths(void);
API char*_Getdays(void);API W*_W_Getdays(void);
API void*_Gettnames(void);API void*_W_Gettnames(void);
API H _Strftime(char*,H,const char*,const int*,void*);
API H _Wcsftime(W*,H,const W*,const int*,void*);
API int *_errno(void);API void free(void*);
static struct {U r[64];W s[28][192];} row;
static char tmp[192];static W wide[192];
static void place(U k,const char*s){if(!s)ExitProcess(74);for(U j=0;j<192&&s[j];j++)row.s[k][j]=(B)s[j];}
static void putwide(U k,const W*s){if(!s)ExitProcess(75);for(U j=0;j<192&&s[j];j++)row.s[k][j]=s[j];}
void entry(void){
 InitCommonControls();U*r=row.r;
 char*d=_Getdays(),*m=_Getmonths(); W*wd=_W_Getdays(),*wm=_W_Getmonths();
 place(0,d);place(1,m);putwide(2,wd);putwide(3,wm);
 free(d);free(m);free(wd);free(wm);
 void*dt=_Gettnames(),*wt=_W_Gettnames();r[0]=!!dt;r[1]=!!wt;r[2]=dt!=wt;
 for(U i=0;i<12;i++){
  U k=4+2*i;
  r[k]=_Strftime(tmp,192,FMT,dates[i],i%2?dt:0);
  place(k,tmp);
  r[k+1]=_Wcsftime(wide,192,WFMT,dates[i],i%2?wt:0);
  putwide(k+1,wide);
 }
 free(dt);free(wt);
 tmp[4]=42;wide[4]=43;
 *_errno()=0;r[28]=_Strftime(tmp,4,"%Y",dates[0],0);r[29]=*_errno();r[30]=!tmp[0];r[31]=tmp[4];
 *_errno()=0;r[32]=_Wcsftime(wide,4,L"%Y",dates[0],0);r[33]=*_errno();r[34]=!wide[0];r[35]=wide[4];
 *_errno()=0;r[36]=_Strftime(tmp,192,"X%Q",dates[0],0);r[37]=*_errno();r[38]=!tmp[0];
 *_errno()=0;r[39]=_Wcsftime(wide,192,L"X%Q",dates[0],0);r[40]=*_errno();r[41]=!wide[0];
 r[42]=_Strftime(tmp,5,"%Y",dates[0],0);r[43]=!tmp[4];
 r[44]=_Wcsftime(wide,5,L"%Y",dates[0],0);r[45]=!wide[4];
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,&row,sizeof row,&amt,0)||amt!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
