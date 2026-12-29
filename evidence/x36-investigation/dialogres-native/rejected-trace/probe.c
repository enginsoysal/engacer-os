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

typedef struct {H window;U id;H wp,lp;U time;int x,y;} Message;
_Static_assert(sizeof(Message)==(sizeof(H)==4?28:48),"message");
typedef H (__stdcall *Dispatch)(const Message*);
typedef int (__stdcall *Get)(Message*,H,U,U);
typedef W (__stdcall *Register)(Class*);
typedef U (__stdcall *Remove)(const W*,H);
typedef H (__stdcall *Sys)(H,int);
typedef U (__stdcall *Append)(H,U,H,const W*);
typedef int (__stdcall *Count)(H);
typedef U (__stdcall *Id)(H,int);
typedef U (__stdcall *Enable)(H,U,U);
typedef U (__stdcall *Track)(H,U,int,int,int,H,const void*);
typedef U (__stdcall *Rect)(H,U*);
static U out[160];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc,query;
static W title[]=L"LocalClass000";
static volatile H first,second,closed,commanded;
static volatile U commands,closemsg,destroyed,ncd,cmd,last[4],count;
static Send def;
typedef U (__stdcall *Title)(H,const W*);
typedef U (__stdcall *Post)(H,U,H,H);
static Title replace_title;
static volatile U accessed,changed;

__declspec(dllexport) __attribute__((noinline)) H __stdcall on_message(H h,U msg,H w,H l){
 if(msg==129)return 1;
 if(msg==1)return 0;
 if(h==first){
   if(msg==0x8047){
      ++accessed;
      Sleep(3000);
      changed=replace_title(second,L"Second updated");
      return 1;
   }
   if(msg==0x112){commands++;commanded=h;cmd=(U)w;}
   if(msg==16){closemsg++;closed=h;}
   if(msg==2)destroyed++;
   if(msg==130)ncd++;
 }
 if(h==second&&msg==0x112&&count<4)last[count++]=(U)w;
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

 Register reg=(Register)GetProcAddress(user,"RegisterClassW");
 Remove remove=(Remove)GetProcAddress(user,"UnregisterClassW");
 Sys sys=(Sys)GetProcAddress(user,"GetSystemMenu");
 Window ismenu=(Window)GetProcAddress(user,"IsMenu");
 Window iswindow=(Window)GetProcAddress(user,"IsWindow");
 Window visible=(Window)GetProcAddress(user,"IsWindowVisible");
 Count size=(Count)GetProcAddress(user,"GetMenuItemCount");
 Id item=(Id)GetProcAddress(user,"GetMenuItemID");
 Id style=(Id)GetProcAddress(user,"GetWindowLongW");
 Append append=(Append)GetProcAddress(user,"AppendMenuW");
 Enable enable=(Enable)GetProcAddress(user,"EnableMenuItem");
 Track track=(Track)GetProcAddress(user,"TrackPopupMenu");
 Get get=(Get)GetProcAddress(user,"GetMessageW");
 Dispatch dispatch=(Dispatch)GetProcAddress(user,"DispatchMessageW");
 Rect outer=(Rect)GetProcAddress(user,"GetWindowRect");
 def=(Send)GetProcAddress(user,"DefWindowProcW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!send;
 out[10]=!!reg;out[11]=!!remove;out[12]=!!sys;out[13]=!!ismenu;out[14]=!!iswindow;out[15]=!!def;
 out[16]=!!visible;out[17]=!!size;out[18]=!!item;out[19]=!!style;out[20]=!!append;out[21]=!!enable;out[22]=!!track;
 out[23]=!!get;out[24]=!!dispatch;out[25]=!!outer;
 for(U i=5;i<=25;i++)if(!out[i])goto report;
 InitCommonControls();out[26]=init(good);
 U k=fresh*8;for(U i=0;i<3;i++)title[10+i]='0'+seed[k+i]%10;
 wc.name=title;wc.style=3;wc.proc=(H)on_message;
 W atom=reg(&wc);out[27]=atom!=0;if(!atom)goto report;
 out[28]=info(0,title,&query);out[29]=query.proc==(H)on_message;
 H a=first=create(0,title,L"One",0x10cf0000,142,107,412,286,0,0,0,0);
 H b=second=create(0,(const W*)(H)atom,L"Two",0x10cf0000,587,107,412,286,0,0,0,0);
 out[30]=!!a;out[31]=!!b;out[32]=a!=b;
 if(!a||!b)goto report;
 H alpha=sys(a,0),beta=sys(b,0);
 out[33]=ismenu(alpha);out[34]=ismenu(beta);out[35]=alpha!=beta;
 out[36]=alpha==sys(a,0);out[37]=size(alpha);out[38]=size(beta);
 for(U i=0;i<7;i++)out[39+i]=item(alpha,i);
 out[46]=enable(alpha,0xf060,1);out[47]=enable(beta,0xf060,0);out[48]=enable(alpha,0xf060,0);
 U ident=0x451+seed[k+5];
 out[49]=append(alpha,0,ident,L"Own command");out[50]=size(alpha);out[51]=item(alpha,7);out[52]=size(beta);
 out[53]=!!sys(a,1);out[54]=ismenu(alpha);
 H menu=sys(a,0);out[55]=ismenu(menu);out[56]=menu!=alpha&&menu!=beta;out[57]=size(menu);out[58]=item(menu,6);
 out[59]=beta==sys(b,0);
 static const U action[]={0xf030,0xf120,0xf020,0xf120};
 for(U i=0;i<4;i++){
    U *r=out+60+i*9;
    r[0]=(U)send(b,0x112,action[i],0);
    r[1]=visible(b);r[2]=style(b,-16);r[3]=outer(b,r+4);r[8]=last[i];
    Sleep(2800);
 }
 out[96]=count;
 Post post=(Post)GetProcAddress(user,"PostMessageW");
 replace_title=(Title)GetProcAddress(user,"SetWindowTextW");
 if(!post||!replace_title)goto report;
 out[119]=post(a,0x8047,0,0);
 out[97]=track(menu,0,165,167,0,a,0);
 if(!out[97])goto report;
 Message m;
 out[98]=(U)get(&m,a,0x112,0x112);
 if(out[98]!=1)goto report;
 out[99]=m.window==a;out[100]=m.id;out[101]=(U)m.wp;
 out[102]=(U)dispatch(&m);
 out[120]=accessed;out[121]=changed;out[103]=commands;out[104]=commanded==a;out[105]=cmd;out[106]=closemsg;out[107]=closed==a;
 out[108]=destroyed;out[109]=ncd;
 out[110]=iswindow(a);out[111]=ismenu(menu);out[112]=iswindow(b);out[113]=ismenu(beta);
 out[114]=destroy(b);out[115]=ismenu(beta);out[116]=remove(title,0);
 SetLastError(0);out[117]=!!sys(a,0);out[118]=GetLastError();
 Sleep(2800);
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
