/* Typed Win32 adapters for the interpreter. All handle translation lives
 * inside this process. No PE32 argument is converted to a host pointer. */
#include "interpret36.h"
typedef struct handle36 {struct handle36 *next;HANDLE value;unsigned token;} handle36;
static handle36 *handles36;
static unsigned serial36;
static HANDLE expand36(unsigned token){
 if(!token||token==UINT32_MAX)return token?UINT64_MAX:0;
 for(handle36 *h=handles36;h;h=h->next)if(h->token==token)return h->value;
 return 0;
}
static unsigned shrink36(HANDLE value){
 if(!value||value==UINT64_MAX)return (unsigned)value;
 for(handle36 *h=handles36;h;h=h->next)if(h->value==value)return h->token;
 if(serial36==0x0fffffffu)return 0;
 handle36 *h=calloc8(1,sizeof(*h));if(!h)return 0;
 h->next=handles36;h->value=value;h->token=0x30000000u+(++serial36);
 handles36=h;return h->token;
}
static void forget36(unsigned token){
 handle36 **slot=&handles36;
 while(*slot){
  handle36 *h=*slot;
  if(h->token==token){*slot=h->next;free8(h);break;}
  slot=&h->next;
 }
}
static void *terminated36(interp36 *p,unsigned addr,unsigned wide){
 unsigned width=1+wide;
 if(!addr)return 0;
 for(unsigned i=0;i<=(UINT32_MAX-addr)/width;i++){
  void *q=span36(p,addr+i*width,width,0);
  if(!q)return 0;
  if(wide?!win_pe32_u161410(q):!*(uint8_t*)q)return span36(p,addr,(i+1)*width,0);
 }
 return 0;
}
#define FUNCTIONS36(X) \
 X(FormatMessageW,7) X(FormatMessageA,7) X(GetSystemDirectoryW,2) \
 X(GetTempPathW,2) X(GetTempPathA,2) X(GetCurrentDirectoryW,2) X(GetCurrentDirectoryA,2) \
 X(SetCurrentDirectoryW,1) X(SetCurrentDirectoryA,1) X(GetFileAttributesW,1) X(GetFileAttributesA,1) \
 X(SetFileAttributesW,2) X(SetFileAttributesA,2) X(CreateDirectoryW,2) X(CreateDirectoryA,2) \
 X(RemoveDirectoryW,1) X(RemoveDirectoryA,1) X(DeleteFileW,1) X(DeleteFileA,1) \
 X(CreateFileW,7) X(CreateFileA,7) X(FindFirstFileW,2) X(FindFirstFileA,2) \
 X(FindNextFileW,2) X(FindNextFileA,2) X(FindClose,1) X(CloseHandle,1) \
 X(ReadFile,5) X(WriteFile,5) X(GetFileSize,2) X(SetFilePointer,4) X(SetEndOfFile,1) \
 X(GetFileInformationByHandle,2) X(SetFileTime,4) X(GetStdHandle,1) X(GetCurrentProcess,0) \
 X(GetProcessAffinityMask,3) X(GetSystemInfo,1) X(GlobalMemoryStatus,1) X(GetVersionExA,1) \
 X(WaitForMultipleObjects,4) X(WaitForSingleObject,2) X(SetEvent,1) X(ResetEvent,1) \
 X(CreateEventA,4) X(Sleep,1) X(InterlockedExchange,2) \
 X(GetCommandLineW,0) X(GetCommandLineA,0) X(GetStartupInfoA,1) X(GetStartupInfoW,1) \
 X(CreateProcessA,10) X(CreateProcessW,10) X(GetExitCodeProcess,2) \
 X(CreateFileMappingA,6) X(MapViewOfFile,5) X(UnmapViewOfFile,1) X(VirtualAlloc,4) X(VirtualFree,3)
