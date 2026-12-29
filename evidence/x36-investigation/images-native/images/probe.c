/* Independent image-list lifecycle and drawing, no CRT. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define PROGRESS L"msctls_progress32"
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
typedef U (__stdcall *Bool)(H);
typedef H (__stdcall *Send)(H,U,H,H);
typedef H (__stdcall *Get)(H);
typedef U (__stdcall *Release)(H,H);
typedef H (__stdcall *Bitmap)(int,int,U,U,const void*);
typedef H (__stdcall *List)(int,int,U,int,int);
typedef U (__stdcall *Add)(H,H,U);
typedef U (__stdcall *Size)(H,U*,U*);
typedef U (__stdcall *Draw)(H,int,H,int,int,U);
static U out[80];static U *volatile anchor=out;static B seed[128];
static Class wc;
static U strip[16][32];
static U good[]={8,32};
void entry(void){
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H controls=LoadLibraryA("COMCTL32.dll"),user=LoadLibraryA("USER32.dll"),gdi=LoadLibraryA("GDI32.dll");
 Init init=(Init)GetProcAddress(controls,"InitCommonControlsEx");
 Info info=(Info)GetProcAddress(user,"GetClassInfoW");
 Create create=(Create)GetProcAddress(user,"CreateWindowExW");
 Send send=(Send)GetProcAddress(user,"SendMessageW");
 Bool destroy=(Bool)GetProcAddress(user,"DestroyWindow");
 Get get=(Get)GetProcAddress(user,"GetDC");
 Release release=(Release)GetProcAddress(user,"ReleaseDC");
 Bitmap bitmap=(Bitmap)GetProcAddress(gdi,"CreateBitmap");
 Bool del=(Bool)GetProcAddress(gdi,"DeleteObject");
 List list=(List)GetProcAddress(controls,"ImageList_Create");
 Bool drop=(Bool)GetProcAddress(controls,"ImageList_Destroy");
 Bool count=(Bool)GetProcAddress(controls,"ImageList_GetImageCount");
 Size size=(Size)GetProcAddress(controls,"ImageList_GetIconSize");
 Add add=(Add)GetProcAddress(controls,"ImageList_AddMasked");
 Draw draw=(Draw)GetProcAddress(controls,"ImageList_Draw");
#if defined(_WIN64)
 Bool update=(Bool)GetProcAddress(user,"UpdateWindow");
 if(!update)ExitProcess(85);
#endif
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(controls,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!send;out[9]=!!destroy;
 out[10]=!!get;out[11]=!!release;out[12]=!!bitmap;out[13]=!!del;out[14]=!!list;
 out[15]=!!drop;out[16]=!!count;out[17]=!!size;out[18]=!!add;out[19]=!!draw;
 for(U i=5;i<20;i++)if(!out[i])goto report;
 InitCommonControls();out[20]=init(good);out[21]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Independent images",0x10000000,140,150,400,280,0,0,0,0);
 out[22]=!!h;if(!h){out[23]=GetLastError();goto report;}
 out[24]=(U)send(h,0x402,50,0);out[25]=(U)send(h,0x408,0,0);
#if defined(_WIN64)
 out[26]=update(h);
#endif
 Sleep(4200);
 SetLastError(0);out[27]=!!list(0,16,0x21,1,1);out[28]=GetLastError();
 SetLastError(0);out[29]=!!bitmap(32,16,1,24,strip);out[30]=GetLastError();
 for(U y=0;y<16;y++)for(U x=0;x<32;x++){
  U k=x/16,t=x%16;
  U s=seed[(y*7+t*3+k*23+fresh*43)%128];
  U rgb=((24+t*5+k*114)<<16)|((50+y*6+fresh*48)<<8)|(32+s%184);
  strip[y][x]=((t+3*y+2*k)%5==0)?0xd31b29:rgb;
 }
 H b=bitmap(32,16,1,32,strip);out[31]=!!b;
 for(U y=0;y<16;y++)for(U x=0;x<32;x++)strip[y][x]=0x123456;
 H l=list(16,16,0x21,1,1);out[32]=!!l;if(!l||!b)goto report;
 out[33]=count(l);out[34]=size(l,out+35,out+36);
 out[37]=add(l,b,0x291bd3);out[38]=count(l);
 out[39]=del(b);SetLastError(0);out[40]=del(b);out[41]=GetLastError();
 H dc=get(h);out[42]=!!dc;
 SetLastError(0);out[43]=draw(l,2,dc,130,80,1);out[44]=GetLastError();
 out[45]=draw(l,fresh,dc,36,60,1);out[46]=draw(l,1-fresh,dc,255,96,1);
 out[47]=release(h,dc);SetLastError(0);out[48]=release(h,dc);out[49]=GetLastError();
 out[50]=count(l);out[51]=drop(l);
 SetLastError(0);out[52]=drop(l);out[53]=GetLastError();
 SetLastError(0);out[54]=count(l);out[55]=GetLastError();
 SetLastError(0);out[56]=size(l,out+57,out+58);out[59]=GetLastError();
 Sleep(5500);
 out[60]=destroy(h);SetLastError(0);out[61]=destroy(h);out[62]=GetLastError();
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
