// PE32+ caller. Emit raw provider outputs only. The oracle runs outside the OS.
#define API __declspec(dllimport)
typedef unsigned short U;
API int WideCharToMultiByte(unsigned,unsigned,const U*,int,char*,int,const char*,int*);
API unsigned GetLastError(void);
API void SetLastError(unsigned);
API void *CreateFileW(const U*,unsigned,unsigned,void*,unsigned,unsigned,void*);
API int WriteFile(void*,const void*,unsigned,unsigned*,void*);
API int CloseHandle(void*);
API void ExitProcess(unsigned);
struct test {U s[6]; int n,cap; unsigned flags;};
static const struct test tests[]={
 {{0xd800},1,3,0},{{0xdfff},1,3,0},{{0xd800,88,0xdc00},3,7,0},
 {{0xd801,0xdbff,0xdfff},3,7,0},{{0xd800},1,0,0},{{0xdc00},1,0,128},
 {{0xd800},1,4,128},{{0xdfff},1,4,128},{{0xd800,0xdc00},2,4,128},
 {{HI,LO,0},-1,5,0},{{HI,LO,0},-1,0,128},{{HI,LO},2,3,0},
 {{0xd800},1,2,0},{{0x61},1,8,1024},{{0x61},1,8,1},
 {{0x61,0,0x62},3,3,0},{{HI,LO},1,3,0},{{HI,LO},1,3,128},
 {{0xdbff,0xdfff},2,4,0},{{0xe9,0x2030},2,5,128},
 {{0xdc02,0xd800,0x32,0},-1,8,0},{{HI,LO},2,0,0}
};
#define N (sizeof(tests)/sizeof(*tests))
static struct {unsigned ret,err; char buf[16];} rows[N];
void entry(void){
 for(unsigned i=0;i<N;i++){
  const struct test *t=tests+i;
  for(unsigned j=0;j<16;j++) rows[i].buf[j]=(char)0xa5;
  SetLastError(0x5151);
  rows[i].ret=WideCharToMultiByte(65001,t->flags,t->s,t->n,t->cap?rows[i].buf+4:0,t->cap,0,0);
  rows[i].err=GetLastError();
 }
 void *f=CreateFileW(L"C:\\Users\\Owner\\Documents\\report.bin",0x40000000,0,0,2,128,0);
 unsigned n=0;
 if(f==(void*)-1||!WriteFile(f,rows,sizeof rows,&n,0)||n!=sizeof rows||!CloseHandle(f))ExitProcess(1117);
 ExitProcess(0);
}
