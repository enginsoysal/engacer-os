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






typedef U (__stdcall *End)(H);
typedef U (__stdcall *Seek)(H,int,U*,U);
typedef U (__stdcall *Size)(H,U*);
static U out[128+4*1200];
static U* volatile anchor=out;
static B input[128];
static const W *paths[]={DOC L"edge-cut.dat",DOC L"edge-grow.dat",DOC L"edge-empty.dat",DOC L"edge-cycle.dat"};
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;







 End end=(End)GetProcAddress(dll,"SetEndOfFile");
 Seek seek=(Seek)GetProcAddress(dll,"SetFilePointer");
 Size size=(Size)GetProcAddress(dll,"GetFileSize");
 out[3]=(!!end)|((!!seek)<<1)|((!!size)<<2);out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingEofExport296");out[7]=GetLastError();
 if(out[3]!=7)goto done;
 for(U i=0;i<4;i++){
    U *r=out+8+i*12;
    U pos=i==0?1+input[0]%90:i==1?4097+input[1]:i==2?0:1+input[2]%90;
    if(!fresh){
       H f=CreateFileW(paths[i],0x40000000,0,0,1,0,0);
       r[0]=(f!=(H)-1&&WriteFile(f,input,128,&n,0)&&n==128&&CloseHandle(f));
       f=CreateFileW(paths[i],0xc0000000,0,0,3,0,0);
       r[1]=seek(f,(int)pos,0,0);r[2]=end(f);r[3]=seek(f,0,0,1);r[4]=size(f,0);
       if(i==3){
          out[57]=seek(f,128,0,0);out[58]=end(f);out[59]=size(f,0);
       }
       r[5]=CloseHandle(f);
       SetLastError(0);r[6]=end(f);r[7]=GetLastError();
    }
    H f=CreateFileW(paths[i],0x80000000,1,0,3,0,0);
    SetLastError(0);r[8]=end(f);r[9]=GetLastError();
    U *data=out+128+i*1200;
    for(U j=0;j<1200;j++)data[j]=0xcccccccc;
    r[10]=ReadFile(f,data,4700,&n,0);r[11]=n;
    out[60+i]=CloseHandle(f);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


