#include "prefix.h"
typedef void* F;
API int _wopen(const W*,int,...);
API int _close(int);
API int feof(F);
API int ftell(F);
API int _write(int,const void*,U);
API int fgetc(F);
API int fclose(F);
API int _fileno(F);
API F _fdopen(int,const char*);
API int _access(const char*,int);
API int _waccess(const W*,int);
API int *_errno(void);
static B seed[128]={
#include "seed.h"
};
static U r[128];
static const W name[]=DOC L"restart.bin";
static const char file[]="C:\\Users\\Owner\\Documents\\restart.bin";
void entry(void){
 InitCommonControls();int *ep=_errno();
 *ep=0;r[0]=_wopen(name,0x8000);r[1]=*ep;
 *ep=0;r[2]=_access(file,0);r[3]=*ep;
 *ep=0;r[4]=_waccess(name,4);r[5]=*ep;
 int fd=_wopen(name,0x8301,384);r[6]=fd>=3;
 if(fd<0)goto done;
 r[7]=_write(fd,seed,23);r[8]=_write(fd,seed+23,105);
 r[9]=_close(fd);*ep=0;r[10]=_close(fd);r[11]=*ep;
 r[12]=_access(file,0);r[13]=_access(file,4);r[14]=_waccess(name,0);r[15]=_waccess(name,4);
 fd=_wopen(name,0x8000);r[16]=fd>=3;if(fd<0)goto done;
 F f=_fdopen(fd,"rb");r[17]=!!f;if(!f)goto done;
 r[18]=_fileno(f)==fd;r[19]=ftell(f);r[20]=!!feof(f);
 for(int i=0;i<128;i++){int c=fgetc(f);((B*)(r+40))[i]=(B)c;if(c<0)r[21]++;if(i==58)r[22]=ftell(f);}
 r[23]=ftell(f);r[24]=!!feof(f);r[25]=fgetc(f);r[26]=!!feof(f);r[27]=ftell(f);
 r[28]=fclose(f);*ep=0;r[29]=_close(fd);r[30]=*ep;
 done:;
 H q=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(q,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(q))ExitProcess(83);
 ExitProcess(0);
}
