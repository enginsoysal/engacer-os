#include "prefix.h"
typedef void* F;typedef long long Pos;
API F fopen(const char*,const char*);API int fclose(F);API int fflush(F);API int fgetc(F);
API H fread(void*,H,H,F);API int fseek(F,int,int);API int fgetpos(F,Pos*);
API int setvbuf(F,char*,int,H);API int _get_stream_buffer_pointers(F,char***,char***,int**);
API int fputs(const char*,F);API int rand_s(U*);
API int *_errno(void);
static const B seed[128]={
#include "seed.h"
};
static U r[128];static char buf[18],text[14],out[16];
#define FILE36 "C:\\Users\\Owner\\Documents\\restart.bin"
static void mark(int stage){
 W path[]=DOC L"stage0.bin";path[sizeof(path)/2-6]='0'+stage;
 H f=CreateFileW(path,0x40000000,0,0,1,0,0);U n=0;
 if(!WriteFile(f,&stage,4,&n,0)||n!=4||!CloseHandle(f))ExitProcess(84);
 Sleep(4000);
}
static U pos(F f){Pos p=0;return fgetpos(f,&p)?0xffffffff:(U)p;}
void entry(void){
 InitCommonControls();
 U a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1u),"c"(0));
 r[0]=(c>>30)&1;
 *_errno()=0;r[1]=rand_s(0);r[2]=*_errno();
 U first=0;for(U i=0;i<16;i++){
   *_errno()=0;U v=0x45678912;int e=rand_s(&v);
   if(!i)first=v;
   r[3]+=!e;r[4]+=e==5&&*_errno()==5&&v==0;r[5]|=v!=first;
 }
 for(U i=0;i<13;i++)text[i]='a'+seed[i]%26;
 F f=fopen(FILE36,"wb");if(!f)ExitProcess(70);
 r[6]=fputs("A",f)>=0;r[7]=fclose(f);
 f=fopen(FILE36,"ab");if(!f)ExitProcess(71);
 char **base=0,**cur=0;int*count=0;
 buf[0]=42;buf[17]=43;
 r[8]=setvbuf(f,buf+1,0,16);r[9]=_get_stream_buffer_pointers(f,&base,&cur,&count);
 if(!base||!cur||!count)ExitProcess(72);
 r[10]=*base==buf+1;r[11]=*cur==*base;
 r[12]=fputs(text,f)>=0;r[13]=*cur-*base;r[14]=*count;
 for(U i=0;i<13;i++)r[15]+=buf[i+1]==text[i];
 mark(1);
 r[16]=fflush(f);r[17]=*cur==*base;
 mark(2);
 r[18]=fputs("BC",f)>=0;r[19]=*cur-*base;r[20]=*count;
 r[21]=fclose(f);r[22]=buf[0]==42&&buf[17]==43;
 *_errno()=0;r[23]=_get_stream_buffer_pointers(f,&base,&cur,&count);r[24]=*_errno();
 mark(3);
 f=fopen(FILE36,"rb");if(!f)ExitProcess(73);
 r[25]=setvbuf(f,buf+1,0,8);r[26]=_get_stream_buffer_pointers(f,&base,&cur,&count);
 r[27]=fgetc(f);r[28]=*cur-*base;r[29]=*count;
 for(U i=0;i<7;i++)r[30]+=buf[i+2]==text[i];
 r[31]=pos(f);r[32]=fseek(f,2,1);r[33]=pos(f);r[34]=fread(out,1,5,f);
 for(U i=0;i<5;i++)r[35]+=out[i]==text[i+2];
 r[36]=pos(f);r[37]=fclose(f);
 f=fopen(FILE36,"ab");if(!f)ExitProcess(74);
 *_errno()=0;r[38]=setvbuf(f,buf+1,0,1);r[39]=*_errno();
 *_errno()=0;r[40]=setvbuf(f,buf+1,7,8);r[41]=*_errno();
 r[42]=setvbuf(f,0,4,0);r[43]=_get_stream_buffer_pointers(f,&base,&cur,&count);
 r[44]=!*base&&!*cur&&!*count;r[45]=fputs("D",f)>=0;r[46]=!*base&&!*cur&&!*count;r[47]=fclose(f);
 f=fopen(FILE36,"rb");if(!f)ExitProcess(75);
 r[48]=setvbuf(f,0,0,12);r[49]=_get_stream_buffer_pointers(f,&base,&cur,&count);
 r[50]=*base&&*base!=buf+1;r[51]=fgetc(f);r[52]=*count;r[53]=fclose(f);
 *_errno()=0;r[54]=_get_stream_buffer_pointers(0,&base,&cur,&count);r[55]=*_errno();
 U n=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,r,sizeof r,&n,0)||n!=sizeof r||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
