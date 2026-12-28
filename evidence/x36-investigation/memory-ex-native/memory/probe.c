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
typedef U (__stdcall *Memory)(U*);
typedef volatile B *(__stdcall *Alloc)(void*,H,U,U);
typedef U (__stdcall *Release)(volatile B*,H,U);
static _Alignas(8) U out[256];
static U* volatile anchor=out;
static B input[128];
static void snapshot(Memory query, U row,U len){
 U *r=out+64+24*row;
 for(U i=0;i<24;i++)r[i]=0xabc38b1d;
 r[4]=len;
 SetLastError(0);r[0]=query(r+4);r[1]=GetLastError();
}
static U touch(volatile B *mem,U count){
 U sum=0;
 for(U i=0;i<count;i++){mem[i*4096]=input[i%128]^(B)i;}
 for(U i=0;i<count;i++)sum+=mem[i*4096];
 return sum;
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("kernel32.dll");out[2]=!!dll;










 Memory query=(Memory)GetProcAddress(dll,"GlobalMemoryStatusEx");
 Alloc reserve=(Alloc)GetProcAddress(dll,"VirtualAlloc");
 Release release=(Release)GetProcAddress(dll,"VirtualFree");
 out[3]=query&&reserve&&release;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"GlobalMemoryStatusEx_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 SetLastError(0);out[8]=query(0);out[9]=GetLastError();
 snapshot(query,0,63);snapshot(query,1,65);
 snapshot(query,2,64);
 volatile B *p=reserve(0,1048576,0x3000,4);
 if(!p)ExitProcess(74);
 out[10]=touch(p,256);
 snapshot(query,3,64);
 volatile B *q=reserve(0,8193,0x3000,4);
 if(!q)ExitProcess(75);
 out[11]=touch(q,3);
 snapshot(query,4,64);
 out[12]=release(q,0,0x8000);
 snapshot(query,5,64);
 out[13]=release(p,0,0x8000);
 snapshot(query,6,64);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


