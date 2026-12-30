#include "prefix.h"
typedef void* F;typedef long long Pos;
API F __acrt_iob_func(U);
API F fopen(const char*,const char*);API int fclose(F);API int _fileno(F);
API H fread(void*,H,H,F);API H fwrite(const void*,H,H,F);
API int fseek(F,int,int);API int _fseeki64(F,Pos,int);
API int fgetpos(F,Pos*);API int fsetpos(F,const Pos*);
API int ungetc(int,F);API W ungetwc(W,F);API W fputwc(W,F);API W fgetwc(F);
API int *_errno(void);
static const B seed[128]={
#include "seed.h"
};
#define N (4097*17)
static B source[N],out[N+32];
static U r[128];
static U position(F f){Pos p=0;return fgetpos(f,&p)?0xffffffff:(U)p;}
#define ROOT "C:\\Users\\Owner\\Documents\\"
void entry(void){
 InitCommonControls();
 for(U i=0;i<3;i++){F p=__acrt_iob_func(i);r[i]=p&&_fileno(p)==i&&p==__acrt_iob_func(i);}
 r[3]=!__acrt_iob_func(3);r[4]=!__acrt_iob_func(0xffffffff);
 for(U i=0;i<N;i++)source[i]=(B)(seed[i&127]^(i>>6)^((i*71)>>11));
 F f=fopen(ROOT "restart.bin","wb");
 if(!f)ExitProcess(74);
 r[5]=fwrite(source,17,4097,f);r[6]=position(f);r[7]=fclose(f);
 f=fopen(ROOT "restart.bin","rb");
 if(!f)ExitProcess(75);
 for(U i=N;i<N+32;i++)out[i]=0x71;
 r[8]=fread(out,16,N/16+1,f);
 for(U i=0;i<N;i++)r[9]+=out[i]==source[i];
 for(U i=N;i<N+32;i++)r[10]+=out[i]==0x71;
 r[11]=position(f);r[12]=fread(out,1,1,f);
 r[13]=ungetc(217,f);r[14]=position(f);r[15]=ungetc(22,f);
 r[16]=fread(out,1,1,f);r[17]=out[0];r[18]=position(f);
 r[19]=fseek(f,99,0);r[20]=position(f);
 Pos p=0;r[21]=fgetpos(f,&p);r[22]=(U)p;
 r[23]=_fseeki64(f,-3,2);r[24]=position(f);r[25]=fread(out,1,3,f);
 r[26]=out[0];r[27]=out[1];r[28]=out[2];
 r[29]=fsetpos(f,&p);r[30]=position(f);
 r[31]=ungetc(190,f);r[32]=position(f);r[33]=fseek(f,-1,1);
 r[34]=position(f);r[35]=fread(out,1,1,f);r[36]=out[0];
 *_errno()=0;r[37]=fseek(f,1,4);r[38]=*_errno();
 *_errno()=0;r[39]=fread(out,(H)-1,3,f);r[40]=*_errno();
 *_errno()=0;r[41]=fgetpos(f,0);r[42]=*_errno();
 *_errno()=0;r[43]=fsetpos(f,0);r[44]=*_errno();
 r[45]=ungetc(-1,f);r[46]=position(f);r[47]=fclose(f);
 f=fopen(ROOT "QAwide.bin","wb");if(!f)ExitProcess(76);
 *_errno()=0;r[48]=fwrite(source,(H)-1,2,f);r[49]=*_errno();r[50]=position(f);
 r[51]=fputwc(0x03a9,f);r[52]=fputwc(0xd83d,f);r[53]=fputwc(0xde00,f);r[54]=position(f);r[55]=fclose(f);
 f=fopen(ROOT "QAwide.bin","rb");if(!f)ExitProcess(77);
 r[56]=fgetwc(f);r[57]=position(f);r[58]=ungetwc(0x4321,f);r[59]=position(f);r[60]=ungetwc(1,f);
 r[61]=fgetwc(f);r[62]=position(f);r[63]=fgetwc(f);r[64]=fgetwc(f);r[65]=position(f);
 r[66]=fgetwc(f);r[67]=ungetwc(0xffff,f);r[68]=ungetwc(0x03a3,f);r[69]=fgetwc(f);r[70]=position(f);r[71]=fclose(f);
 U n=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
