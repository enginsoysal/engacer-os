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
typedef H (__stdcall *Event)(void*,U,U,const void*);
typedef U (__stdcall *Wait)(U,H*,U,U);
API U SetEvent(H);
API U ResetEvent(H);
API U WaitForSingleObject(H,U);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static B a[17];
static W name[17];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Event narrow=(Event)GetProcAddress(dll,"CreateEventA");
 Event wide=(Event)GetProcAddress(dll,"CreateEventW");
 Wait wait=(Wait)GetProcAddress(dll,"WaitForMultipleObjects");
 out[3]=!!narrow&&!!wide&&!!wait;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingEvent296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<16;i++){name[i]=a[i]='A'+(input[i]&15); ((B*)(out+48))[i]=a[i];}
 H x=narrow(0,0,1,0), y=wide(0,1,0,0);
 out[64]=!!x&&!!y&&x!=y;
 H pair[2]={x,y};
 out[65]=wait(2,pair,1,0);
 out[66]=wait(2,pair,0,0);
 out[67]=wait(2,pair,0,0);
 out[68]=SetEvent(y);
 out[69]=wait(2,pair,0,0);
 out[70]=wait(2,pair,0,0);
 out[71]=SetEvent(x);
 out[72]=wait(2,pair,1,0);
 out[73]=wait(2,pair,0,0);
 out[74]=ResetEvent(y);
 out[75]=wait(2,pair,0,0);
 out[76]=CloseHandle(x)&&CloseHandle(y);
 SetLastError(0);out[77]=SetEvent(x);out[78]=GetLastError();
 SetLastError(0);out[79]=WaitForSingleObject(y,0);out[80]=GetLastError();
 SetLastError(0);H u=narrow(0,1,0,a);
 out[81]=!!u;out[82]=GetLastError();
 SetLastError(0);H v=wide(0,0,1,name);
 out[83]=!!v&&v!=u;out[84]=GetLastError();
 out[85]=WaitForSingleObject(v,0);
 out[86]=SetEvent(u);
 out[87]=WaitForSingleObject(v,0);
 out[88]=WaitForSingleObject(u,0);
 out[89]=ResetEvent(v);
 out[90]=WaitForSingleObject(u,0);
 out[91]=CloseHandle(u);
 out[92]=SetEvent(v);
 out[93]=WaitForSingleObject(v,0);
 out[94]=CloseHandle(v);
 SetLastError(0);H z=wide(0,0,0,name);
 out[95]=!!z;out[96]=GetLastError();
 out[97]=WaitForSingleObject(z,0);
 out[98]=SetEvent(z);
 out[99]=WaitForSingleObject(z,0);
 out[100]=WaitForSingleObject(z,0);
 out[101]=CloseHandle(z);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


