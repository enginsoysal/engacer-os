/* Identical imported and dynamic Windows calls for PE32 and PE32+. */
typedef unsigned U;
typedef __UINTPTR_TYPE__ H;
typedef unsigned short W;
#define API __declspec(dllimport) __stdcall
#define DOC L"C:\\Users\\Owner\\Documents\\"
#define BAD ((H)-1)
API void ExitProcess(U);
API U GetCurrentProcessId(void);
API U GetCurrentThreadId(void);
API U WriteFile(H,const void*,U,U*,void*);
API U ReadFile(H,void*,U,U*,void*);
API H CreateFileW(const W*,U,U,void*,U,U,H);
API H CreateFileA(const char*,U,U,void*,U,U,H);
API U CloseHandle(H);
API H GetStdHandle(int);
API U GetLastError(void);
API void SetLastError(U);
API H LoadLibraryA(const char*);
API H GetProcAddress(H,const char*);
API U FreeLibrary(H);
API H CreateThread(void*,H,U(__stdcall*)(void*),void*,U,U*);
API U GetExitCodeThread(H,U*);
API U WaitForSingleObject(H,U);
API U AreFileApisANSI(void);
API U GetACP(void);
API U GetOEMCP(void);
API void SetFileApisToOEM(void);
API void SetFileApisToANSI(void);
typedef U (__stdcall *Getter)(void);
typedef void (__stdcall *Setter)(void);
#include "names.h"
static H functions[5];
static const char *names[]={"AreFileApisANSI","SetFileApisToOEM","SetFileApisToANSI","GetACP","GetOEMCP"};
static U input[32],out[160];
static U* volatile anchor=out;
static void print(const char *text,U length){
 U written;
 WriteFile(GetStdHandle(-11),text,length,&written,0);
}
static U __stdcall worker(void *opaque){
 U *r=(U*)opaque;
 r[0]=GetCurrentThreadId();
 r[1]=AreFileApisANSI();
 r[2]=((Getter)functions[0])();
 if(r[1])((Setter)functions[1])();else ((Setter)functions[2])();
 r[3]=AreFileApisANSI();
 r[4]=((Getter)functions[0])();
 r[5]=GetACP();r[6]=GetOEMCP();
 return 0x2100+r[1];
}
static void thread(U *r){
 U tid=0,code=0;
 H t=CreateThread(0,0,worker,r,0,&tid);
 r[7]=tid;r[8]=WaitForSingleObject(t,5000);
 if(r[8])ExitProcess(69);
 r[9]=GetExitCodeThread(t,&code);r[10]=code;
 r[11]=CloseHandle(t);r[12]=AreFileApisANSI();
}
static void crossover(U i,U *r){
 r[0]=AreFileApisANSI();r[1]=((Getter)functions[0])();
 U count=0,back[8];
 SetLastError(0);
 H file=(i&1)?CreateFileW(wide[i],0x40000000,0,0,1,0,0):CreateFileA(narrow[i],0x40000000,0,0,1,0,0);
 r[2]=file!=BAD;r[3]=GetLastError();
 if(file!=BAD){
  r[4]=WriteFile(file,input+8*i,32,&count,0);r[5]=count;r[6]=CloseHandle(file);
 }
 count=0;SetLastError(0);
 file=(i&1)?CreateFileA(narrow[i],0x80000000,1,0,3,0,0):CreateFileW(wide[i],0x80000000,1,0,3,0,0);
 r[7]=file!=BAD;r[8]=GetLastError();
 if(file!=BAD){
  r[9]=ReadFile(file,back,32,&count,0);r[10]=count;r[11]=CloseHandle(file);
  if(count==32)for(U j=0;j<8;j++)r[12+j]=back[j];
 }
}
static void invalid(U i,U *r){
 r[0]=AreFileApisANSI();
 SetLastError(0);
 H h=CreateFileA(invalid_names[i],0x40000000,0,0,1,0,0);
 r[1]=h==BAD; r[2]=GetLastError();
 if(h!=BAD)CloseHandle(h);
}
static void save(const W *path,U bytes){
 U n=0;
 H h=CreateFileW(path,0x40000000,0,0,1,0,0);
 if(!WriteFile(h,out,bytes,&n,0)||n!=bytes||!CloseHandle(h))ExitProcess(83);
}
void entry(void){
 anchor[0]=8*sizeof(H);out[1]=GetCurrentProcessId();out[2]=GetCurrentThreadId();
 out[3]=AreFileApisANSI();out[4]=GetACP();out[5]=GetOEMCP();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 if(old!=BAD){
    CloseHandle(old);
    save(DOC L"restart.bin",24);
    print("new process\n",12);
    ExitProcess(0);
 }
 H lib=LoadLibraryA("KERNEL32.DLL");
 if(!lib)ExitProcess(59);
 for(U i=0;i<5;i++){
    functions[i]=GetProcAddress(lib,names[i]);
    if(!functions[i])ExitProcess(60+i);
    out[6]|=1u<<i;
 }
 SetLastError(0);out[7]=!!GetProcAddress(lib,"EncodingAbsent699");out[8]=GetLastError();
 out[9]=((Getter)functions[3])();out[10]=((Getter)functions[4])();
 H h=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);
 U n=0;
 if(!ReadFile(h,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(h))ExitProcess(67);
 SetFileApisToOEM();out[11]=AreFileApisANSI();
 crossover(0,out+16);crossover(1,out+36);
 invalid(0,out+96);invalid(1,out+99);
 thread(out+108);
 crossover(2,out+56);crossover(3,out+76);
 invalid(2,out+102);invalid(3,out+105);
 thread(out+124);
 SetFileApisToANSI();out[12]=AreFileApisANSI();
 SetFileApisToOEM();out[13]=AreFileApisANSI();
 out[14]=FreeLibrary(lib);out[15]=sizeof(out);
 save(DOC L"report.bin",sizeof(out));
 print("OEM at exit\n",12);
 ExitProcess(0);
}
