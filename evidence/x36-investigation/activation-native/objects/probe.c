/* Independent in-process ShellLink ABI caller. No COM headers or production code. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define HOME L"C:\\Users\\Owner"
#define DOC HOME L"\\Documents"
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
typedef struct {U first;W second,third;B rest[8];} Guid;
#define GUID(id) {id,0,0,{0xc0,0,0,0,0,0,0,0x46}}
static Guid cls=GUID(0x21401),link=GUID(0x214f9),unknown=GUID(0),absent=GUID(0x91ce016c);
typedef struct {void **v;} Obj;
typedef U (__stdcall *Init)(void*);
typedef void (__stdcall *End)(void);
typedef U (__stdcall *Create)(const Guid*,void*,U,const Guid*,Obj**);
typedef U (__stdcall *Query)(Obj*,const Guid*,Obj**);
typedef U (__stdcall *Ref)(Obj*);
typedef U (__stdcall *Set)(Obj*,const W*);
typedef U (__stdcall *Get)(Obj*,W*,int);
typedef U (__stdcall *Path)(Obj*,W*,int,void*,U);
#define REFS(o,k) ((Ref)(o)->v[k])(o)
static U out[192];static U* volatile anchor=out;
typedef struct {U before;W txt[64];U after;} Buffer;
typedef struct {Buffer field[4];B contents[128];} Result;
static Result reads[3];
static B seed[128],mirror[128],find[640];
static W tmp[64];
static const W *const texts[2][4]={
 {DOC L"\\challenge.bin",L"QA target \u00c9",DOC,L"--left one"},
 {DOC L"\\mirror.bin",L"QA peer \u00f6",HOME L"\\Downloads",L"--right two"}};
static void set(Obj*o,U index,U k){
 for(U j=0;j<4;j++){
  const W *source=texts[index][j];U t=0;
  while(source[t]){tmp[t]=source[t];t++;}tmp[t]=0;
  out[k+j]=((Set)o->v[j==0?20:5+2*j])(o,tmp);
  for(U l=0;l<=t;l++)tmp[l]='?';
 }
}
static void get(Obj*o,U i){
 U *r=out+40+8*i;
 Result *z=reads+i;
 for(U j=0;j<4;j++){
  Buffer *b=z->field+j;b->before=0x311a7618;b->after=0x81b3ff14;
  for(U k=0;k<64;k++)b->txt[k]=0xcccd;
  r[j]=j?((Get)o->v[4+2*j])(o,b->txt,64):((Path)o->v[3])(o,b->txt,64,0,0);
 }
 if(r[0])return;
 H f=CreateFileW(z->field[0].txt,0x80000000,1,0,3,0,0);
 r[4]=f!=(H)-1;
 if(r[4]){r[5]=ReadFile(f,z->contents,128,r+6,0);r[7]=CloseHandle(f);}
}
void entry(void){
 H old=CreateFileW(DOC L"\\report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1,n=0;
 if(fresh)CloseHandle(old);
 H f=CreateFileW(DOC L"\\challenge.bin",0x80000000,1,0,3,0,0);
 if(!ReadFile(f,seed,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(81);
 if(!fresh){
  for(U i=0;i<128;i++)mirror[i]=seed[i]^0xbd;
  f=CreateFileW(DOC L"\\mirror.bin",0x40000000,0,0,1,0,0);
  if(!WriteFile(f,mirror,128,&n,0)||n!=128||!CloseHandle(f))ExitProcess(84);
 }
 H dll=LoadLibraryA("ole32.dll");
 Init co=(Init)GetProcAddress(dll,"CoInitialize");
 End end=(End)GetProcAddress(dll,"CoUninitialize");
 Create create=(Create)GetProcAddress(dll,"CoCreateInstance");
 if(!co||!end||!create)ExitProcess(82);
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();out[2]=fresh;
 out[3]=GetProcAddress(dll,"CoDefinitelyAbsent")==0;out[4]=GetLastError();
 Obj *a=0,*b=0,*u=0,*v=(Obj*)seed;
 out[5]=create(&cls,0,1,&link,&v);out[6]=!v;
 out[7]=co(0);v=(Obj*)seed;
 out[8]=create(&cls,0,1,&absent,&v);out[9]=!v;
 out[10]=create(&cls,0,1,&link,&a);out[11]=create(&cls,0,1,&link,&b);out[12]=a&&b&&a!=b;
 if(!out[12])goto report;
 out[13]=((Query)a->v[0])(a,&unknown,&u);out[14]=a==u;
 if(!u)goto report;
 out[15]=REFS(u,1);out[16]=REFS(u,2);out[17]=REFS(u,2);
 v=(Obj*)seed;out[18]=((Query)b->v[0])(b,&absent,&v);out[19]=!v;
 set(a,fresh,20);set(b,1-fresh,24);
 out[28]=((Path)a->v[3])(a,tmp,64,0,1);out[29]=((Path)a->v[3])(a,tmp,64,find,0);
 get(a,0);get(b,1);out[30]=REFS(b,2);get(a,2);out[31]=REFS(a,2);
 for(U i=0;i<40;i++){v=0;out[64+i*3]=create(&cls,0,1,&link,&v);out[65+i*3]=!!v;if(!v)break;out[66+i*3]=REFS(v,2);}
 end();v=(Obj*)seed;out[32]=create(&cls,0,1,&link,&v);out[33]=!v;
report:
 f=CreateFileW(fresh?DOC L"\\restart.bin":DOC L"\\report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(f,out,sizeof out,&n,0)||n!=sizeof out||!WriteFile(f,reads,sizeof reads,&n,0)||n!=sizeof reads||!CloseHandle(f))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
