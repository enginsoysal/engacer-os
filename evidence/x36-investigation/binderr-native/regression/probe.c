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
typedef H (__stdcall *FromPtr)(const void*);

typedef W *(__stdcall *Wide)(W*,const W*,int);
static U out[644];static U *volatile anchor=out;static B seed[128];
static H a[300];static U len[300];
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);

 InitCommonControls();
 H kernel=LoadLibraryA("KERNEL32.dll");
 Alloc alloc=(Alloc)GetProcAddress(kernel,"GlobalAlloc");
 Unary release=(Unary)GetProcAddress(kernel,"GlobalFree");
 Lock lock=(Lock)GetProcAddress(kernel,"GlobalLock");
 Window unlock=(Window)GetProcAddress(kernel,"GlobalUnlock");
 Unary size=(Unary)GetProcAddress(kernel,"GlobalSize");
 Window flags=(Window)GetProcAddress(kernel,"GlobalFlags");
 FromPtr handle=(FromPtr)GetProcAddress(kernel,"GlobalHandle");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(kernel,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!alloc;out[6]=!!release;out[7]=!!lock;out[8]=!!unlock;out[9]=!!size;out[10]=!!flags;out[11]=!!handle;

 Wide cp=(Wide)GetProcAddress(kernel,"lstrcpynW");out[12]=!!cp;
 for(U i=5;i<=12;i++)if(!out[i])goto report;
 W b[8];out[13]=cp(b,L"ABC",8)==b&&b[0]==65&&b[1]==66&&b[2]==67&&!b[3];
 for(U j=0;j<2;j++){
    U *v=out+16+j*8,base=40+j*300;
    for(U i=0;i<300;i++){
       len[i]=8+(seed[(i+fresh+j)%128]&63);
       H old=a[i];
       a[i]=alloc((i&1)?0x42:0x40,len[i]);
       if(!a[i]){v[1]=GetLastError();break;}
       v[0]++;
       if(j&&(i&1)&&a[i]==old)v[2]++;
       B *p=lock(a[i]);
       if(!p){v[3]++;continue;}
       if(handle(p)!=a[i])v[4]++;if(size(a[i])<len[i])out[37]++;if(size(a[i])>len[i])out[38+j]++;
       for(U z=0;z<len[i];z++){
          if(p[z])v[5]++;
          p[z]=(B)(seed[(i+z)%128]^((z+17)*i+j*61+fresh+(z==1?(i>>8):0)));
       }
       if(i&1){SetLastError(718);if(unlock(a[i])||GetLastError())v[6]++;}
    }
    for(U i=v[0];i>0;i--){
       U k=i-1;B*p=lock(a[k]);U x=2166136261u;
       if(p){for(U z=0;z<len[k];z++)x=(x^p[z])*16777619u;out[base+k]=x;}
       if(k&1)unlock(a[k]);
       if(release(a[k]))v[7]++;
       if(k&1){SetLastError(0);if(lock(a[k])||GetLastError()!=6)out[32]++;}
    }
    if(v[0]!=300)goto report;
 }
 SetLastError(0);out[33]=!!cp((W*)4,L"Data",8);out[34]=GetLastError();
 SetLastError(0);out[35]=!!cp(b,(W*)4,8);out[36]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
