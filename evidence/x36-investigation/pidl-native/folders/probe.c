/* Independent Windows shell ABI probe. No CRT. */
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
static U out[1024];static U *volatile anchor=out;
static W path[300],scratch[300];
static _Alignas(8) B duplicate[1024];
static U (__stdcall *locate)(H,U,H*);
static U (__stdcall *resolve)(H,W*);
static U (__stdcall *folder)(H,U,H,U,W*);
static void (__stdcall *release)(H);
static void open_from(W*from,U i){
 U j=0;
 while(j<260&&from[j]){path[j]=from[j];++j;}
 if(!j||j==260)return;
 const W *end=L"\\challenge.bin";
 for(U k=0;k<15;k++)path[j+k]=end[k];
 H file=CreateFileW(path,0x80000000,1,0,3,0,0);
 out[i]=file!=(H)-1;
 if(out[i]){out[i+1]=ReadFile(file,out+i+4,128,out+i+2,0);out[i+3]=CloseHandle(file);}
}
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H dll=LoadLibraryA("SHELL32.dll"),ole=LoadLibraryA("ole32.dll");out[2]=!!dll;out[4]=!!ole;
 locate=(void*)GetProcAddress(dll,"SHGetSpecialFolderLocation");
 resolve=(void*)GetProcAddress(dll,"SHGetPathFromIDListW");
 folder=(void*)GetProcAddress(dll,"SHGetFolderPathW");
 release=(void*)GetProcAddress(ole,"CoTaskMemFree");
 out[3]=locate&&resolve&&folder&&release;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"UnknownPidlOperation");out[7]=GetLastError();
 if(!out[3])goto done;
 H original=0;
 out[8]=locate(0,5,&original);out[9]=!!original;
 if(out[8]||!original)goto done;
 U cb=*(W*)original;out[10]=cb;
 if(cb<3||cb>1022)goto done;
 for(U i=0;i<cb+2;++i){duplicate[i]=((B*)original)[i];((B*)(out+736))[i]=duplicate[i];}
 out[11]=duplicate[cb]|((U)duplicate[cb+1]<<8);
 out[12]=resolve(original,(W*)(out+32));
 release(original);
 out[13]=resolve((H)duplicate,(W*)(out+164));
 out[14]=folder(0,5,0,0,(W*)(out+296));
 open_from((W*)(out+32),432);
 open_from((W*)(out+164),472);
 open_from((W*)(out+296),512);
 duplicate[0]=1;duplicate[1]=0;
 out[15]=resolve((H)duplicate,scratch);
 out[16]=resolve(0,scratch);
 H bad=0;
 out[17]=locate(0,0x7f,&bad);out[18]=!!bad;
 out[19]=folder(0,0x7f,0,0,scratch);
 out[20]=folder(0,5,123,0,scratch);
 out[21]=locate(0,5,0);
 release(0);
 H previous=0,lastB=0;
 for(unsigned i=0;i<192;i++){
   H a=0,b=0;
   if(locate(0,5,&a)||!a||locate(0,5,&b)||!b||a==b)break;
   if(i&&(previous==a||previous==b||lastB==a||lastB==b))out[23]++;lastB=b;
   previous=a;
   release(a);
   if(!resolve(b,scratch))break;
   U n=0;
   for(;n<260&&scratch[n]==((W*)(out+32))[n];n++)if(!scratch[n])break;
   if(n==260||scratch[n])break;
   release(b);out[22]++;
 }
 done:
 out[24]=FreeLibrary(ole);out[25]=FreeLibrary(dll);
 U n=0;H file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}
