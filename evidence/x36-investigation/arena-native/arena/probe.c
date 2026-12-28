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
typedef volatile B *(__stdcall *Alloc)(void*,H,U,U);
typedef U (__stdcall *Release)(volatile B*,H,U);
typedef volatile B *(__cdecl *Get)(H);
typedef void (__cdecl *Drop)(volatile B*);
typedef U (__stdcall *Memory)(U*);
static U out[256];
static U* volatile anchor=out;
static B input[128];
static _Alignas(8) U state[16];
static U available(Memory m){
 state[0]=64;return m(state)&&state[13]==0?state[12]:0;
}
static U pattern(U i,U j){
 return out[16+(j+i)%32]^((j+17u)*0x735c934du)^((i+1u)*0x9e3779b9u);
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 H kernel=LoadLibraryA("kernel32.dll");
 Memory query=(Memory)GetProcAddress(kernel,"GlobalMemoryStatusEx");
 Alloc reserve=(Alloc)GetProcAddress(kernel,"VirtualAlloc");
 Release release=(Release)GetProcAddress(kernel,"VirtualFree");
 Get get=(Get)GetProcAddress(dll,"malloc");
 Drop drop=(Drop)GetProcAddress(dll,"free");
 out[3]=query&&reserve&&release&&get&&drop;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"malloc_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=available(query);
 out[9]=!get(128*1048576u+1u);
 out[10]=available(query);
 SetLastError(0);
 out[11]=!reserve(0,128*1048576u+1u,0x3000,4);out[12]=GetLastError();
 out[13]=available(query);
 for(U i=0;i<6;i++){
   U *r=out+64+i*16;
   U bytes=i<2?32u*1048576u+128u:i<4?40u*1048576u:65u*1048576u;
   r[0]=bytes;r[1]=available(query);
   volatile B *b=(i&1)?reserve(0,bytes,0x3000,4):get(bytes);
   r[2]=!!b;r[3]=available(query);
   if(!b)continue;
   U pages=(bytes+4095u)/4096;
   for(U j=0;j<pages;j++)*(volatile U*)(b+j*4096u)=pattern(i,j);
   b[bytes-1]=input[i+fresh]^0x5a;
   if(i>=4){
     SetLastError(0);
     r[8]=!reserve(0,65u*1048576u,0x3000,4);r[9]=GetLastError();
     r[10]=available(query);
   }
   for(U j=pages;j>0;j--){
     U v=*(volatile U*)(b+(j-1)*4096u);
     r[4]+=v==pattern(i,j-1);
     r[5]=r[5]*33u+v;
   }
   r[6]=b[bytes-1];
   if(i&1)r[7]=release(b,0,0x8000);else drop(b);
   r[11]=available(query);
 }
 out[14]=FreeLibrary(kernel);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


