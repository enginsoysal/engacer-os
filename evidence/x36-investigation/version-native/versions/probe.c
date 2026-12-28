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
typedef U (__stdcall *Profile)(void*);
typedef U (__stdcall *Legacy)(void);
static U out[672];
static U* volatile anchor=out;
static B input[128];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("KERNEL32.DLL");out[2]=!!dll;









 Legacy legacy=(Legacy)GetProcAddress(dll,"GetVersion");
 Profile ansi=(Profile)GetProcAddress(dll,"GetVersionExA");
 Profile wide=(Profile)GetProcAddress(dll,"GetVersionExW");
 out[3]=!!ansi&&!!wide&&!!legacy;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingVersion296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 out[8]=legacy();
 SetLastError(0);out[9]=ansi(0);out[10]=GetLastError();
 SetLastError(0);out[11]=wide(0);out[12]=GetLastError();
 for(U i=0;i<8;i++){
   U *buf=out+64+76*i;
   for(U j=0;j<304;j++)((B*)buf)[j]=input[(j+13*i+fresh)&127]|1;
   U n=(i&1)?276:148;
   if(i==2||i==3)n+=8;
   if(i==4||i==5)n--;
   if(i==6||i==7)n+=9;
   buf[2]=n;
   SetLastError(0);
   out[48+i]=(i&1)?wide(buf+2):ansi(buf+2);
   out[57+i%4]=i>=4?GetLastError():0;
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


