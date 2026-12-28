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
typedef volatile U* (__cdecl *Access)(void);
static U out[160];
static U* volatile anchor=out;
static B input[128];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;










 volatile U *c=(volatile U*)GetProcAddress(dll,"_commode");
 volatile U *f=(volatile U*)GetProcAddress(dll,"_fmode");
 out[3]=!!c&&!!f;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"_mode_wrong");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=*c;out[9]=*f;out[10]=c!=f;
 SetLastError(0);Access cc=(Access)GetProcAddress(dll,"__p__commode");out[11]=!!cc;out[12]=GetLastError();
 SetLastError(0);Access ff=(Access)GetProcAddress(dll,"__p__fmode");out[13]=!!ff;out[14]=GetLastError();
 *c=out[16+fresh]|0x80000000u;
 out[48]=*c;out[49]=*f;
 *f=(out[18+fresh]&0x0fffffffu)|0x20000000u;
 out[50]=*c;out[51]=*f;
 if(cc&&ff){
   volatile U *a=cc(),*b=ff();
   out[52]=a==c;out[53]=b==f;
   if(a&&b){
     out[64]=*a;out[65]=*b;
     *a^=0x5a5a1234u;
     out[66]=*f;
     *b^=0x443399aau;
     out[67]=cc()==c;out[68]=ff()==f;
   }
 }
 out[69]=*c;out[70]=*f;
 out[71]=GetProcAddress(dll,"_commode")== (H)c;
 out[72]=GetProcAddress(dll,"_fmode")== (H)f;
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
