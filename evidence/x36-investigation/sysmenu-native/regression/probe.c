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

typedef H (__stdcall *Loader)(H,H);
typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef U (__stdcall *Getter)(H,int);
typedef U (__stdcall *Setter)(H,int,int);
static U out[96];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc,query;
static W title[]=L"LocalClass000";
static volatile H hwnd[2],seen[2];
static volatile U calls[2],ncc[2],created[2],destroyed[2],ncd[2],faults;
static Send def;
__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==129){
   U i=!!hwnd[0];
   if(hwnd[i]||!h)faults++;
   hwnd[i]=h;ncc[i]++;return 1;
 }
 U i=(h==hwnd[0]?0:1);
 switch(msg){
 case 1:if(!ncc[i]||h!=hwnd[i])faults++;created[i]++;return 0;
 case 2:if(!created[i]||h!=hwnd[i])faults++;destroyed[i]++;return 0;
 case 130:if(!destroyed[i]||h!=hwnd[i])faults++;ncd[i]++;return 0;
 case 0x8035:
   if(!created[i]||destroyed[i])faults++;
   calls[i]++;seen[i]=h;
   return (w^(l+(H)0xac32983d903a0000ULL))+(H)seed[29]+i;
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
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");

 Loader load=(Loader)GetProcAddress(user,"LoadCursorW");
 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 Getter get=(Getter)GetProcAddress(user,"GetClassLongW");
 Setter set=(Setter)GetProcAddress(user,"SetClassLongW");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!send;
 out[10]=!!reg;out[11]=!!remove;out[12]=!!get;out[13]=!!set;out[14]=!!load;out[15]=!!def;
 for(U i=5;i<=15;i++)if(!out[i])goto report;
 InitCommonControls();out[16]=init(good);
 U k=fresh*8;for(U i=0;i<3;i++)title[10+i]='0'+seed[k+i]%10;
 H arrow=load(0,32512),text=load(0,32513);
 out[17]=!!arrow;out[18]=!!text;out[19]=text!=arrow;
 wc.name=title;wc.style=3;wc.proc=(H)on_message;wc.cursor=arrow;
 W atom=reg(&wc);out[20]=atom!=0;if(!atom)goto report;
 SetLastError(0);out[21]=!!reg(&wc);out[22]=GetLastError();
 out[23]=info(0,title,&query);out[24]=query.proc==(H)on_message;out[25]=query.style;out[26]=query.cursor==arrow;
 out[27]=info(0,(const W*)(H)atom,&query);out[28]=query.proc==(H)on_message;
 H a=create(0,title,L"One",0x10000000,142,107,412,254,0,0,0,0);
 H b=create(0,(const W*)(H)atom,L"Two",0x10000000,587,107,412,254,0,0,0,0);
 out[29]=!!a;out[30]=!!b;out[31]=a!=b;out[32]=a==hwnd[0];out[33]=b==hwnd[1];
 if(!a||!b)goto report;
 out[34]=get(a,-12)==arrow;out[35]=get(b,-12)==arrow;
 out[36]=set(a,-12,(int)text)==arrow;
 out[37]=info(0,title,&query);out[38]=query.cursor==text;
 out[39]=get(b,-12)==text;out[40]=get(a,-12)==text;
 SetLastError(0);out[41]=remove(title,0);out[42]=GetLastError();
 for(U i=0;i<2;i++){
   H left=(H)0x78ed421ae510c100ULL|seed[k+3+i];
   H right=(H)0x9056cd0b63122000ULL|seed[k+5+i];
   H r=send(i?b:a,0x8035,left,right);
   out[43+i*2]=(U)r;out[44+i*2]=(U)(((unsigned long long)r)>>32);
   out[47+i]=seen[i]==(i?b:a);
 }
 W buf[5];
 out[80]=(U)send(a,13,5,(H)buf);
 out[81]=buf[0]=='O'&&buf[1]=='n'&&buf[2]=='e'&&!buf[3];
 out[49]=destroy(a);
 SetLastError(0);out[50]=remove((const W*)(H)atom,0);out[51]=GetLastError();
 out[52]=get(b,-12)==text;out[53]=set(b,-12,(int)arrow)==text;
 out[54]=info(0,(const W*)(H)atom,&query);out[55]=query.cursor==arrow;
 out[56]=destroy(b);out[57]=remove((const W*)(H)atom,0);
 SetLastError(0);out[58]=info(0,title,&query);out[59]=GetLastError();
 SetLastError(0);out[60]=remove(title,0);out[61]=GetLastError();
 W next=reg(&wc);out[62]=!!next;out[63]=next!=atom;
 SetLastError(0);out[64]=info(0,(const W*)(H)atom,&query);out[65]=GetLastError();
 out[66]=info(0,(const W*)(H)next,&query);out[67]=query.cursor==arrow;
 out[68]=remove(title,0);
 for(U i=0;i<2;i++){
   out[69+i*5]=ncc[i];out[70+i*5]=created[i];out[71+i*5]=calls[i];out[72+i*5]=destroyed[i];out[73+i*5]=ncd[i];
 }
 out[79]=faults;
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
