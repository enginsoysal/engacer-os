/* Freestanding caller with dynamic Windows ABI imports. */
typedef unsigned U;typedef __UINTPTR_TYPE__ H;typedef unsigned short W;
typedef unsigned char B;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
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
typedef volatile B *P;




API H CreateFileA(const char*,U,U,void*,U,U,H);

typedef U (__stdcall *Get)(U,void*);
static U out[128+10*64];
static U* volatile anchor=out;
static B input[128];
static char a[160];
static W b[160];
static const char hex[]="0123456789abcdef";
static Get fn[2];
static void capture(U i,U cap){
 U *r=out+128+i*64;
 for(U j=0;j<64;j++)r[j]=0xcccccccc;
 r[0]=cap;r[1]=i%2;
 r[2]=fn[i%2](cap,cap?(void*)(r+4):0);
}
static U write_rel(U wide,const char *a,const W *w,U offset){
 H f=wide?CreateFileW(w,0x40000000,0,0,1,0,0):CreateFileA(a,0x40000000,0,0,1,0,0);
 U n=0;
 return (f!=(H)-1)&&WriteFile(f,input+offset,32,&n,0)&&n==32&&CloseHandle(f);
}
static U read_rel(U wide,const char *a,const W *w,U slot){
 H f=wide?CreateFileW(w,0x80000000,1,0,3,0,0):CreateFileA(a,0x80000000,1,0,3,0,0);
 U n=0;
 return (f!=(H)-1)&&ReadFile(f,out+slot,32,&n,0)&&n==32&&CloseHandle(f);
}
#define CALL(n,expr) do{SetLastError(0x731);out[n]=(expr);out[(n)+1]=GetLastError();}while(0)
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;





 fn[0]=(Get)GetProcAddress(dll,"GetTempPathA");
 fn[1]=(Get)GetProcAddress(dll,"GetTempPathW");
 out[3]=(!!fn[0])|((!!fn[1])<<1);out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingTempExport296");out[7]=GetLastError();
 if(out[3]!=3)goto done;
 capture(0,104);capture(1,104);
 capture(2,0);capture(3,0);capture(4,5);capture(5,5);
 U na=out[130],nw=out[194];
 if(!na||!nw||na>100||nw>100)goto done;
 capture(6,na);capture(7,nw);capture(8,na+1);capture(9,nw+1);
 CALL(8,fn[0](20,0));CALL(10,fn[1](20,0));
 CALL(22,fn[0](104,(void*)(H)1)); out[12]=fn[0](104,a);out[13]=fn[1](104,b);
 if(out[12]!=na||out[13]!=nw)goto done;
 for(U i=0;i<2;++i){
   a[na]='t';a[na+1]='0'+i;a[na+2]='-';
   b[nw]='t';b[nw+1]='0'+i;b[nw+2]='-';
   for(U j=0;j<16;++j){
     char digit=hex[(input[j/2]>>((1-j%2)*4))&15];
     a[na+3+j]=digit;b[nw+3+j]=digit;
   }
   a[na+19]=0;b[nw+19]=0;
   if(!fresh)out[14+i]=write_rel(i,a,b,32*i);
   out[16+i]=read_rel(1-i,a,b,64+8*i);
   SetLastError(0);
   H duplicate=i?CreateFileW(b,0x40000000,0,0,1,0,0):CreateFileA(a,0x40000000,0,0,1,0,0);
   out[18+2*i]=duplicate==(H)-1;
   out[19+2*i]=GetLastError();
   if(duplicate!=(H)-1)CloseHandle(duplicate);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


