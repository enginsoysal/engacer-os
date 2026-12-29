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

typedef U (__stdcall *GetText)(H,int,W*,int);
typedef U (__stdcall *SetText)(H,int,const W*);
typedef H (__stdcall *GetItem)(H,int);
typedef U (__stdcall *Check)(H,int,U);
typedef U (__stdcall *Checked)(H,int);
typedef H (__stdcall *DlgSend)(H,int,U,H,H);
static U out[112];static U *volatile anchor=out;static B seed[128];
static U good[]={8,32};static Class wc;
static W text[]=L"Orange \u00e9 000";
static W temp[48];
static U same(const W *s){
 for(U i=0;i<48;i++){if(s[i]!=temp[i])return 0;if(!s[i])return 1;}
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
 Window exists=(Window)GetProcAddress(user,"IsWindow");
 GetText get=(GetText)GetProcAddress(user,"GetDlgItemTextW");
 SetText set=(SetText)GetProcAddress(user,"SetDlgItemTextW");
 GetItem item=(GetItem)GetProcAddress(user,"GetDlgItem");
 Check check=(Check)GetProcAddress(user,"CheckDlgButton");
 Checked checked=(Checked)GetProcAddress(user,"IsDlgButtonChecked");
 DlgSend send=(DlgSend)GetProcAddress(user,"SendDlgItemMessageW");
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(user,"DefinitelyAbsentQA")==0;out[4]=GetLastError();
 out[5]=!!init;out[6]=!!info;out[7]=!!create;out[8]=!!destroy;out[9]=!!exists;
 out[10]=!!get;out[11]=!!set;out[12]=!!item;out[13]=!!check;out[14]=!!checked;out[15]=!!send;
 for(U i=5;i<=15;i++)if(!out[i])goto report;
 InitCommonControls();out[16]=init(good);out[17]=info(0,PROGRESS,&wc);
 H h=create(0,PROGRESS,L"Group one",0x10000000,141,95,400,280,0,0,0,0);
 H other=create(0,PROGRESS,L"Group two",0,585,320,400,280,0,0,0,0);
 out[18]=!!h;out[19]=!!other;out[20]=h!=other;if(!h||!other)goto report;
 U id=175+seed[6+fresh],bid=510+seed[8+fresh];
 for(U j=0;j<3;j++)text[9+j]='0'+seed[3*fresh+j]%10;
 H title=create(0,L"STATIC",L"Lime",0x50000000,24,35,300,36,h,id,0,0);
 H button=create(0,L"BUTTON",L"My option",0x50000003,24,108,240,40,h,bid,0,0);
 H title2=create(0,L"STATIC",L"Private",0x50000000,24,35,300,36,other,id,0,0);
 H button2=create(0,L"BUTTON",L"Second option",0x50000003,24,108,240,40,other,bid,0,0);
 out[21]=!!title;out[22]=!!button;out[23]=!!title2;out[24]=!!button2;
 out[25]=title!=title2&&button!=button2;
 out[26]=item(h,id)==title;out[27]=item(h,bid)==button;
 out[28]=item(other,id)==title2;out[29]=item(other,bid)==button2;
 out[30]=get(h,id,temp,48);out[31]=same(L"Lime");
 out[32]=get(other,id,temp,48);out[33]=same(L"Private");
 out[34]=checked(h,bid);out[35]=(U)send(h,bid,0xf0,0,0);
 SetLastError(0);out[36]=!!item(h,900);out[37]=GetLastError();
 SetLastError(0);out[38]=set(h,900,L"Wrong");out[39]=GetLastError();
 SetLastError(0);out[40]=check(h,bid,3);out[41]=GetLastError();out[42]=checked(h,bid);
 Sleep(4100);
 out[43]=set(h,id,text);out[44]=get(h,id,(W*)(out+80),32);
 temp[6]=0xc751;out[45]=get(h,id,temp,6);out[46]=same(L"Orang");out[47]=temp[6];
 out[48]=get(other,id,temp,48);out[49]=same(L"Private");
 Sleep(4100);
 out[50]=check(h,bid,1);out[51]=checked(h,bid);out[52]=(U)send(h,bid,0xf0,0,0);
 out[53]=checked(other,bid);
 Sleep(4100);
 out[54]=(U)send(h,bid,0xf1,0,0);out[55]=checked(h,bid);out[56]=(U)send(h,bid,0xf0,0,0);
 Sleep(4100);
 out[57]=exists(title);out[58]=exists(button);out[59]=destroy(h);
 out[60]=exists(title);out[61]=exists(button);
 SetLastError(0);out[62]=!!item(h,id);out[63]=GetLastError();
 SetLastError(0);out[64]=check(h,bid,1);out[65]=GetLastError();
 SetLastError(0);out[66]=get(h,id,temp,48);out[67]=GetLastError();
 out[68]=exists(title2);out[69]=exists(button2);out[70]=get(other,id,temp,48);out[71]=same(L"Private");
 out[72]=checked(other,bid);out[73]=destroy(other);
 out[74]=exists(title2);out[75]=exists(button2);out[76]=id;out[77]=bid;
report:
 f=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
