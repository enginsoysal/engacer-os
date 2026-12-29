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

typedef H (__stdcall *Alloc)(U,H);
typedef H (__stdcall *Unary)(H);
typedef B *(__stdcall *Lock)(H);
typedef H (__stdcall *Read)(U);
typedef H (__stdcall *Write)(U,H);
typedef U (__stdcall *Query)(U);
typedef U (__stdcall *NoArg)(void);
typedef H (__stdcall *Who)(void);
static U out[192];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W text[]=L"QA-A-0000-\u00e9\u6587\U0001f642";
static Read fetch;static Lock lock;static Window unlock;static Unary size;
static H read_text(U i,U fmt,U start){
 H h=fetch(fmt);out[i]=!!h;if(!h)return 0;
 B *mem=lock(h);out[i+1]=!!mem;
 if(!mem)return h;
 U n=fmt==13?sizeof(text):20;out[i+2]=size(h)>=n;
 if(out[i+2])for(U j=0;j<n;j++)((B*)(out+start))[j]=mem[j];
 SetLastError(999);out[i+3]=unlock(h);out[i+4]=GetLastError();return h;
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

 H kernel=LoadLibraryA("KERNEL32.dll");
 Window destroy=(Window)GetProcAddress(user,"DestroyWindow");
 Alloc alloc=(Alloc)GetProcAddress(kernel,"GlobalAlloc");
 Unary release=(Unary)GetProcAddress(kernel,"GlobalFree");
 lock=(Lock)GetProcAddress(kernel,"GlobalLock");
 unlock=(Window)GetProcAddress(kernel,"GlobalUnlock");
 size=(Unary)GetProcAddress(kernel,"GlobalSize");
 Window open=(Window)GetProcAddress(user,"OpenClipboard");
 NoArg close=(NoArg)GetProcAddress(user,"CloseClipboard"),empty=(NoArg)GetProcAddress(user,"EmptyClipboard");
 Write store=(Write)GetProcAddress(user,"SetClipboardData");
 fetch=(Read)GetProcAddress(user,"GetClipboardData");
 Query available=(Query)GetProcAddress(user,"IsClipboardFormatAvailable"),enumerate=(Query)GetProcAddress(user,"EnumClipboardFormats");
 NoArg count=(NoArg)GetProcAddress(user,"CountClipboardFormats"),sequence=(NoArg)GetProcAddress(user,"GetClipboardSequenceNumber");
 Who owner=(Who)GetProcAddress(user,"GetClipboardOwner"),opener=(Who)GetProcAddress(user,"GetOpenClipboardWindow");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;
 out[9]=!!alloc;out[10]=!!release;out[11]=!!lock;out[12]=!!unlock;out[13]=!!size;
 out[14]=!!open;out[15]=!!close;out[16]=!!empty;out[17]=!!store;out[18]=!!fetch;
 out[19]=!!available;out[20]=!!enumerate;out[21]=!!count;out[22]=!!sequence;
 out[23]=!!owner;out[24]=!!opener;
 for(U i=5;i<=24;i++)if(!out[i])goto report;
 InitCommonControls();out[25]=init(good);out[26]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Clipboard",0x10000000,151,108,398,248,0,0,0,0);
 out[27]=!!h;if(!h)goto report;
 SetLastError(0);out[28]=!!fetch(13);out[29]=GetLastError();
 SetLastError(0);out[30]=empty();out[31]=GetLastError();
 out[32]=open(h);out[33]=opener()==h;out[34]=sequence();
 if(fresh){
   out[35]=count();out[36]=available(13);
   read_text(37,13,128);read_text(42,1,136);read_text(47,7,144);
 }
 out[52]=empty();out[53]=owner()==h;out[54]=count();out[55]=available(13);
 SetLastError(0);out[56]=!!fetch(13);out[57]=GetLastError();out[58]=sequence();
 if(fresh)text[3]='B';
 for(U i=0;i<4;i++)text[5+i]='0'+seed[4*fresh+i]%10;
 H b=alloc(0x42,sizeof(text));out[59]=!!b;
 W *m=(W*)lock(b);out[60]=!!m;if(!m)goto report;
 for(U i=0;i<sizeof(text)/2;i++)m[i]=text[i];
 out[61]=unlock(b);out[62]=store(13,b)==b;out[63]=sequence();
 out[64]=count();out[65]=available(13);out[66]=available(1);out[67]=available(7);out[68]=available(2);
 out[69]=enumerate(0);out[70]=enumerate(out[69]);out[71]=enumerate(out[70]);
 SetLastError(123);out[72]=enumerate(out[71]);out[73]=GetLastError();
 out[74]=owner()==h;out[75]=opener()==h;
 SetLastError(0);out[76]=release(b)==b;out[77]=GetLastError();
 out[78]=!!lock(b);SetLastError(0);out[79]=close();out[80]=GetLastError();out[81]=opener()==h;
 SetLastError(144);out[82]=unlock(b);out[83]=GetLastError();out[84]=close();
 out[85]=!opener();out[86]=owner()==h;out[87]=count();
 SetLastError(0);out[88]=!!lock(b);out[89]=GetLastError();
 out[90]=open(h);out[91]=sequence();
 H saved=read_text(92,13,152);read_text(97,1,160);read_text(102,7,168);
 out[107]=close();
 SetLastError(0);out[108]=!!lock(saved);out[109]=GetLastError();
 SetLastError(0);out[110]=close();out[111]=GetLastError();
 out[112]=destroy(h);out[113]=!owner();out[114]=!opener();
 SetLastError(0);out[115]=open(h);out[116]=GetLastError();out[117]=sequence();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
