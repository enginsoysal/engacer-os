/* Interpreter-side handles are indices. Never return an AMD64 address to
 * a PE32 program or use an untrusted x86 value as a native pointer. */
#include "runtime.h"
#include "interpret36.h"
#include "providers145.inc"
extern unsigned signature36(const char *);
extern unsigned files36(interp36*,unsigned);
extern HANDLE load_module36(const char *);
extern unsigned unload_module36(HANDLE);
extern void *procedure36(HANDLE,const char *);
static struct {HANDLE module;unsigned refs;} libraries36[PROVIDERS145];
long long emu_time36(long long *t){
 long long seconds=(long long)(sys8(W8_SYS_TIME,0,0,0,0,0)/1000);
 if(t)*t=seconds;
 return seconds;
}
size_t emu_strlen36(const char *s){return len8(s);}
NORETURN void emu_abort36(void){exit8(13);}
static unsigned source36(void *ctx,unsigned off,void *dst,unsigned n){
 int f=*(int*)ctx;
 return seek8(f,off,0)!=off||read8(f,dst,n)!=(int)n;
}
static unsigned library36(const char *s){
 if(!case8(s,"kernelbase.dll"))return 1;
 for(unsigned i=1;i<PROVIDERS145;i++)if(!case8(s,provider_names145[i]))return i;
 return 0;
}
static unsigned shape36(unsigned lib,const char *s){
 if(lib!=1)return 0;
 static const char *const names[]={"GetCurrentProcessId","GetCurrentThreadId","GetTickCount",
  "GetACP","GetOEMCP","AreFileApisANSI","GetLastError","SetLastError","ExitProcess",
  "LoadLibraryA","LoadLibraryW","GetProcAddress","FreeLibrary","SetFileApisToOEM",
  "InitializeCriticalSection","EnterCriticalSection","TryEnterCriticalSection",
  "LeaveCriticalSection","DeleteCriticalSection","MultiByteToWideChar","WideCharToMultiByte","GetModuleFileNameW","GetModuleFileNameA",
  "LocalAlloc","LocalFree","LocalSize","GetProcessHeap","HeapAlloc","HeapFree","HeapSize",
  "HeapReAlloc","GetModuleHandleA","GetModuleHandleW","lstrlenA","lstrlenW","RaiseException"};
 for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++)if(equal8(names[i],s))return i+1;
 return 0;
}
typedef struct lock36 {
 struct lock36 *next;
 unsigned address;
 struct {uint64_t debug;int32_t lock,depth;uint64_t owner,semaphore,spin;} native;
} lock36;
static lock36 *locks36;
static unsigned sync36(interp36 *p,unsigned op,unsigned address,void *fn){
 void *target=span36(p,address,24,1);
 if(!target||(address&3))return 998;
 lock36 **link=&locks36;
 while(*link&&(*link)->address!=address){
  unsigned other=(*link)->address;
  if(other<address+24&&address<other+24)return 87;
  link=&(*link)->next;
 }
 if(op==15){
  if(*link)return 87;
  *link=calloc8(1,sizeof(lock36));
  if(!*link)return 8;
  (*link)->address=address;
 }
 lock36 *l=*link;
 if(!l||(op==18&&l->native.depth<=0)||(op==19&&l->native.depth))return 87;
 unsigned value=0;
 if(op==17)value=((int (MS *)(void*))fn)(&l->native);
 else ((void (MS *)(void*))fn)(&l->native);
 unsigned data[6]={0,(unsigned)l->native.lock,(unsigned)l->native.depth,(unsigned)l->native.owner,0,0};
 memcpy(target,data,sizeof(data));
 if(op==19){*link=l->next;free8(l);}
 return return36(p,1,value);
}
static unsigned convert36(interp36 *p,unsigned wide,void *fn){
 unsigned a[9]={0},nargs=wide?8:6;
 for(unsigned i=1;i<=nargs;i++)if(load_word36(p,i,&a[i]))return 998;
 unsigned n=a[4],cap=a[6];
 if(n==UINT32_MAX){
  n=0;
  for(;;){
   if(n>=(UINT32_MAX-a[3])/(1u<<wide))return 998;
   void *unit=span36(p,a[3]+(n<<wide),1u<<wide,0);
   if(!unit)return 998;
   ++n;
   if(wide?!win_pe32_u161410(unit):!*(uint8_t*)unit)break;
  }
 }
 if(n>INT32_MAX||cap>INT32_MAX)return 87;
 void *src=span36(p,a[3],n<<wide,0),*dst=span36(p,a[5],cap<<(!wide),1);
 void *fallback=span36(p,a[7],2,0),*used=span36(p,a[8],4,1);
 if((n&&!src)||(cap&&!dst)||(a[7]&&!fallback)||(a[8]&&!used))return 998;
 unsigned value=wide?
   ((int (MS *)(unsigned,unsigned,const WCHAR*,int,char*,int,const char*,int*))fn)(a[1],a[2],src,(int)a[4],dst,(int)cap,fallback,used):
   ((int (MS *)(unsigned,unsigned,const char*,int,WCHAR*,int))fn)(a[1],a[2],src,(int)a[4],dst,(int)cap);
 return return36(p,nargs,value);
}
static unsigned memory36(interp36 *p,unsigned op,unsigned arg){
 enum {LOCAL=1,PROCESS=2,HEAP=0x62000000};
 if(op==24){
  unsigned n;
  if(arg&~0x40u)return 50;
  if(load_word36(p,2,&n))return 998;
  return return36(p,2,allocate36(p,n,LOCAL));
 }
 if(op==25)return return36(p,1,!arg||release36(p,arg,LOCAL)?0:arg);
 if(op==26)return return36(p,1,capacity36(p,arg,LOCAL));
 if(op==32||op==33){
  if(!arg)return return36(p,1,image36(p));
  char name[128];
  unsigned error=string36(p,arg,op==33,name,sizeof(name));
  if(error)return error;
  unsigned i=library36(name);
  if(!i)return 50;
  return return36(p,1,libraries36[i].refs?0x50000000u+i*65536u:0);
 }
 if(op==34||op==35){
  unsigned width=op==35?2:1;
  for(unsigned i=0;i<=(UINT32_MAX-arg)/width;i++){
   void *data=span36(p,arg+i*width,width,0);
   if(!data)return 998;
   if(width==2?!win_pe32_u161410(data):!*(uint8_t*)data)return return36(p,1,i);
  }
  return 998;
 }
 unsigned flags,value;
 if(arg!=HEAP)return 6;
 if(load_word36(p,2,&flags)||load_word36(p,3,&value))return 998;
 if(flags&~((op==28||op==31)?9u:1u))return 50;
 if(op==28)return return36(p,3,allocate36(p,value,PROCESS));
 if(op==29)return return36(p,3,release36(p,value,PROCESS));
 unsigned old=capacity36(p,value,PROCESS);
 if(op==30)return return36(p,3,old?old:UINT32_MAX);
 if(op!=31||!old)return 87;
 unsigned n;
 if(load_word36(p,4,&n))return 998;
 unsigned block=allocate36(p,n,PROCESS);
 if(block){
  unsigned take=n<old?n:old;
  if(take)memcpy(span36(p,block,take,1),span36(p,value,take,0),take);
  release36(p,value,PROCESS);
 }
 return return36(p,4,block);
}
#include "bridge-crt36.inc"
static unsigned call36(interp36 *p,const char *module,const char *symbol){
 unsigned id=library36(module),op=shape36(id,symbol);
 if(id==2)return crt36(p,crt_id36(symbol));
 if(!op){
  unsigned sig=id==1?signature36(symbol):0;
  if(!sig)return 50;
  unsigned rc=files36(p,sig);
  if(rc){print8("x86 call failed: ");print8(symbol);print8("\n");}
  return rc;
 }
 if(op<=7||op==14){
  void *fn=resolve8(module,symbol,0);
  if(!fn)return 127;
  if(op==14){((void (MS *)(void))fn)();return return36(p,0,0);}
  return return36(p,0,((unsigned (MS *)(void))fn)());
 }
 if(op==27)return return36(p,0,0x62000000u);
 unsigned arg;
 if(load_word36(p,1,&arg))return 998;
 if(op==36){
  /* The interpreter has no SEH chain. A software exception is therefore
   * unhandled. Never enter AMD64 unwinding with a PE32 stack or return
   * to the faulting program as if a handler had run. */
  unsigned flags,count,args;
  if(load_word36(p,2,&flags)||load_word36(p,3,&count)||load_word36(p,4,&args))return 998;
  if(count>15||(flags&~1u))return 87;
  if(count&&!span36(p,args,count*4,0))return 998;
  print8("Unhandled x86 software exception ");number8(arg);print8("\n");
  return arg?arg:574;
 }
 if(op>=24)return memory36(p,op,arg);
 if(op>=15){
  void *fn=resolve8(module,symbol,0);
  if(!fn)return 127;
  if(op==22||op==23){
   unsigned dst,cap;
   if(arg&&arg!=image36(p))return 50;
   if(load_word36(p,2,&dst)||load_word36(p,3,&cap)||cap>INT32_MAX)return 998;
   void *buf=span36(p,dst,cap<<(op==22),1);
   if(cap&&!buf)return 998;
   unsigned n=((unsigned (MS *)(HANDLE,void*,unsigned))fn)(0,buf,cap);
   return return36(p,3,n);
  }
  return op>=20?convert36(p,op==21,fn):sync36(p,op,arg,fn);
 }
 if(op==8){
  void *fn=resolve8(module,symbol,0);
  if(!fn)return 127;
  ((void (MS *)(unsigned))fn)(arg);
  return return36(p,1,0);
 }
 if(op==9){terminate36(p,arg);return 0;}
 char text[128];
 if(op==10||op==11){
  unsigned status=string36(p,arg,op==11,text,sizeof(text));
  if(status)return status;
  unsigned index=library36(text);
  if(!index||libraries36[index].refs==UINT32_MAX)return 50;
  HANDLE handle=load_module36(text);
  if(!handle)return return36(p,1,0);
  if(libraries36[index].refs&&libraries36[index].module!=handle){
   unload_module36(handle);return 50;
  }
  libraries36[index].module=handle;
  ++libraries36[index].refs;
  return return36(p,1,0x50000000u+index*65536u);
 }
 unsigned index=(arg-0x50000000u)>>16;
 if(!index||index>=PROVIDERS145||(arg&65535)||!libraries36[index].refs)return 6;
 if(op==13){
  unsigned ok=unload_module36(libraries36[index].module);
  if(ok)--libraries36[index].refs;
  return return36(p,1,ok);
 }
 if(op!=12)return 50;
 unsigned address;
 if(load_word36(p,2,&address))return 998;
 if(address<65536)return 50;
 unsigned status=string36(p,address,0,text,sizeof(text));
 if(status)return status;
 unsigned shared=(index==1&&signature36(text))||(index==2&&crt_id36(text));
 if(!shared&&!shape36(index,text)){
  /* Dynamic lookup can be optional. Report ERROR_PROC_NOT_FOUND and
   * no address. A direct call to an unimplemented import still stops. */
  print8("Missing x86 adapter: ");print8(text);print8("\n");
  void *set=resolve8("kernel32.dll","SetLastError",0);
  if(!set)return 127;
  ((void (MS *)(unsigned))set)(127);
  return return36(p,2,0);
 }
 if(!shared&&shape36(index,text)!=36&&!procedure36(libraries36[index].module,text))return return36(p,2,0);
 unsigned gate=gate36(p,provider_names145[index],text);
 return gate?return36(p,2,gate):8;
}
NORETURN void run_interpreted36(void){
 w8_file_info info;
 if(stat8(job8->source,&info)||info.kind!=1||info.size>UINT32_MAX)exit8(193);
 int file=open8(job8->source,0);
 if(file<0)exit8(2);
 result36 result;
 unsigned status=interpret36(source36,&file,(unsigned)info.size,call36,&result);
 if(close8(file)&&!status)status=1117;
 for(unsigned i=1;i<PROVIDERS145;++i)
  while(libraries36[i].refs){
   if(!unload_module36(libraries36[i].module)){if(!status)status=6;break;}
   --libraries36[i].refs;
  }
 print8("x86 setup instructions=");number8(result.steps);
 print8(" last call=");print8(result.module);print8("!");print8(result.symbol);
 print8(" exit=");number8(status?status:result.exit_code);print8("\n");
 if(status){
  print8("x86 installer stopped. Last import: ");print8(result.module);print8("!");print8(result.symbol);print8("\n");
  exit8(status);
 }
 exit8(result.exit_code);
}
