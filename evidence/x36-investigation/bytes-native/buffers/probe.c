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
typedef B *(__cdecl *Copy)(B*,const B*,H);
typedef B *(__cdecl *Set)(B*,int,H);
typedef int (__cdecl *Compare)(const B*,const B*,H);
#define N 8704
static U out[64+5*N/4];
static U* volatile anchor=out;
static B input[128],from[N],to[N];
static void snapshot(U i,B *b){for(U j=0;j<N;j++)((B*)(out+64))[N*i+j]=b[j];}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;









 Copy copy=(Copy)GetProcAddress(dll,"memcpy");
 Copy move=(Copy)GetProcAddress(dll,"memmove");
 Set set=(Set)GetProcAddress(dll,"memset");
 Compare cmp=(Compare)GetProcAddress(dll,"memcmp");
 out[3]=!!copy&&!!move&&!!set&&!!cmp;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"missingbytes296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<N;i++){from[i]=input[i&127]^(B)(i>>7)^fresh;to[i]=0x9c;}
 out[8]=copy(to+17,from+3,8317)==to+17;
 out[9]=cmp(from+3,to+17,8317);
 snapshot(0,to);
 out[10]=move(to+284,to+17,8201)==to+284;
 snapshot(1,to);
 out[11]=move(to+12,to+131,8431)==to+12;
 snapshot(2,to);
 out[12]=set(to+203,0x1e4,8361)==to+203;
 snapshot(3,to);
 out[13]=copy(to,from,0)==to;
 out[14]=move(to,from,0)==to;
 out[15]=set(to,0,0)==to;
 out[48]=cmp(to,from,0);
 out[49]=move(to+89,to+89,8256)==to+89;
 snapshot(4,to);
 to[0]=255;from[0]=1;
 out[50]=cmp(to,from,N)>0;
 out[51]=cmp(from,to,N)<0;
 for(U i=0;i<N;i++)to[i]=from[i];
 to[N-1]=127;from[N-1]=128;
 out[52]=cmp(to,from,N-1);
 out[53]=cmp(to,from,N)<0;
 out[54]=cmp(from,to,N)>0;
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


