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







typedef H (__stdcall *Process)(void);
typedef U (__stdcall *Mask)(H,H*,H*);

typedef void (__stdcall *Info)(void*);
typedef P (__stdcall *Alloc)(void*,H,U,U);
typedef U (__stdcall *Release)(P,H,U);
typedef U (__stdcall *Protect)(P,H,U,U*);
static U out[192];
static U* volatile anchor=out;
static B input[128];
static void address(U j,H p){
 out[j]=(U)p;
#ifdef _WIN64
 out[j+1]=(U)(p>>32);
#endif
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Process get=(Process)GetProcAddress(dll,"GetCurrentProcess");
 Mask mask=(Mask)GetProcAddress(dll,"GetProcessAffinityMask");
 Info info=(Info)GetProcAddress(dll,"GetSystemInfo");
 Info native=(Info)GetProcAddress(dll,"GetNativeSystemInfo");
 Alloc reserve=(Alloc)GetProcAddress(dll,"VirtualAlloc");
 Release release=(Release)GetProcAddress(dll,"VirtualFree");
 Protect protect=(Protect)GetProcAddress(dll,"VirtualProtect");
 out[3]=(!!get)|((!!mask)<<1)|((!!info)<<2)|((!!native)<<3)|((!!reserve)<<4)|((!!release)<<5)|((!!protect)<<6);out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingSystemInfo296");out[7]=GetLastError();
 if(out[3]!=127)goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 U r=1,s,t,u;
 __asm__ volatile ("cpuid" : "+a"(r),"=b"(s),"=c"(t),"=d"(u));
 out[8]=r;out[9]=s>>24;
 H process=0,system=0;out[10]=mask(get(),&process,&system);
 address(11,process);address(13,system);
 for(U i=64;i<96;i++)out[i]=0xcccccccc;
 info(out+66);native(out+82);
 U page=out[67];
 if(page!=4096)goto done;
 P p=reserve(0,page+1,0x3000,4);
 P q=reserve(0,1,0x3000,4);
 address(96,(H)p);address(98,(H)q);
 if(!p||!q)goto done;
 for(U i=0;i<page*2;i++)p[i]=(B)(input[i%128]^i^fresh);
 for(U i=0;i<page;i++)q[i]=(B)(input[127-(i%128)]+i+fresh);
 out[100]=protect(p+page,page,2,out+101);
 out[102]=protect(p,page,4,out+103);
 out[104]=protect(p+page,page,4,out+105);
 for(U i=0;i<page*2;i++)if(p[i]==(B)(input[i%128]^i^fresh))out[106]++;
 for(U i=0;i<page;i++)if(q[i]==(B)(input[127-(i%128)]+i+fresh))out[107]++;
 out[108]=release(q,0,0x8000);out[109]=release(p,0,0x8000);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


