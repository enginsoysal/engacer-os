/* Freestanding Windows caller. COMCTL32 InitCommonControls is linked by ordinal only. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
#define UNKNOWN L"ProgressClassAbsentQA"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API void Sleep(U);
API void InitCommonControls(void);
typedef struct {U style;H proc;int clsExtra,winExtra;H instance,icon,cursor,background;const W *menu,*name;} Class;
_Static_assert(sizeof(Class)==(sizeof(H)==4?40:72),"WNDCLASSW");
typedef U (__stdcall *Init)(U*);
typedef U (__stdcall *Info)(H,const W*,Class*);
typedef H (__stdcall *Create)(U,const W*,const W*,U,int,int,int,int,H,H,H,void*);
typedef U (__stdcall *Window)(H);
typedef H (__stdcall *Send)(H,U,H,H);

typedef H (__stdcall *Getter)(H,int);
typedef H (__stdcall *Setter)(H,int,H);
typedef U (__stdcall *Style)(H,int);
typedef H (__stdcall *Call)(H,H,U,H,H);
static U out[80];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W title[]=L"Procedure 000";
static volatile H prior,target,seenH,seenW,seenL;
static volatile U private_calls,forward_set,forward_get;
static Call invoke;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==0x8029){
   seenH=h;seenW=w;seenL=l;private_calls++;
   return (w^(l+(H)0x1435e78db3430000ULL))+(H)seed[29];
 }
 if(h==target&&msg==0x402)forward_set++;
 if(h==target&&msg==0x408)forward_get++;
 return invoke(prior,h,msg,w,l);
}
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll");
 Init init=(Init)GetProcAddress(controls,"InitCommonControlsEx");
 Info info=(Info)GetProcAddress(user,"GetClassInfoW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
#if defined(_WIN64)
 Window update=(Window)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif

 invoke=(Call)GetProcAddress(user,"CallWindowProcW");
 Send def=(Send)GetProcAddress(user,"DefWindowProcW");
 Style style=(Style)GetProcAddress(user,"GetWindowLongW");
#if defined(_WIN64)
 Getter get=(Getter)GetProcAddress(user,"GetWindowLongPtrW");
 Setter set=(Setter)GetProcAddress(user,"SetWindowLongPtrW");
#else
 Getter get=(Getter)GetProcAddress(user,"GetWindowLongW");
 Setter set=(Setter)GetProcAddress(user,"SetWindowLongW");
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!send;
 out[10]=!!invoke;out[11]=!!def;out[12]=!!style;out[13]=!!get;out[14]=!!set;
 for(U i=5;i<=14;i++)if(!out[i])goto report;
 InitCommonControls();out[15]=init(good);out[16]=info(0,PROGRESS,&wc);
 U k=fresh*8;for(U i=0;i<3;i++)title[10+i]='0'+seed[k+i]%10;
 H h=create(0,PROGRESS,title,0x10000000,166,114,414,256,0,0,0,0);
 out[17]=!!h;if(!h)goto report;
 H value=(H)0x587a31abf0130600ULL|seed[k+3];
 out[18]=style(h,-16);out[19]=!get(h,-21);
 out[20]=!set(h,-21,value);out[21]=get(h,-21)==value;
 out[22]=(U)def(h,13,28,(H)(out+56));
 SetLastError(0);out[23]=(U)invoke(0,h,0x8029,7,9);out[24]=GetLastError();
 target=h;prior=get(h,-4);
 out[25]=!!prior;out[26]=prior!=(H)on_message;
 SetLastError(0);out[72]=!!set(h,-4,0);out[73]=GetLastError();out[74]=get(h,-4)==prior;out[27]=set(h,-4,(H)on_message)==prior;
 out[28]=get(h,-4)==(H)on_message;
 H a=(H)0xac128acdd42bc500ULL|seed[k+4],b=(H)0x12561ef195d12000ULL|seed[k+5];
 H ret=send(h,0x8029,a,b);
 out[29]=(U)ret;
#if defined(_WIN64)
 out[30]=(U)(ret>>32);
#endif
 out[31]=seenH==h;out[32]=seenW==a;out[33]=seenL==b;out[34]=private_calls;
 U pos=21+seed[k+6]%15,finalpos=69+seed[k+7]%18;
 out[35]=(U)send(h,0x402,pos,0);out[36]=(U)send(h,0x408,0,0);
 out[37]=forward_set;out[38]=forward_get;
#if defined(_WIN64)
 out[39]=update(h);
#endif
 Sleep(4250);
 out[40]=set(h,-4,prior)==(H)on_message;
 out[41]=get(h,-4)==prior;out[42]=(U)send(h,0x8029,a,b);out[43]=private_calls;
 out[44]=(U)send(h,0x402,finalpos,0);out[45]=(U)send(h,0x408,0,0);
 out[46]=forward_set;out[47]=forward_get;
#if defined(_WIN64)
 out[48]=update(h);
#endif
 Sleep(4300);
 out[49]=set(h,-21,0)==value;out[50]=destroy(h);
 SetLastError(0);out[51]=!!get(h,-21);out[52]=GetLastError();
 SetLastError(0);out[53]=!!set(h,-21,value);out[54]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
