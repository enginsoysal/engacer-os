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
typedef H (__stdcall *Section)(H,void*,U,U,U,const void*);
typedef P (__stdcall *Map)(H,U,U,U,H);
typedef U (__stdcall *Unmap)(P);
static U out[320];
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









 Section narrow=(Section)GetProcAddress(dll,"CreateFileMappingA");
 Section wide=(Section)GetProcAddress(dll,"CreateFileMappingW");
 Map view=(Map)GetProcAddress(dll,"MapViewOfFile");
 Unmap unmap=(Unmap)GetProcAddress(dll,"UnmapViewOfFile");
 out[3]=!!narrow&&!!wide&&!!view&&!!unmap;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"MissingMap296");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 for(U i=0;i<16;i++){name[i]=a[i]='A'+(input[i]&15); ((B*)(out+48))[i]=a[i];}
 SetLastError(0);out[8]=!!view(0,2,0,0,1);out[9]=GetLastError();
 SetLastError(0);out[10]=!!wide((H)-1,0,4,0,0,0);out[11]=GetLastError();
 for(U k=0;k<2;k++){
   U *r=out+64+k*120;
   SetLastError(0);
   H h=k?narrow((H)-1,0,4,0,131072,a):wide((H)-1,0,4,0,131072,0);
   r[0]=!!h;r[1]=GetLastError();
   if(!h)continue;
   SetLastError(0);H u=k?wide((H)-1,0,4,0,131072,name):h;
   r[2]=!!u&&(!k||h!=u);r[3]=GetLastError();
   if(!u)continue;
   SetLastError(0);r[4]=!!view(h,2,0,4096,4096);r[5]=GetLastError();
   SetLastError(0);r[6]=!!view(h,2,0,65536,65537);r[7]=GetLastError();
   P whole=view(h,2,0,0,0);P tail=view(u,2,0,65536,65536);
   r[8]=!!whole&&!!tail&&tail!=whole+65536;
   if(!r[8])continue;
   r[9]=!(((H)whole|(H)tail)&65535);
   for(U j=0;j<131072;j++)r[10]|=whole[j];
   r[11]=CloseHandle(h)&&(!k||CloseHandle(u));
   SetLastError(0);r[12]=!!view(h,2,0,0,0);r[13]=GetLastError();
   for(U j=0;j<128;j++)whole[65536+j*516]=input[j]^k^fresh;
   for(U j=0;j<128;j++)((B*)(r+24))[j]=tail[j*516];
   for(U j=0;j<128;j++)tail[65535-j*516]=input[j]^0x55;
   for(U j=0;j<128;j++)((B*)(r+56))[j]=whole[131071-j*516];
   r[14]=unmap(whole);
   SetLastError(0);r[15]=unmap(whole);r[16]=GetLastError();
   for(U j=0;j<128;j++)((B*)(r+88))[j]=tail[65535-j*516];
   r[17]=unmap(tail);
 }
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


