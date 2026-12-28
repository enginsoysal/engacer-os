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
typedef H (__stdcall *First)(const W*,U,void*,U);
typedef H (__stdcall *File)(const W*,void*);
typedef U (__stdcall *Next)(H,void*);
typedef U (__stdcall *Close)(H);
typedef struct {long long bytes; W name[296];} Stream;
_Static_assert(sizeof(Stream)==600,"ABI");
static _Alignas(8) U out[160*5];
static U* volatile anchor=out;
static B input[128];
static const W *paths[]={DOC L"empty.bin",DOC L"challenge.bin",DOC L"bytes.bin"};
#define FAIL(i,op,val) SetLastError(0);out[i]=(op)==(val);out[i+1]=GetLastError()
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("kernel32.dll");out[2]=!!dll;










 First first=(First)GetProcAddress(dll,"FindFirstStreamW");
 File ff=(File)GetProcAddress(dll,"FindFirstFileW");
 Next next=(Next)GetProcAddress(dll,"FindNextStreamW");
 Next nf=(Next)GetProcAddress(dll,"FindNextFileW");
 Close release=(Close)GetProcAddress(dll,"FindClose");
 out[3]=first&&next&&release&&ff&&nf;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"FindFirstStream_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 if(!fresh){
  for(U i=0;i<3;i+=2){
    file=CreateFileW(paths[i],0x40000000,0,0,1,0,0);
    if(i)for(U j=0;j<33;j++)if(!WriteFile(file,input,sizeof(input),&n,0)||n!=128)ExitProcess(74);
    if(!CloseHandle(file))ExitProcess(75);
  }
 }
 for(U i=160;i<800;i++)out[i]=0x5ca7cc5a;
 H h[3]; U *scratch=out+642;
 for(U i=0;i<3;i++){
   h[i]=first(paths[i],0,out+162+i*160,0);out[8+i]=h[i]!=(H)-1&&h[i];
 }
 out[11]=h[1]!=h[2]&&h[0]!=h[2]&&h[0]!=h[1];
 H f=ff(paths[1],scratch);
 out[12]=f!=(H)-1&&f;
 FAIL(64,next(f,scratch),0);
 FAIL(66,nf(h[0],scratch),0);
 out[13]=release(f);
 for(U i=0;i<3;i++){
  U j=80+i*8;
  FAIL(j,next(h[i],scratch),0);
  out[j+2]=release(h[i]);
  FAIL(j+3,next(h[i],scratch),0);
  FAIL(j+5,release(h[i]),0);
 }
 FAIL(68,first(paths[1],1,scratch,0),(H)-1);
 FAIL(70,first(paths[1],0,scratch,1),(H)-1);
 FAIL(72,first(paths[1],0,0,0),(H)-1);
 FAIL(74,first(DOC L"unseen.bin",0,scratch,0),(H)-1);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


