#include "prefix.h"
typedef struct {void *slot[3];} Tab;
typedef void(*Fn)(void);
API int _initialize_onexit_table(Tab*);
API int _register_onexit_function(Tab*,Fn);
API int _execute_onexit_table(Tab*);
API int _crt_atexit(Fn);
API int _initialize_narrow_environment(void);
API char** _get_initial_narrow_environment(void);
API int _configure_narrow_argv(int);
API int* __p___argc(void);
API char*** __p___argv(void);
API char*** __p__environ(void);
API void _cexit(void);
API int* _errno(void);
API U GetModuleFileNameA(H,char*,U);
API U GetEnvironmentVariableA(const char*,char*,U);
static const B seed[128]={
#include "seed.h"
};
static U row[256],pos;
static Tab a,b;
static void record(U k){if(pos<128)row[pos]=k;pos++;}
static void red(void){record(11);}
static void blue(void){record(22);}
static void amber(void){record(33);}
static void green(void){record(44);}
static Fn const fn[]={red,blue,amber,green};
static int eq(const char *a,const char *b){if(!a||!b)return 0;while(*a&&*a==*b){a++;b++;}return *a==*b;}
static char full[1024],tmp[1024];
static int var(char **v,const char *key){
 if(!v||!GetEnvironmentVariableA(key,tmp,1024))return 0;
 for(unsigned i=0;i<256&&v[i];i++){
  U k=0;
  while(key[k]&&key[k]==v[i][k])k++;
  if(!key[k]&&v[i][k]=='='&&eq(v[i]+k+1,tmp))return 1;
 }
 return 0;
}
void entry(void){
 InitCommonControls();
 U *r=row+128;
 r[0]=_initialize_onexit_table(&a);
 r[1]=_initialize_onexit_table(&b);
 for(U i=0;i<97;i++)r[2]|=_register_onexit_function(&a,fn[seed[i]&3]);
 r[3]=_register_onexit_function(&b,blue);
 r[4]=_register_onexit_function(&b,red);
 r[5]=_execute_onexit_table(&b);r[6]=pos;
 r[7]=_execute_onexit_table(&b);r[8]=pos;
 r[9]=_execute_onexit_table(&a);r[10]=pos;
 r[11]=_initialize_onexit_table(&a);
 r[12]=_register_onexit_function(&a,green);
 r[13]=_execute_onexit_table(&a);r[14]=pos;
 r[15]=_register_onexit_function(&a,0);
 r[16]=_execute_onexit_table(0);
 r[17]=_crt_atexit(amber);
 r[18]=_crt_atexit(green);
 _cexit();r[19]=pos;_cexit();r[20]=pos;
 int*cnt=__p___argc();char***argv=__p___argv();
 if(!cnt||!argv)ExitProcess(73);
 r[21]=_configure_narrow_argv(0);r[22]=*cnt;r[23]=!!*argv;
 r[24]=_configure_narrow_argv(1);r[25]=*cnt;
 if(*cnt==1&&*argv&&**argv){
   r[26]=!(*argv)[1];r[27]=GetModuleFileNameA(0,full,1024)&&eq(full,**argv);
   for(U i=0; i<128 && (**argv)[i];i++)((B*)(r+64))[i]=(**argv)[i];
 }
 *_errno()=0;r[28]=_configure_narrow_argv(73);r[29]=*_errno();r[30]=*cnt;
 r[31]=__p___argc()==cnt&&__p___argv()==argv;
 r[32]=_initialize_narrow_environment();
 char**init=_get_initial_narrow_environment();char***curr=__p__environ();
 if(!init||!curr||!*curr)ExitProcess(74);
 r[33]=var(init,"TEMP");r[34]=var(*curr,"TEMP");r[35]=var(init,"USERPROFILE");r[36]=var(*curr,"USERPROFILE");
 for(U i=0;i<256;i++){if(!init[i]){r[37]=i>0;break;}}
 U n=0;H file=CreateFileW(DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,row,sizeof row,&n,0)||n!=sizeof row||!CloseHandle(file))ExitProcess(83);
 ExitProcess(0);
}
