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
typedef U (__stdcall *Protect)(H,H,U,U*);
static U out[160];
static U* volatile anchor=out;
static B input[128];
extern B __ImageBase[];
static void neg(Protect f,U i,H a,U size,U flags,U* slot){
 out[i+2]=0x1234cafe; SetLastError(0);
 out[i]=f(a,size,flags,slot?slot:out+i+2);out[i+1]=GetLastError();
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("kernel32.dll");out[2]=!!dll;










 Protect protect=(Protect)GetProcAddress(dll,"VirtualProtect");
 out[3]=!!protect;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"VirtualProtect_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 H base=(H)__ImageBase;
 volatile U *field=(volatile U*)(base+0x38);
 out[8]=base;out[9]=*field;out[10]=*(volatile W*)base;
 neg(protect,64,base,1,0x20,0);
 neg(protect,67,base,1,0x40,0);
 neg(protect,70,base+4095,2,4,0);
 neg(protect,73,base-1,2,4,0);
 neg(protect,76,base,1,4,(U*)field);
 neg(protect,79,base,1,4,(U*)1);
 out[11]=*field;
 out[12]=protect(base+0x38,4,4,&out[13]);
 if(out[12]){
  *field=out[16+fresh]^0x814fe302u;out[14]=*field;
  out[48]=protect(base,4096,2,out+49);
  if(out[48]){
   out[50]=*field;
   neg(protect,82,base,1,4,(U*)field);
   out[51]=protect(base,1,2,out+52);
   out[53]=*field;
  }
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


