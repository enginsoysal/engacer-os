typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents"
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
typedef struct {H icon;U index,attr;W name[260],type[80];} Info;
_Static_assert(sizeof(Info)==(sizeof(H)==4?692:696),"SDK");
static struct {U ok,error,ga,gb;Info data;U gc,gd;} rows[8];
static U header[8];
static U *volatile anchor=header;
static W path[]=DOC L"\\Q\u00e9-00000000.bin";
static unsigned char seed[128];
void entry(void){
 H old=CreateFileW(DOC L"\\report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"\\challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 H dll=LoadLibraryA("SHELL32.dll");
 H (__stdcall *fn)(const W*,U,Info*,U,U)=(void*)GetProcAddress(dll,"SHGetFileInfoW");
 if(!fn)ExitProcess(82);
 anchor[0]=sizeof(H)*8;header[1]=GetCurrentProcessId();header[2]=fresh;
 header[3]=GetProcAddress(dll,"SHGetFileInfoDefinitelyAbsent")==0;header[4]=GetLastError();
 header[5]=sizeof(Info);header[6]=sizeof(rows[0]);header[7]=sizeof(H)==4?8:7;
 for(U j=0;j<4;j++){U i=sizeof(path)/sizeof(W)-13+2*j;U b=seed[fresh*4+j];path[i]=L"0123456789abcdef"[b>>4];path[i+1]=L"0123456789abcdef"[b&15];}
 for(U i=0;i<header[7];i++){
  U flags=i==7?0x100:i==6?0x608:i==2||i==3?0x610:0x600;
  const W*target=i==1?DOC:i>=2&&i<=4?path:DOC L"\\challenge.bin";
  rows[i].ga=0x932621de;rows[i].gb=0x82cc3313;rows[i].gc=0x912de4a9;rows[i].gd=0x5ca4b687;
  for(U j=0;j<260;j++)rows[i].data.name[j]=0xcccd;
  for(U j=0;j<80;j++)rows[i].data.type[j]=0xccce;
  SetLastError(0);rows[i].ok=fn(target,i==2?0x80:i==3?0x10:0,&rows[i].data,sizeof(Info)-(i==5),flags)!=0;rows[i].error=GetLastError();
 }
 f=CreateFileW(fresh?DOC L"\\restart.bin":DOC L"\\report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,header,sizeof header,&n,0)||n!=sizeof header||!WriteFile(f,rows,sizeof rows,&n,0)||n!=sizeof rows||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
