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

typedef U (__stdcall *Fmt)(U,void*,U,U,void*,U,void*);
typedef P (__stdcall *Free)(P);
static U out[64+24*96];
static U* volatile anchor=out;
static B input[128];
static Fmt fn[2];
static Free drop;
static void capture(U i,U flags,U error,U language,U cap){
 U wide=i/12;
 U *row=out+64+96*i;
 U allocate=(flags&0x100)!=0;
 U width=wide+1;
 B *dest=(B*)(row+16);
 H guarded[3]={0x741da011,0,0x9e32c01a};
 for(U j=0;j<320;j++)dest[j]=0xcc;
 row[0]=flags;row[1]=error;row[2]=language;row[3]=cap;
 row[4]=wide;
 SetLastError(0x731);
 U n=fn[wide](flags,0,error,language,allocate?(void*)&guarded[1]:(void*)(dest+8),cap,0);
 row[5]=n;row[6]=GetLastError();
 row[7]=guarded[0]==0x741da011&&guarded[2]==0x9e32c01a;
 row[8]=!!guarded[1];
 if(allocate&&n&&n<=130&&guarded[1]){
    P text=(P)guarded[1];
    for(U j=0;j<(n+1)*width;j++)dest[8+j]=text[j];
    if(cap>n+1){
       for(U j=(n+1)*width;j<cap*width;j++)text[j]=(B)(j^i);
       for(U j=(n+1)*width;j<cap*width;j++)if(text[j]==(B)(j^i))row[9]++;
    }
    row[10]=drop(text)==0;
 }
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;

 fn[0]=(Fmt)GetProcAddress(dll,"FormatMessageA");
 fn[1]=(Fmt)GetProcAddress(dll,"FormatMessageW");
 drop=(Free)GetProcAddress(dll,"LocalFree");
 out[3]=!!fn[0];out[4]=!!fn[1];out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingMessageExport8932");
 out[7]=GetLastError();
 if(!fn[0]||!fn[1]||!drop)goto done;
 SetLastError(0);
 H missing=CreateFileW(DOC L"never-staged-68324.msg",0x80000000,1,0,3,0,0);
 U code=GetLastError();
 out[8]=missing==(H)-1;
 out[9]=code;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U w=0;w<2;w++){
   U i=12*w;
   capture(i,0x1000,code,0,128);
   capture(i+1,0x1200,5,0x409,20);
   capture(i+2,0x1100,code,0,0);
   capture(i+3,0x1300,5,0x400,200+input[fresh+w]);
   capture(i+4,0x1000,5,0,19);
   capture(i+5,0x1000,0x6da321,0,128);
   capture(i+6,0x1000,5,0x413,128);
   capture(i+7,0x400,5,0,128);
   capture(i+8,0x1100,0x6da321,0,0);
   capture(i+9,0x1000,6,0,128);
   capture(i+10,0x1200,87,0x409,128);
   capture(i+11,0x1100,0,0x409,1);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}

