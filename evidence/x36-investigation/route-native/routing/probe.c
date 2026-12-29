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

API U GetCurrentThreadId(void);
typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef H (__stdcall *Find)(H,H,const W*,const W*);
typedef H (__stdcall *Route)(H,U,H,H,U,U,H*);
typedef U (__stdcall *Label)(H,const W*);
static U out[96];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc,query;
static W title[]=L"Route 000",fold[]=L"rOUTe 000",updated[]=L"River 000",search[]=L"rIVER 000";
static volatile U calls,thread,wrong;
static volatile H target;
static Send def;static Window destroy;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==129)return 1;
 if(msg==1)return 0;
 if(msg>=0x8110 && msg<=0x8112){
    U k=64+calls*7;
    if(h!=target||GetCurrentThreadId()!=thread||calls>=3){wrong++;return 0;}
    out[k]=msg;out[k+1]=(U)w;out[k+2]=(U)((unsigned long long)w>>32);
    out[k+3]=(U)l;out[k+4]=(U)((unsigned long long)l>>32);
    calls++;
    if(msg==0x8112)out[k+5]=destroy(h);
    return msg==0x8111?0:(w*3)^l;
 }
 return def(h,msg,w,l);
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

 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Window alive=(Window)GetProcAddress(user,"IsWindow");
 Label change=(Label)GetProcAddress(user,"SetWindowTextW");
 Find find=(Find)GetProcAddress(user,"FindWindowExW");
 Route route=(Route)GetProcAddress(user,"SendMessageTimeoutW");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!reg;out[10]=!!remove;
 out[11]=!!alive;out[12]=!!change;out[13]=!!find;out[14]=!!route;out[15]=!!def;
 for(U i=5;i<=15;i++)if(!out[i])goto report;
 InitCommonControls();out[16]=init(good);
 U k=fresh*12;for(U i=0;i<3;i++){title[6+i]=fold[6+i]='0'+seed[k+i]%10;updated[6+i]=search[6+i]='0'+seed[k+3+i]%10;}
 wc.name=title;wc.style=3;wc.proc=(H)on_message;
 W atom=reg(&wc);out[17]=atom!=0;if(!atom)goto report;
 out[18]=info(0,title,&query);out[19]=query.proc==(H)on_message;
 H a=create(0,title,L"Bridge",0x10cf0000,142,107,412,286,0,0,0,0);
 out[20]=!!a;if(!a)goto report;
 thread=GetCurrentThreadId();out[21]=!!thread;
 H b=create(0,title,L"First",0x50000000,4,8,145,116,a,7,0,0);
 H c=create(0,title,L"Second",0x50000000,165,8,145,116,a,8,0,0);
 H d=create(0,title,L"Leaf",0x50000000,5,8,75,40,b,9,0,0);
 out[22]=!!b;out[23]=!!c;out[24]=!!d;
 if(!b||!c||!d)goto report;
 H first=find(a,0,fold,0),second=find(a,first,(const W*)(H)atom,0);
 out[25]=first==b||first==c;out[26]=second!=first&&(second==b||second==c);
 out[27]=!find(a,second,0,0);out[28]=find(a,0,fold,L"fIRSt")==b;out[29]=find(a,0,0,L"seCond")==c;
 out[30]=!find(a,0,fold,L"LEAF");out[31]=find(b,0,fold,L"LEAF")==d;
 out[32]=!find(a,0,UNKNOWN,0);out[33]=change(c,updated);out[34]=!find(a,0,0,L"Second");out[35]=find(a,0,fold,search)==c;
 SetLastError(0);out[36]=!!find(a,d,0,0);out[37]=GetLastError();
 target=b;
 H wp=(H)0xfadcbafef1133400ULL|seed[k+6],lp=(H)0x4123444479665300ULL|seed[k+7],r;
 for(U i=0;i<2;i++){
   r=(H)-1;
   out[38+i*3]=!!route(b,0x8110+i,wp+i,lp-i,i?0:2,40,&r);
   out[39+i*3]=(U)r;out[40+i*3]=(U)((unsigned long long)r>>32);
 }
 SetLastError(0);out[44]=!!route(b,0x8110,wp,lp,0x40000000,100,&r);out[45]=GetLastError();
 SetLastError(0);out[46]=!!route(65535,0x8110,wp,lp,0,100,&r);out[47]=GetLastError();
 target=c;
 SetLastError(0);out[48]=!!route(c,0x8112,lp,wp,32,100,&r);out[49]=GetLastError();
 out[50]=alive(c);
 SetLastError(0);out[51]=!!route(c,0x8110,lp,wp,0,100,&r);out[52]=GetLastError();
 out[53]=calls;out[54]=wrong;out[55]=!find(a,0,0,search);
 out[56]=destroy(a);out[57]=alive(b);out[58]=alive(d);
 SetLastError(0);out[59]=!!find(a,0,0,0);out[60]=GetLastError();
 out[61]=remove(title,0);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
