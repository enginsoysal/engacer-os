#include "prefix.h"
typedef void* F;
API F fopen(const char*,const char*);
API int fclose(F);API int _fileno(F);
API int _write(int,const void*,U);
API int *__p__commode(void);
API int _set_fmode(int);
API int _get_fmode(int*);
API int *_errno(void);
static U row[80];static B data[128]={
#include "seed.h"
};
void entry(void){
 InitCommonControls();int *ep=_errno(),m=-1,*c=__p__commode();
 row[0]=_get_fmode(&m);row[1]=m;row[2]=*c;*c=0x4000;
 row[3]=*__p__commode();row[4]=c==__p__commode();
 *ep=0;row[5]=_get_fmode(0);row[6]=*ep;
 *ep=0;row[7]=_set_fmode(0x10000);row[8]=*ep;row[9]=_get_fmode(&m);row[10]=m;
 *ep=0;row[11]=_write(-1,data,1);row[12]=*ep;
 data[0]=10;data[1]=0;data[2]=13;data[3]=10;data[127]=10;
 for(U i=0;i<4;i++){
  char p[]="C:\\Users\\Owner\\Documents\\fd0.bin";p[sizeof p-6]='0'+i;
  U*r=row+16+i*16;
  r[0]=_set_fmode((i&1)?0x8000:0x4000);r[1]=_get_fmode(&m);r[2]=m;
  F f=fopen(p,i<2?"w":i==2?"wb":"wt");if(!f)ExitProcess(74);
  int fd=_fileno(f);r[3]=fd>=3;
  r[4]=_set_fmode((i&1)?0x4000:0x8000);
  *ep=0;r[5]=_write(fd,0,1);r[6]=*ep;
  r[7]=_write(fd,data,0);r[8]=_write(fd,data,3);r[9]=_write(fd,data+3,125);
  r[10]=fclose(f);*ep=0;r[11]=_write(fd,data,1);r[12]=*ep;
  *c=0;
 }
 row[13]=*__p__commode();
 H f=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(f))ExitProcess(83);
 ExitProcess(0);
}
