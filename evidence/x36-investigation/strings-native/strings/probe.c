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
typedef B *(__cdecl *Sub)(const B*,const B*);
typedef B *(__cdecl *Find)(const B*,int);
typedef H (__cdecl *Len)(const B*);
typedef int (__cdecl *Compare)(const B*,const B*);
typedef int (__cdecl *Limit)(const B*,const B*,H);
static U out[512];
static U* volatile anchor=out;
static B input[128];
static _Alignas(4096) B from[9000],to[9000];
static B phrase[]="aaaab", miss[]="aaaca",empty[]="";
static U pos(B*p){return p?(U)(p-from):0xffffffffu;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;









 Sub sub=(Sub)GetProcAddress(dll,"strstr");
 Find find=(Find)GetProcAddress(dll,"strchr");
 Find last=(Find)GetProcAddress(dll,"strrchr");
 Len len=(Len)GetProcAddress(dll,"strlen");
 Compare cmp=(Compare)GetProcAddress(dll,"strcmp");
 Limit limit=(Limit)GetProcAddress(dll,"strncmp");
 out[3]=!!sub&&!!find&&!!last&&!!len&&!!cmp&&!!limit;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"missingstr296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<8503;i++)from[i]=0x80+((input[i&127]+i+fresh)&0x7f);
 for(U i=4084;i<=4098;i++)from[i]='a';
 from[4099]='b';from[8499]='b';
 for(U i=0;i<=8503;i++)to[i]=from[i];
 to[8504]='X';from[8504]='Y';
 out[8]=(U)len(from);out[9]=(U)len(empty);
 out[10]=pos(sub(from,phrase));out[11]=pos(sub(from,empty));
 out[12]=pos(sub(from,miss));out[13]=sub(empty,empty)==empty;
 out[14]=!sub(empty,phrase);out[15]=pos(find(from,'b'));
 out[48]=pos(last(from,'b'));out[49]=pos(find(from,0));out[50]=pos(last(from,0));
 out[51]=pos(find(from,'Y'));out[52]=pos(last(from,'Y'));
 out[53]=cmp(from,to);out[54]=limit(from,to,8999);
 out[55]=cmp(empty,from)<0;
 to[8192]=127;
 out[57]=cmp(from,to)>0;out[58]=cmp(to,from)<0;
 out[59]=limit(from,to,8192);out[60]=limit(from,to,8193)>0;
 out[61]=limit(to,from,8193)<0;out[62]=limit(phrase,empty,0);
 out[63]=!(H)((H)from&4095);
 for(U i=0;i<128;i++){
   out[64+i]=pos(find(from,128+i));out[192+i]=pos(last(from,128+i));
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


