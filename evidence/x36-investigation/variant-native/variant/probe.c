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
#include "measure.h"
static U out[256];
static U* volatile anchor=out;
static B input[128];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("oleaut32.dll");out[2]=!!dll;










 out[3]=!!dll;out[5]=fresh;
 if(!dll)goto done;
 SetLastError(0);out[6]=!!GetProcAddress(dll,(const char*)65534);out[7]=GetLastError();
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 measure(dll,out+64);
 if(!out[64]||!out[67]||!out[169])goto done;
 Allocate alloc=(Allocate)GetProcAddress(dll,"SysAllocStringLen");
 Copy copy=(Copy)GetProcAddress(dll,"VariantCopy");
 Clear clear=(Clear)GetProcAddress(dll,"VariantClear");
 Cell *s=(Cell*)source,*t=(Cell*)target;
 s->vt=8;s->val=(H)alloc((W*)input,64);
 t->vt=8;t->val=(H)alloc((W*)input,64);
 out[8]=s->val&&t->val&&s->val!=t->val;
 if(!out[8])goto done;
 out[9]=copy(&t->vt,&s->vt);out[10]=t->vt;
 out[11]=t->val&&t->val!=s->val;
 if(out[9]||!out[11]||out[10]!=8)goto done;
 ((B*)s->val)[fresh+6]^=0x65;
 for(U i=0;i<130;i++)((B*)(out+176))[i]=((B*)s->val)[i];
 out[12]=clear(&s->vt);
 for(U i=0;i<130;i++)((B*)(out+211))[i]=((B*)t->val)[i];
 out[13]=clear(&t->vt);out[14]=s->vt;out[15]=t->vt;
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


