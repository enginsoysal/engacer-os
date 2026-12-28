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
typedef struct {U size; H reserved,desktop,title; U x,y,w,h,cols,rows,fill,flags;
    W show,bytes; H data,input,output,error;} Start;
_Static_assert(sizeof(Start)==(sizeof(H)==4?68:104),"ABI");
typedef void (__stdcall *Getter)(Start*);
static void collect(U*r){
 H dll=LoadLibraryA("KERNEL32.DLL");
 Getter a=(Getter)GetProcAddress(dll,"GetStartupInfoA");
 Getter w=(Getter)GetProcAddress(dll,"GetStartupInfoW");
 if(!a||!w)ExitProcess(42);
 r[0]=sizeof(H)*8;r[1]=GetCurrentProcessId();
 for(U i=0;i<3;i++){
   unsigned long long std=GetStdHandle(-10-(int)i);
   r[2+2*i]=(U)std;r[3+2*i]=(U)(std>>32);
 }
 for(U i=32;i<272;i++)((B*)r)[i]=0xcd;
 a((Start*)(r+10));w((Start*)(r+40));
 FreeLibrary(dll);
}
