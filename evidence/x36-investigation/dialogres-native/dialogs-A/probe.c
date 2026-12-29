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

typedef H (__stdcall *Dialog)(H,H,H,H,H);
typedef U (__stdcall *End)(H,H);
typedef U (__stdcall *GetText)(H,int,W*,int);
typedef U (__stdcall *SetText)(H,int,const W*);
typedef H (__stdcall *Item)(H,int);
static U out[160];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static volatile H owner,seen;
static volatile U step;
static End end;static GetText get;static SetText set;static Item child;static Window enabled;
static W text[]=L"Value A000";
static H parameter;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 U *r=out+40+step*28;
 if(msg==0x110){
   W buf[32];seen=h;
   r[0]++;r[1]=l==parameter;r[2]=enabled(owner);
   r[3]=get(h,103,buf,32);r[4]=buf[0]=='S'&&buf[1]=='e'&&buf[2]=='e'&&buf[3]=='d'&&!buf[4];
   r[5]=!!child(h,1);r[6]=!!child(h,2);
   r[7]=get(h,1,buf,32);r[8]=buf[0]=='O'&&buf[1]=='K';
   r[9]=get(h,2,buf,32);r[10]=buf[0]=='C'&&buf[5]=='l';
   r[11]=set(h,103,text);r[12]=get(h,103,buf,32);
   r[13]=1;for(U i=0;i<11;i++)if(text[i]!=buf[i])r[13]=0;
   return 1;
 }
 if(msg==0x111&&(w==1||w==2)){
   r[14]++;r[15]=(U)w;r[16]=enabled(owner);
   r[17]=end(h,(parameter^(H)0x7281903fe4310000ULL)+w);
   return 1;
 }
 return 0;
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

 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Dialog modeless=(Dialog)GetProcAddress(user,"CreateDialogParamW");
 Dialog modal=(Dialog)GetProcAddress(user,"DialogBoxParamW");
 Window iswindow=(Window)GetProcAddress(user,"IsWindow");
 Window visible=(Window)GetProcAddress(user,"IsWindowVisible");
 enabled=(Window)GetProcAddress(user,"IsWindowEnabled");
 end=(End)GetProcAddress(user,"EndDialog");
 get=(GetText)GetProcAddress(user,"GetDlgItemTextW");
 set=(SetText)GetProcAddress(user,"SetDlgItemTextW");
 child=(Item)GetProcAddress(user,"GetDlgItem");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;
 out[9]=!!modeless;out[10]=!!modal;out[11]=!!iswindow;out[12]=!!visible;out[13]=!!enabled;
 out[14]=!!end;out[15]=!!get;out[16]=!!set;out[17]=!!child;
 for(U i=5;i<=17;i++)if(!out[i])goto report;
 InitCommonControls();out[18]=init(good);out[19]=info(0,PROGRESS,&wc);
 owner=create(0,PROGRESS,L"Resource owner",0x10000000,102,97,674,427,0,0,0,0);
 out[20]=!!owner;if(!owner)goto report;
 out[21]=enabled(owner);
 SetLastError(0);out[22]=!!modeless(0,713,owner,(H)on_message,0);out[23]=GetLastError();
 SetLastError(0);out[24]=modal(0,713,owner,(H)on_message,0)==(H)-1;out[25]=GetLastError();
 for(step=0;step<3;step++){
   U *r=out+40+step*28;U k=fresh*18+step*5;
   seen=0;parameter=(H)0x529acce9673f6400ULL|seed[k];
   text[6]='A'+step;for(U i=0;i<3;i++)text[7+i]='0'+seed[k+1+i]%10;
   if(!step){
     H h=modeless(0,217,owner,(H)on_message,parameter);
     r[18]=!!h;r[19]=seen==h;r[20]=visible(h);r[21]=enabled(owner);
     Sleep(4200);r[22]=destroy(h);
   }else{
     H result=modal(0,217,owner,(H)on_message,parameter);
     r[18]=(U)result;r[19]=(U)(((unsigned long long)result)>>32);
   }
   r[23]=!!seen;r[24]=iswindow(seen);r[25]=enabled(owner);
   SetLastError(0);r[26]=end(seen,53);r[27]=GetLastError();
   Sleep(2200);
 }
 out[26]=destroy(owner);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
