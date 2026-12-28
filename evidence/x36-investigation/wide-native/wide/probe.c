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
typedef W *(__cdecl *Sub)(const W*,const W*);
typedef H (__cdecl *Len)(const W*);
typedef int (__cdecl *Compare)(const W*,const W*);
static U out[160];
static U* volatile anchor=out;
static B input[128];
static _Alignas(4096) W from[4600],to[4600];
static W pair[]={0xd83d,0xde03,0}, low[]={0xde03,0}, miss[]={0xd83d,0xde04,0},empty[]={0},mark[]={0x2665,0};
static U pos(W*p){return p?(U)(p-from):0xffffffffu;}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("msvcrt.dll");out[2]=!!dll;









 Sub sub=(Sub)GetProcAddress(dll,"wcsstr");
 Len len=(Len)GetProcAddress(dll,"wcslen");
 Compare cmp=(Compare)GetProcAddress(dll,"wcscmp");
 out[3]=!!sub&&!!len&&!!cmp;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"missingwcs296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<4503;i++)from[i]=0x100+input[i&127]+(i>>7)+fresh;
 from[2046]=0xd83d;from[2047]=0xd83d;from[2048]=0xde03;
 from[4096]=0xf000;
 for(U i=0;i<=4503;i++)to[i]=from[i];
 to[4504]='X';from[4504]=0x2665;
 out[8]=(U)len(from);out[9]=(U)len(empty);
 out[10]=pos(sub(from,pair));out[11]=pos(sub(from,empty));
 out[12]=pos(sub(from,miss));out[13]=sub(empty,empty)==empty;
 out[14]=!sub(empty,pair);out[15]=pos(sub(from,low));
 out[48]=(U)len(pair);out[49]=(U)len(low);out[50]=pos(sub(from,mark));
 out[51]=cmp(from,to);out[52]=cmp(pair,miss)<0;
 out[53]=cmp(empty,pair)<0;out[54]=cmp(pair,low)<0;
 out[55]=cmp(low,pair)>0;
 to[4096]=0x7fff;
 out[57]=cmp(from,to)>0;out[58]=cmp(to,from)<0;
 out[59]=!(H)((H)from&4095);
 for(U i=0;i<64;i++){
   W needle[4];U j=64*i+input[i]%63;
   needle[0]=from[j];needle[1]=from[j+1];needle[2]=from[j+2];needle[3]=0;
   out[64+i]=pos(sub(from,needle));
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


