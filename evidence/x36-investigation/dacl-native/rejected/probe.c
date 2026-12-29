/* Independent Windows ABI caller, no CRT or external runtime. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define SUBJECT DOC L"object.bin"
#define CONTROL DOC L"unrelated.bin"
#define R 0x80000000u
#define WR 0x40000000u
#define BAD ((H)-1)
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
API U FreeLibrary(H);
API U SetFilePointer(H,int,int*,U);
#define EXT DOC L"page.bin"
static B whole[4208],returned[4208];
static U out[320];static U *volatile anchor=out;static B input[128],other[128];
static U relative[17]={0x80040001,0,0,0,20,0x00300002,2,
 0x00140001,6,0x101,0x01000000,0,
 0x00140000,0x10000000,0x101,0x01000000,0};
static U nullsd[5]={0x80040001};
static U empty[7]={0x80040001,0,0,0,20,0x80002,0};
static struct {U header;H owner,group,sacl,dacl;} absolute;
static U (__stdcall *set)(const W*,U,void*);
static U (__stdcall *get)(const W*,U,void*,U,U*);
static H open(const W*w,U a,U d){return CreateFileW(w,a,7,0,d,0,0);}
static void wr(H f,const B *b,U i){
 SetLastError(0);out[i]=WriteFile(f,b,128,out+i+1,0);out[i+2]=GetLastError();
}
static void rd(H f,U i,U d){
 SetLastError(0);out[i]=ReadFile(f,out+d,128,out+i+1,0);out[i+2]=GetLastError();
}
static void check(U a,U i){
 SetLastError(0);H f=open(SUBJECT,a,3);out[i]=f!=BAD;out[i+1]=GetLastError();
 if(f!=BAD)CloseHandle(f);
}
static void apply(void* p,U i){
 SetLastError(0);out[i]=set(SUBJECT,4,p);out[i+1]=GetLastError();
}
static void observe(U i){
 SetLastError(0);out[i]=get(SUBJECT,4,0,0,out+i+1);out[i+2]=GetLastError();
 out[i+3]=get(SUBJECT,4,out+i+5,68,out+i+4);
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=open(DOC L"report.bin",R,3);U fresh=old!=BAD;
 if(fresh)CloseHandle(old);
 H file=open(DOC L"challenge.bin",R,3);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("ADVAPI32.dll");out[2]=!!dll;
 set=(void*)GetProcAddress(dll,"SetFileSecurityW");
 get=(void*)GetProcAddress(dll,"GetFileSecurityW");
 out[3]=set&&get;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingAclMethod");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++){((B*)(out+16))[i]=input[i];other[i]=input[i]^0xad;}
 if(!fresh){
  file=open(SUBJECT,WR,1);out[8]=file!=BAD;wr(file,input,9);
  apply(relative,12);out[14]=CloseHandle(file);
 }else{
  observe(256);check(WR,278);apply(nullsd,280);
 }
 file=open(SUBJECT,WR,3);out[48]=file!=BAD;
 apply(relative,49);wr(file,other,51);out[54]=CloseHandle(file);
 check(WR,57);check(R,59);observe(62);
 file=open(CONTROL,WR,3-(2*!fresh));out[84]=file!=BAD;
 wr(file,fresh?input:other,85);out[88]=CloseHandle(file);
 relative[5]=0x00300000;apply(relative,89);relative[5]=0x00300002;
 relative[0]=0x80040002;apply(relative,91);relative[0]=0x80040001;
 relative[8]=0x80;apply(relative,93);check(WR,95);
 file=open(SUBJECT,R,3);out[97]=file!=BAD;
 absolute.header=0x40001;absolute.dacl=(H)(relative+5);relative[8]=1;
 apply(&absolute,98);rd(file,100,104);out[103]=CloseHandle(file);
 check(R,136);check(WR,138);observe(140);
 apply(empty,162);check(R,164);check(WR,166);observe(168);
 apply(nullsd,190);observe(192);
 file=open(SUBJECT,R,3);out[214]=file!=BAD;
 rd(file,215,220);out[218]=CloseHandle(file);
 if(!fresh){relative[8]=6;apply(relative,252);}
 else {file=open(SUBJECT,WR,3);out[284]=file!=BAD;wr(file,other,285);out[288]=CloseHandle(file);}
 if(!fresh){
  for(U i=0;i<4080;i++)whole[i]=input[i%128]^((i/128)*11);
  file=open(EXT,WR,1);out[289]=file!=BAD;
  out[290]=WriteFile(file,whole,4080,out+291,0);
  out[292]=CloseHandle(file);
  relative[8]=1;
  out[293]=set(EXT,4,relative);
  SetLastError(0);file=open(EXT,R,3);out[294]=file!=BAD;out[295]=GetLastError();
  if(file!=BAD)CloseHandle(file);
  file=open(EXT,WR,3);out[296]=file!=BAD;
  out[297]=SetFilePointer(file,31,0,0);
  wr(file,other,298);out[301]=CloseHandle(file);
  file=open(EXT,WR,3);out[302]=file!=BAD;
  out[303]=SetFilePointer(file,0,0,2);wr(file,input,304);out[307]=CloseHandle(file);
 }else{
  SetLastError(0);file=open(EXT,R,3);out[308]=file!=BAD;out[309]=GetLastError();
  if(file!=BAD)CloseHandle(file);
  out[310]=set(EXT,4,nullsd);
  file=open(EXT,R,3);out[311]=file!=BAD;
  out[312]=ReadFile(file,returned,4208,out+313,0);out[314]=CloseHandle(file);
  for(U i=0;i<4208;i++){
   B expected=i>=4080?input[i-4080]:i>=31&&i<159?other[i-31]:input[i%128]^((i/128)*11);
   out[315]+=returned[i]!=expected;
  }
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",WR,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
