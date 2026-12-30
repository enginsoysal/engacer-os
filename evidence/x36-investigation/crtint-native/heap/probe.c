#include "prefix.h"
typedef int(*CB)(H);
API CB _set_new_handler(CB);
API int _query_new_mode(void);
API int _set_new_mode(int);
API B*malloc(H);
API B*realloc(void*,H);
API B*calloc(H,H);
API void free(void*);
API int*_errno(void);
static B seed[128]={
#include "seed.h"
};
static U out[64];
static volatile U calls;
static H sizes[8];
static int handler(H n){U i=calls++;if(i<8)sizes[i]=n;return (i&1)==0;}
void entry(void){
 InitCommonControls();
 U *r=out;H n=25*1024*1024+seed[1];int *ep=_errno();
 r[0]=_query_new_mode();r[1]=!_set_new_handler(handler);
 *ep=0;r[2]=!malloc(n);r[3]=*ep;r[4]=calls;
 r[5]=_set_new_mode(1);r[6]=_query_new_mode();
 *ep=0;r[7]=_set_new_mode(-1);r[8]=*ep;r[9]=_query_new_mode();
 B*p=malloc(128);if(!p)ExitProcess(74);
 for(U i=0;i<128;i++)p[i]=seed[i];
 r[10]=calls;
 *ep=0;r[11]=!malloc(n);r[12]=*ep;r[13]=calls;
 *ep=0;r[14]=!realloc(p,n+3);r[15]=*ep;r[16]=calls;
 if(r[14])for(U i=0;i<128;i++)r[17]+=p[i]!=seed[i];else ExitProcess(72);
 *ep=0;r[18]=!calloc(n+7,2);r[19]=*ep;r[20]=calls;
 B*q=calloc(4097,3);r[21]=!!q;
 if(q){for(U i=0;i<4097*3;i++)r[22]+=q[i]!=0;free(q);}
 B*t=realloc(p,8193);r[23]=!!t;
 if(t){for(U i=0;i<128;i++)r[24]+=t[i]!=seed[i];t[8192]=99;r[25]=t[8192];free(t);}else free(p);
 r[26]=calls;r[27]=_set_new_mode(0);r[28]=_query_new_mode();
 *ep=0;r[29]=!calloc(1,n);r[30]=*ep;r[31]=calls;
 r[32]=_set_new_handler(0)==handler;
 for(U i=0;i<8;i++)r[33+i]=sizes[i];
 U amt=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&amt,0)||amt!=sizeof out||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
