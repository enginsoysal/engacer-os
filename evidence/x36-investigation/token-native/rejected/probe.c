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
static U out[160];static U *volatile anchor=out;static B input[128];static _Alignas(8) U info[36];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);

 H dll=LoadLibraryA("ADVAPI32.dll");out[2]=!!dll;
#define LOOK(fn,sym,...) U (__stdcall *fn)(__VA_ARGS__)=(void*)GetProcAddress(dll,#sym)

 LOOK(open,OpenProcessToken,H,U,H*);
 LOOK(lookup,LookupPrivilegeValueW,W*,W*,U*);
 LOOK(adjust,AdjustTokenPrivileges,H,U,U*,U,U*,U*);
 LOOK(query,GetTokenInformation,H,U,U*,U,U*);
 H kernel=LoadLibraryA("KERNEL32.dll");

 H (__stdcall *current)(void)=(void*)GetProcAddress(kernel,"GetCurrentProcess");
 out[3]=open&&lookup&&adjust&&query&&current;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"NotATokenApi");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 H h=0,ro=0;
 out[8]=open(current(),0x28,&h);
 out[9]=!!h;
 out[10]=lookup(0,L"SeShutdownPrivilege",out+11);
 out[13]=lookup(0,L"SeDebugPrivilege",out+14);
 SetLastError(0);out[48]=lookup(0,L"ExamplePrivilegeMissing",out+49);out[51]=GetLastError();
 SetLastError(0);out[52]=query(h,3,0,0,out+53);out[54]=GetLastError();
 out[57]=0x1234;out[58]=0x87654321;
 out[59]=query(h,3,out+57,4,out+60);
 U req[4]={1,out[11],out[12],2};
 out[64]=0x1234;out[65]=0x87654321;
 SetLastError(0);out[61]=adjust(h,0,req,4,out+64,out+63);out[62]=GetLastError();
 out[66]=0x1234;out[67]=0x87654321;
 out[68]=query(h,3,out+66,4,out+69);
 SetLastError(0);out[70]=adjust(h,1,0,4,out+73,out+72);out[71]=GetLastError();
 out[74]=open(current(),8,&ro);
 SetLastError(0);out[75]=adjust(ro,1,0,0,0,0);out[76]=GetLastError();
 out[77]=CloseHandle(ro);
 SetLastError(0);out[78]=open(0,8,&ro);out[79]=GetLastError();
 out[80]=query(h,8,out+81,4,out+82);
 out[83]=query(h,1,info,128,out+84);
 if(out[83]){
   H sid=*(H*)info;
   if(sid>=(H)info&&sid<=(H)info+128-28){
     out[85]=(U)(sid-(H)info);
     for(U i=0;i<7;i++)out[100+i]=((U*)sid)[i];
   }
   out[90]=info[sizeof(H)/4];
 }
 out[91]=CloseHandle(h);
 SetLastError(0);out[92]=query(h,3,out+93,4,out+94);out[95]=GetLastError();
 SetLastError(0);out[96]=adjust(h,1,0,0,0,0);out[97]=GetLastError();
 out[98]=FreeLibrary(kernel);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
