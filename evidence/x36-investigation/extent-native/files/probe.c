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
typedef U (__stdcall *Seek)(H,int,U*,U);
typedef U (__stdcall *Size)(H,U*);
static U out[256];
static U* volatile anchor=out;
static B input[128];
#define TOTAL (((sizeof(H)==4?70u:10u)<<20)+123u)
#define STEP ((1u<<18)-17u)
#define PATH DOC L"spill.bin"
static B block[STEP];
static B sample[128];
void entry(void){
 anchor[0]=sizeof(H)*8;out[1]=GetCurrentProcessId();
 H old=CreateFileW(DOC L"report.bin",0x80000000,1,0,3,0,0);
 U fresh=old!=(H)-1;
 if(fresh)CloseHandle(old);
 H file=CreateFileW(DOC L"challenge.bin",0x80000000,1,0,3,0,0);U n=0;
 if(!ReadFile(file,input,sizeof(input),&n,0)||n!=sizeof(input)||!CloseHandle(file))ExitProcess(57);
 H dll=LoadLibraryA("kernel32.dll");out[2]=!!dll;










 Seek seek=(Seek)GetProcAddress(dll,"SetFilePointer");
 Size size=(Size)GetProcAddress(dll,"GetFileSize");
 out[3]=seek&&size;out[5]=fresh;
 SetLastError(0);out[6]=!!GetProcAddress(dll,"GetFileSize_missing");out[7]=GetLastError();
 if(!out[3])goto done;
 for(U i=0;i<128;i++)((B*)(out+16))[i]=input[i];
 file=CreateFileW(PATH,0xc0000000,0,0,fresh?3:1,0,0);
 out[8]=file!=(H)-1;
 if(!out[8]){out[15]=GetLastError();goto done;}
 out[9]=size(file,0);
 if(!fresh){
  for(U i=0;i<STEP;i++)block[i]=input[i%128];
  for(U j=0,offset=0;offset<TOTAL;j++){
   U len=TOTAL-offset;if(len>STEP)len=STEP;
   U marker=out[16+j%32]^((j+1)*0x9e3779b9u);
   for(U k=0;k<4;k++)block[k]=(B)(marker>>(k*8));
   if(!WriteFile(file,block,len,&n,0)||n!=len){out[15]=GetLastError();break;}
   out[10]++;offset+=len;out[11]=offset;
  }
 }else{
  for(U j=0;j<(sizeof(H)==4?2u:1u);j++){
   U pos=((j?64u:8u)<<20)-53u;
   if(seek(file,pos,0,0)!=pos||!WriteFile(file,input+1,119,&n,0)||n!=119){out[15]=GetLastError();break;}
   out[10]++;out[11]+=n;
  }
 }
 out[12]=size(file,0);out[13]=CloseHandle(file);
 file=CreateFileW(PATH,0x80000000,1,0,3,0,0);
 out[14]=file!=(H)-1;
 if(!out[14]){out[15]=GetLastError();goto done;}
 out[48]=size(file,0);
 SetLastError(0);out[49]=WriteFile(file,input,32,&n,0);out[50]=GetLastError();
 out[51]=seek(file,0,0,1);
 for(U j=0;j<4;j++){
  U pos=j==0?0:j==1?(8u<<20)-58u:j==2?(sizeof(H)==4?(64u<<20)-58u:STEP-20):TOTAL-128;
  if(seek(file,pos,0,0)!=pos||!ReadFile(file,sample,128,&n,0)||n!=128){out[15]=GetLastError();break;}
  for(U k=0;k<128;k++)((B*)(out+64))[j*128+k]=sample[k];
  out[52]++;
 }
 out[53]=CloseHandle(file);
 done:
 out[56]=FreeLibrary(dll);
 file=CreateFileW(fresh?DOC L"restart.bin":DOC L"report.bin",0x40000000,0,0,1,0,0);
 if(!WriteFile(file,out,sizeof out,&n,0)||n!=sizeof out||!CloseHandle(file))ExitProcess(83);
 WriteFile(GetStdHandle(-11),fresh?"second report\n":"first report\n",fresh?14:13,&n,0);
 ExitProcess(0);
}


