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
typedef P (__stdcall *Alloc)(U,H);
typedef P (__stdcall *Free)(P);
static U out[64+2400*3];
static U* volatile anchor=out;
static B *record=(B*)(out+64);
static B input[128];
static void address(U i,P p){
 out[i]=(U)(H)p;
#ifdef _WIN64
 out[i+1]=(U)((H)p>>32);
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
 Alloc get=(Alloc)GetProcAddress(dll,"LocalAlloc");
 Free drop=(Free)GetProcAddress(dll,"LocalFree");
 out[3]=!!get;out[4]=!!drop;out[5]=fresh;
 SetLastError(0);
 out[6]=!!GetProcAddress(dll,"MissingLocalExport8736");
 out[7]=GetLastError();
 if(!get||!drop)goto done;
 U size=8193+input[fresh];
 U side=257+input[2+fresh];
 out[8]=size;out[9]=side;
 P a=get(0,size);address(10,a);
 P b=get(0,side);address(12,b);
 if(!a||!b)goto done;
 for(U i=0;i<size;i++)a[i]=(B)(1+((input[i%128]+i+fresh)%255));
 for(U i=0;i<side;i++)b[i]=(B)(input[127-(i%128)]^i^fresh);
 SetLastError(0);P q=drop(a+1);out[16]=GetLastError();address(14,q);
 for(U i=0;i<size;i++)record[i]=a[i];
 address(17,drop(a));
 SetLastError(0);q=drop(a);out[21]=GetLastError();address(19,q);
 P c=get(0x40,size);address(22,c);
 if(!c)goto done;
 for(U i=0;i<size;i++)record[9600+i]=c[i];
 for(U i=0;i<size;i++)c[i]=(B)(input[(i*7)%128]^i^fresh);
 for(U i=0;i<size;i++)record[19200+i]=c[i];
 address(24,drop(c));
 address(26,drop(0));
 SetLastError(0);q=get(2,32);out[30]=GetLastError();address(28,q);
 for(U i=0;i<side;i++)record[19200+8500+i]=b[i];
 address(31,drop(b));
 P left=get(0,89),right=get(0,89);
 address(35,left);address(37,right);
 if(!left||!right)goto done;
 for(U i=0;i<89;i++){left[i]=0x99;right[i]=(B)(input[i]^fresh);}
 address(39,drop(left));
 P again=get(0x40,89);address(41,again);
 if(!again)goto done;
 for(U i=0;i<89;i++){
    record[19200+9200+i]=again[i];
    record[19200+9300+i]=right[i];
 }
 address(43,drop(again));address(45,drop(right));out[33]=1;
 done:
 out[34]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