#define ID36(f,n) CALL36_##f,
enum {NONE36,FUNCTIONS36(ID36) END36};
#define ROW36(f,n) {#f,n},
static const struct {const char *name;unsigned words;} signatures36[]={{"",0},FUNCTIONS36(ROW36)};
#undef ID36
#undef ROW36
#undef FUNCTIONS36
unsigned signature36(const char *name){
 for(unsigned i=1;i<END36;i++)if(equal8(name,signatures36[i].name))return i;
 return 0;
}
#define C36(x) CALL36_##x
unsigned files36(interp36 *p,unsigned op){
 if(!op||op>=END36)return 50;
 unsigned n=signatures36[op].words,a[11]={0},r=0;
 for(unsigned i=1;i<=n;i++)if(load_word36(p,i,&a[i]))return 998;
 HANDLE h=expand36(a[1]),out=0;
 const char *name=signatures36[op].name;
 unsigned wide=name[len8(name)-1]=='W';
 void *str=0,*buf=0;
 if(op>=C36(SetCurrentDirectoryW)&&op<=C36(FindFirstFileA)){
  str=terminated36(p,a[1],wide);
  if(!str)return 998;
 }
 switch(op){
 case C36(FormatMessageW):case C36(FormatMessageA):{
  if(a[2]||a[7]||a[6]>INT32_MAX)return 50;
  unsigned alloc=a[1]&256;
  void *dst=span36(p,a[5],alloc?4:a[6]<<wide,1),*tmp=0;
  if(!dst)return 998;
  r=wide?(unsigned)f_FormatMessageW(a[1],0,a[3],a[4],alloc?&tmp:dst,a[6],0):
         f_FormatMessageA(a[1],0,a[3],a[4],alloc?&tmp:dst,a[6],0);
  if(alloc&&r){
   unsigned bytes=(r+1)<<wide,cap=a[6]<<wide;
   unsigned block=allocate36(p,cap>bytes?cap:bytes,1);
   if(block){memcpy(span36(p,block,bytes,1),tmp,bytes);memcpy(dst,&block,4);}
   else{last8(8);r=0;}
   f_LocalFree(tmp);
  }
  break;
 }
 case C36(GetSystemDirectoryW):
  if(a[2]>INT32_MAX)return 87;
  buf=span36(p,a[1],a[2]*2,1);if(a[2]&&!buf)return 998;
  r=f_GetSystemDirectoryW(buf,a[2]);break;
 case C36(GetTempPathW):case C36(GetTempPathA):
 case C36(GetCurrentDirectoryW):case C36(GetCurrentDirectoryA):
  if(a[1]>INT32_MAX)return 87;
  buf=span36(p,a[2],a[1]<<wide,1);if(a[1]&&!buf)return 998;
  if(op<=C36(GetTempPathA))r=wide?f_GetTempPathW(a[1],buf):f_GetTempPathA(a[1],buf);
  else r=wide?f_GetCurrentDirectoryW(a[1],buf):f_GetCurrentDirectoryA(a[1],buf);
  break;
 case C36(SetCurrentDirectoryW):case C36(SetCurrentDirectoryA):
  r=wide?f_SetCurrentDirectoryW(str):f_SetCurrentDirectoryA(str);break;
 case C36(GetFileAttributesW):case C36(GetFileAttributesA):
  r=wide?f_GetFileAttributesW(str):f_GetFileAttributesA(str);break;
 case C36(SetFileAttributesA):case C36(SetFileAttributesW):
 case C36(CreateDirectoryA):case C36(CreateDirectoryW):
 case C36(RemoveDirectoryA):case C36(RemoveDirectoryW):
 case C36(DeleteFileA):case C36(DeleteFileW):{
  WCHAR path[512];
  if(!wide){if(!f_MultiByteToWideChar(0,0,str,-1,path,512))break;str=path;}
  if(op<=C36(SetFileAttributesA))r=f_SetFileAttributesW(str,a[2]);
  else if(op<=C36(CreateDirectoryA)){if(a[2])return 50;r=f_CreateDirectoryW(str,0);}
  else if(op<=C36(RemoveDirectoryA))r=f_RemoveDirectoryW(str);
  else r=f_DeleteFileW(str);
  break;
 }
 case C36(CreateFileW):case C36(CreateFileA):
  if(a[4]||a[7])return 50;
  out=wide?f_CreateFileW(str,a[2],a[3],0,a[5],a[6],0):f_CreateFileA(str,a[2],a[3],0,a[5],a[6],0);break;
 case C36(FindFirstFileW):case C36(FindFirstFileA):
 case C36(FindNextFileW):case C36(FindNextFileA):
  buf=span36(p,a[2],wide?592:320,1);if(!buf)return 998;
  if(str)out=wide?f_FindFirstFileW(str,buf):f_FindFirstFileA(str,buf);
  else r=wide?f_FindNextFileW(h,buf):f_FindNextFileA(h,buf);
  break;
 case C36(CloseHandle):case C36(FindClose):
  r=op==C36(FindClose)?f_FindClose(h):f_CloseHandle(h);if(r)forget36(a[1]);break;
 case C36(ReadFile):case C36(WriteFile):{
  if(a[5])return 50;
  unsigned *done=span36(p,a[4],4,1);
  buf=span36(p,a[2],a[3],op==C36(ReadFile));
  if(!done||(a[3]&&!buf))return 998;
  r=op==C36(ReadFile)?f_ReadFile(h,buf,a[3],done,0):f_WriteFile(h,buf,a[3],done,0);break;
 }
 case C36(GetFileSize):case C36(SetFilePointer):{
  unsigned high=a[op==C36(GetFileSize)?2:3];
  buf=span36(p,high,4,1);if(high&&!buf)return 998;
  r=op==C36(GetFileSize)?f_GetFileSize(h,buf):f_SetFilePointer(h,(int)a[2],buf,a[4]);break;
 }
 case C36(SetEndOfFile):r=f_SetEndOfFile(h);break;
 case C36(GetFileInformationByHandle):
  buf=span36(p,a[2],52,1);if(!buf)return 998;
  r=f_GetFileInformationByHandle(h,buf);break;
 case C36(SetFileTime):{
  FILETIME *times[3];
  for(unsigned i=0;i<3;i++){times[i]=span36(p,a[i+2],8,0);if(a[i+2]&&!times[i])return 998;}
  r=f_SetFileTime(h,times[0],times[1],times[2]);break;
 }
 case C36(GetStdHandle):out=f_GetStdHandle((int)a[1]);break;
 case C36(GetCurrentProcess):out=f_GetCurrentProcess();break;
 case C36(GetProcessAffinityMask):{
  uint64_t x,y;
  void *first=span36(p,a[2],4,1),*second=span36(p,a[3],4,1);
  if(!first||!second)return 998;
  r=f_GetProcessAffinityMask(h,&x,&y);
  if(r){memcpy(first,&x,4);memcpy(second,&y,4);}
  break;
 }
 case C36(GetSystemInfo):{
  uint32_t data[9]={0};uint64_t info[6]={0};
  buf=span36(p,a[1],36,1);if(!buf)return 998;
  f_GetSystemInfo(info);
  data[1]=(unsigned)(info[0]>>32);data[2]=65536;data[3]=0xfffdffff;
  data[4]=(unsigned)info[3];data[5]=(unsigned)info[4];data[6]=586;
  data[7]=(unsigned)info[5];data[8]=(unsigned)(info[5]>>32);
  memcpy(buf,data,36);break;
 }
 case C36(GlobalMemoryStatus):{
  uint64_t info[8]={64};unsigned data[8]={32};
  buf=span36(p,a[1],32,1);if(!buf)return 998;
  if(!f_GlobalMemoryStatusEx(info))return 50;
  data[1]=(unsigned)(info[0]>>32);
  for(unsigned i=2;i<8;i++)data[i]=info[i-1]>UINT32_MAX?UINT32_MAX:(unsigned)info[i-1];
  memcpy(buf,data,32);break;
 }
 case C36(GetVersionExA):
  buf=span36(p,a[1],4,0);if(!buf)return 998;
  r=win_pe32_u321410(buf);if(r!=148&&r!=156)return 87;
  buf=span36(p,a[1],r,1);if(!buf)return 998;
  r=f_GetVersionExA(buf);break;
 case C36(WaitForMultipleObjects):{
  HANDLE list[64];
  if(!a[1]||a[1]>64)return 87;
  uint8_t *v=span36(p,a[2],a[1]*4,0);if(!v)return 998;
  for(unsigned i=0;i<a[1];i++)list[i]=expand36(win_pe32_u321410(v+i*4));
  r=f_WaitForMultipleObjects(a[1],list,a[3],a[4]);break;
 }
 case C36(WaitForSingleObject):r=f_WaitForSingleObject(h,a[2]);break;
 case C36(SetEvent):r=f_SetEvent(h);break;
 case C36(ResetEvent):r=f_ResetEvent(h);break;
 case C36(CreateEventA):
  if(a[1])return 50;
  str=terminated36(p,a[4],0);if(a[4]&&!str)return 998;
  out=f_CreateEventA(0,a[2],a[3],str);break;
 case C36(Sleep):f_Sleep(a[1]);break;
 case C36(InterlockedExchange):
  buf=span36(p,a[1],4,1);if(!buf||(a[1]&3))return 998;
  r=__atomic_exchange_n((unsigned*)buf,a[2],__ATOMIC_SEQ_CST);break;
 case C36(GetCommandLineW):case C36(GetCommandLineA):{
  static unsigned saved[2];
  if(!saved[wide]){
   void *src=wide?(void*)f_GetCommandLineW():(void*)f_GetCommandLineA();
   unsigned bytes=wide?(wlen8(src)+1)*2:len8(src)+1;
   saved[wide]=allocate36(p,bytes,3);if(!saved[wide])return 8;
   memcpy(span36(p,saved[wide],bytes,1),src,bytes);
  }
  r=saved[wide];break;
 }
 case C36(GetStartupInfoA):case C36(GetStartupInfoW):{
  buf=span36(p,a[1],68,1);if(!buf)return 998;
  startup142 start={0};f_GetStartupInfoA(&start);
  unsigned v[17]={68};v[11]=start.flags;v[12]=start.show;
  v[14]=shrink36(start.input);v[15]=shrink36(start.output);v[16]=shrink36(start.error);
  if((start.input&&!v[14])||(start.output&&!v[15])||(start.error&&!v[16]))return 8;
  memcpy(buf,v,68);break;
 }
 case C36(CreateProcessA):case C36(CreateProcessW):{
  if(a[3]||a[4]||a[7])return 50;
  void *app=terminated36(p,a[1],wide),*cmd=terminated36(p,a[2],wide),*dir=terminated36(p,a[8],wide);
  void *si=span36(p,a[9],68,0),*pi=span36(p,a[10],16,1);
  if(!si||!pi||(a[1]&&!app)||(a[2]&&!cmd)||(a[8]&&!dir))return 998;
  unsigned v[17];memcpy(v,si,68);
  if(v[0]!=68||v[1]||v[2]||v[3]||v[13]||(v[12]>>16))return 50;
  startup142 startup={.size=sizeof(startup142),.flags=v[11],.show=(uint16_t)v[12],
   .input=expand36(v[14]),.output=expand36(v[15]),.error=expand36(v[16])};
  w8_process_result child={0};
  r=wide?f_CreateProcessW(app,cmd,0,0,a[5],a[6],0,dir,&startup,&child):
         f_CreateProcessA(app,cmd,0,0,a[5],a[6],0,dir,&startup,&child);
  if(r){
   unsigned ids[4]={shrink36(child.process),shrink36(child.thread),child.process_id,child.thread_id};
   if(!ids[0]||!ids[1]){
    forget36(ids[0]);forget36(ids[1]);f_CloseHandle(child.thread);f_CloseHandle(child.process);
    return 8;
   }
   memcpy(pi,ids,sizeof(ids));
  }
  break;
 }
 case C36(GetExitCodeProcess):
  buf=span36(p,a[2],4,1);if(!buf)return 998;
  r=f_GetExitCodeProcess(h,buf);break;
 case C36(CreateFileMappingA):
  if(a[2])return 50;
  str=terminated36(p,a[6],0);if(a[6]&&!str)return 998;
  out=f_CreateFileMappingA(h,0,a[3],a[4],a[5],str);break;
 case C36(MapViewOfFile):{
  if(a[2]!=4&&a[2]!=2&&a[2]!=6)return 50;
  wmap_view146 request={.handle=h,.access=a[2],.offset=((uint64_t)a[3]<<32)|a[4],.bytes=a[5]};
  wmap_result146 result={0};
  int64_t status=(int64_t)sys8(W8_SYS_MAPPING146,WMAP_VIEW146,(uintptr_t)&request,(uintptr_t)&result,0,0);
  if(status<0){last8((unsigned)-status);break;}
  if(result.bytes<=UINT32_MAX)r=view36(p,(void*)(uintptr_t)result.handle,(unsigned)result.bytes,!!(a[2]&2));
  if(!r){f_UnmapViewOfFile((void*)(uintptr_t)result.handle);last8(8);}
  break;
 }
 case C36(UnmapViewOfFile):
  buf=unview36(p,a[1]);if(!buf){last8(487);break;}
  r=f_UnmapViewOfFile(buf);
  if(r&&!release36(p,a[1],0))return 998;
  break;
 case C36(VirtualAlloc):{
  if(a[1]||!a[2]||a[2]>UINT32_MAX-4095||(a[3]!=0x3000&&a[3]!=0x1000)||a[4]!=4)return 50;
  unsigned bytes=(a[2]+4095)&~4095u;
  void *memory=f_VirtualAlloc(0,bytes,a[3],4);if(!memory)break;
  r=view36(p,memory,bytes,1);
  if(!r){f_VirtualFree(memory,0,0x8000);last8(8);}
  break;
 }
 case C36(VirtualFree):
  if(a[2]||a[3]!=0x8000)return 50;
  buf=unview36(p,a[1]);if(!buf){last8(487);break;}
  r=f_VirtualFree(buf,0,0x8000);
  if(r&&!release36(p,a[1],0))return 998;
  break;
 default:return 50;
 }
 if(out){
  r=shrink36(out);
  if(!r){
   if(op==C36(FindFirstFileW)||op==C36(FindFirstFileA))f_FindClose(out);
   else if(op!=C36(GetStdHandle)&&op!=C36(GetCurrentProcess))f_CloseHandle(out);
   return 8;
  }
 }
 return return36(p,n,r);
}
#undef C36
