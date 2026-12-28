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
typedef B *(__cdecl *Byte)(B*,const B*);
typedef B *(__cdecl *ByteN)(B*,const B*,H);
typedef W *(__cdecl *Wide)(W*,const W*);
typedef W *(__cdecl *WideN)(W*,const W*,H);
#define N 4608
static U out[64+12*N/4];
static U* volatile anchor=out;
static B input[128];
static _Alignas(4096) B source[N],dest[N];
static _Alignas(4096) W sourceW[N/2],destW[N/2];
static void snap(U k){
 for(U i=0;i<N;i++){
   ((B*)(out+64))[(2*k)*N+i]=dest[i];
   ((B*)(out+64))[(2*k+1)*N+i]=((B*)destW)[i];
 }
}
static void reset(void){for(U i=0;i<N;i++){dest[i]=0x5a;((B*)destW)[i]=0x5a;}}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;









 Byte copy=(Byte)GetProcAddress(dll,"strcpy");
 Byte cat=(Byte)GetProcAddress(dll,"strcat");
 ByteN trunc=(ByteN)GetProcAddress(dll,"strncpy");
 Wide wcopy=(Wide)GetProcAddress(dll,"wcscpy");
 Wide wcat=(Wide)GetProcAddress(dll,"wcscat");
 WideN wtrunc=(WideN)GetProcAddress(dll,"wcsncpy");
 out[3]=!!copy&&!!cat&&!!trunc&&!!wcopy&&!!wcat&&!!wtrunc;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"missingcopy296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<4201;i++)source[i]=128+((input[i&127]+i+fresh)&127);
 for(U i=0;i<2103;i++)sourceW[i]=256+input[i&127]+i+fresh;
 sourceW[2047]=0xd83d;sourceW[2048]=0xde03;
 B *b=dest+7;
 W *v=destW+5;
 reset();
 out[8]=copy(b,source)==b;
 out[9]=wcopy(v,sourceW)==v;snap(0);
 out[10]=cat(b,source+4000)==b;
 out[11]=wcat(v,sourceW+2000)==v;snap(1);
 reset();
 out[12]=trunc(b,source,4100)==b;
 out[13]=wtrunc(v,sourceW,2048)==v;snap(2);
 reset();
 out[14]=trunc(b,source,4420)==b;
 out[15]=wtrunc(v,sourceW,2220)==v;snap(3);
 reset();
 out[48]=trunc(b,source,0)==b;
 out[49]=wtrunc(v,sourceW,0)==v;snap(4);
 out[50]=trunc(b,source,4201)==b;
 out[51]=wtrunc(v,sourceW,2103)==v;snap(5);
 out[52]=!(((H)source|(H)sourceW|(H)dest|(H)destW)&4095);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


