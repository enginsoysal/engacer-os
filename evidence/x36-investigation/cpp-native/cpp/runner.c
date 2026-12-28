typedef unsigned U;typedef __UINTPTR_TYPE__ H;
#define API __declspec(dllimport) __stdcall
API void ExitProcess(U);
API H GetStdHandle(int);
API U WriteFile(H,const void*,U,U*,void*);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
int _fltused=0;
int exercise(int);
static U *logbuf;
static int token;
void mark(U v){if(logbuf[0]>=6)ExitProcess(74);logbuf[++logbuf[0]]=v;}
int payload(void){return token;}
void run(U*data,int value){
 token=value;
 for(int k=0;k<3;k++){
   logbuf=data+8*k;
   logbuf[7]=(U)exercise(k);
 }
}
#ifdef HOST
void entry(void){
 U r[27]={0},n=0;
 H dll=LoadLibraryA("msvcrt.dll");
 H a=GetProcAddress(dll,"__CxxFrameHandler");
 H b=GetProcAddress(dll,"__CxxFrameHandler3");
 r[24]=!!a;r[25]=!!b;r[26]=a==b;
 run(r,16281);
 if(!WriteFile(GetStdHandle(-11),r,sizeof r,&n,0)||n!=sizeof r)ExitProcess(44);
 ExitProcess(0);
}
#endif
