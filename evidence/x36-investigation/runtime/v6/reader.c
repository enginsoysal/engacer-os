/* Development-only PE64 probe. No interpreter entry point is called by
 * preview. Disabled diagnostics terminate instead of pretending success. */
#include "msi_db.h"
#include "include/x86emu.h"
#define API __declspec(dllimport)
#define DOC L"C:\\Users\\Owner\\Documents\\"
API void ExitProcess(unsigned);
API unsigned GetTickCount(void);
API HANDLE GetProcessHeap(void);
API void *HeapAlloc(HANDLE,unsigned,size_t);
API unsigned HeapFree(HANDLE,unsigned,void*);
API HANDLE CreateFileW(const WCHAR*,unsigned,unsigned,void*,unsigned,unsigned,HANDLE);
API unsigned GetFileSizeEx(HANDLE,uint64_t*);
API unsigned SetFilePointerEx(HANDLE,int64_t,uint64_t*,unsigned);
API unsigned ReadFile(HANDLE,void*,unsigned,unsigned*,void*);
API unsigned WriteFile(HANDLE,const void*,unsigned,unsigned*,void*);
API unsigned CloseHandle(HANDLE);
void exit8(unsigned code){ExitProcess(code);__builtin_trap();}
void fail8(const char *msg){(void)msg;exit8(13);}
void *memcpy(void *d,const void *s,size_t n){for(size_t i=0;i<n;++i)((u8*)d)[i]=((const u8*)s)[i];return d;}
void *memset(void *d,int x,size_t n){for(size_t i=0;i<n;++i)((u8*)d)[i]=(u8)x;return d;}
int memcmp(const void *a,const void *b,size_t n){for(size_t i=0;i<n;++i){int v=((const u8*)a)[i]-((const u8*)b)[i];if(v)return v;}return 0;}
unsigned len8(const char *p){unsigned i=0;while(p[i])i++;return i;}
int equal8(const char *a,const char*b){while(*a&&*a==*b)a++,b++;return *a==*b;}
void copy8(char *out,const char *in,unsigned cap){if(!cap)return;unsigned n=len8(in);if(n>=cap)n=cap-1;memcpy(out,in,n);out[n]=0;}
void *alloc8(size_t n){void *p=HeapAlloc(GetProcessHeap(),8,n);if(!p)exit8(8);return p;}
void free8(void *p){if(p&&!HeapFree(GetProcessHeap(),0,p))exit8(6);}
long long time(long long *t){long long value=GetTickCount()/1000u;if(t)*t=value;return value;}
unsigned x86emu_clear_log(x86emu_t *emu,int flush){(void)emu;(void)flush;exit8(50);}
void x86emu_dump(x86emu_t *emu,int flags){(void)emu;(void)flags;exit8(50);}
void x86emu_reset_access_stats(x86emu_t *emu){(void)emu;exit8(50);}

/* One contract for static and dynamic kernel32 imports. Only callable
   adapters get gates. Argument counts are x86 stdcall stack words. */
/* No-argument, DWORD return providers. Never dispatch a guest pointer.
 * All other signatures require their own checked marshalling. */
#define QUERY_PROVIDERS(X) \
 X(AreFileApisANSI) X(GetCurrentProcessId) X(GetCurrentThreadId) \
 X(GetACP) X(GetOEMCP) X(GetTickCount)
#define DECLARE_QUERY(fn) API unsigned fn(void);
QUERY_PROVIDERS(DECLARE_QUERY)
API void SetFileApisToOEM(void);
#define QUERY_INDEX(fn) OP_##fn,
enum operation { INIT, ENTER, TRY, LEAVE, DELETE_CS, DECODE, LAST, ENCODE,
                 EXIT_PROCESS, LOAD_LIBRARY, LOOKUP, OEM, SET_ERROR, QUERY_PROVIDERS(QUERY_INDEX) OP_COUNT };
static const struct { const char *name; unsigned words; unsigned (*query)(void); } operations[OP_COUNT]={
 [INIT]={"InitializeCriticalSection",1},[ENTER]={"EnterCriticalSection",1},
 [TRY]={"TryEnterCriticalSection",1},[LEAVE]={"LeaveCriticalSection",1},
 [DELETE_CS]={"DeleteCriticalSection",1},[DECODE]={"MultiByteToWideChar",6},
 [LAST]={"GetLastError",0},[ENCODE]={"WideCharToMultiByte",8},
 [EXIT_PROCESS]={"ExitProcess",1},[LOAD_LIBRARY]={"LoadLibraryA",1},
 [LOOKUP]={"GetProcAddress",2},[OEM]={"SetFileApisToOEM",0},
 [SET_ERROR]={"SetLastError",1},
#define QUERY_ROW(fn) [OP_##fn]={#fn,0,fn},
 QUERY_PROVIDERS(QUERY_ROW)
};
static unsigned enabled[OP_COUNT],current;
#include "access.inc"
unsigned x86emu_read_byte_noperm(x86emu_t *emu,unsigned addr){
 unsigned v=0;if(access32(emu,addr,&v,X86EMU_MEMIO_R))exit8(13);return v;
}
static struct {unsigned version,stop,steps,reads,writes,bytes,size,entry;char dll[128],symbol[128],module[128],request[128];unsigned loads,found,released,calls[5],exitcode,conversions,errors;} report;
static struct {unsigned dll,name;} names[4096];
static x86emu_t cpu;
static u64 msrs[X86EMU_MSRS];
static u8 perms[X86EMU_MSRS];
static HANDLE input;
static uint64_t size,cache_start;
static unsigned cache_size;
static u8 cache[65536];
static unsigned read_at(void *ctx,uint64_t off,void *dst,unsigned bytes){
 (void)ctx;
 if(off>size||bytes>size-off)return 0;
 while(bytes){
  if(off<cache_start||off-cache_start>=cache_size){
   cache_start=off&~UINT64_C(65535);
   unsigned n=size-cache_start<sizeof(cache)?(unsigned)(size-cache_start):sizeof(cache);
   uint64_t actual;
   if(!SetFilePointerEx(input,cache_start,&actual,0)||actual!=cache_start||
      !ReadFile(input,cache,n,&cache_size,0)||cache_size!=n)exit8(1117);
  }
  unsigned pos=(unsigned)(off-cache_start),n=cache_size-pos;
  if(n>bytes)n=bytes;
  memcpy(dst,cache+pos,n);off+=n;dst=(u8*)dst+n;bytes-=n;
 }
 return 1;
}
static unsigned word(const u8 *p){return p[0]+256u*p[1];}
static unsigned dword(const u8 *p){return word(p)|(word(p+2)<<16);}
static void read_part(msi8_stream_reader *r,uint64_t at,void *dst,unsigned n){
 if(at>r->bytes||n>r->bytes-at||!msi8_read_stream(r,at,dst,n))exit8(13);
}
static void check_name(unsigned at){
 if(at>=length)exit8(13);
 for(unsigned i=0;i<128&&at+i<length;i++)if(!image[at+i]){if(!i)exit8(13);return;}
 exit8(13);
}
static void bind(unsigned pos,unsigned bytes){
 if(pos>=length||bytes>length-pos)exit8(13);
 for(;bytes>=20;bytes-=20,pos+=20){
  u8 *d=image+pos;
  unsigned table=dword(d),dll=dword(d+12),iat=dword(d+16);
  if(!table&&!dll&&!iat&&!dword(d+4)&&!dword(d+8))return;
  check_name(dll);
  if(!iat)exit8(13);
  if(!table)table=iat;
  for(;;table+=4,iat+=4){
   if(table>length-4||iat>length-4)exit8(13);
   unsigned n=dword(image+table);
   if(!n)break;
   if(n>=length-2||imports>=4096)exit8(50);
   check_name(n+2);
   names[imports].dll=dll;names[imports].name=n+2;
   unsigned gate=gates+16*imports++;
   memcpy(image+iat,&gate,4);
  }
 }
 exit8(13);
}
static void map_image(msi8_stream_reader *r){
 u8 dos[64],pe[248];
 read_part(r,0,dos,sizeof(dos));
 unsigned off=dword(dos+60);
 if(word(dos)!=0x5a4d||off<64)exit8(13);
 read_part(r,off,pe,sizeof(pe));
 unsigned sections=word(pe+6);
 if(dword(pe)!=0x4550||word(pe+4)!=332||word(pe+20)!=224||word(pe+24)!=267||
    !sections||sections>32||dword(pe+116)<2||dword(pe+56)!=4096)exit8(13);
 base=dword(pe+52);length=dword(pe+80);
 unsigned headers=dword(pe+84),entry=dword(pe+40);
 if(!length||(length&4095)||length>32u*1024*1024||base<65536||
    base>stack_start-length||entry>=length||headers>length||
    (uint64_t)off+sizeof(pe)+40*sections>headers)exit8(13);
 image=alloc8(length);rights=alloc8(length>>12);
 read_part(r,0,image,headers);memset(rights,4,(headers+4095)/4096);
 for(unsigned i=0;i<sections;i++){
  u8 *s=image+off+sizeof(pe)+40*i;
  unsigned pos=dword(s+12),n=dword(s+16),span=dword(s+8),flags=dword(s+36);
  if(n>span)span=n;
  if((pos&4095)||pos>=length||!span||span>length-pos)exit8(13);
  for(unsigned j=pos>>12;j<(pos+span+4095)/4096;j++){
   if(rights[j])exit8(13);
   rights[j]=8|((flags>>29)&1)|((flags>>30)&2)|((flags>>28)&4);
  }
  if(n)read_part(r,dword(s+20),image+pos,n);
 }
 bind(dword(pe+128),dword(pe+132));
 report.entry=entry;report.size=length;report.bytes=r->bytes;
}

#include "providers145.inc"
API HANDLE LoadLibraryA(const char*);
API void *GetProcAddress(HANDLE,const char*);
API unsigned FreeLibrary(HANDLE);
static HANDLE modules[PROVIDERS145];
static unsigned same_leaf(const char *s,const char *leaf){
 while(*s){
  unsigned c=(u8)*s++;
  if(c>='A'&&c<='Z')c+=32;
  if(c!=(u8)*leaf++)return 0;
 }
 return !*leaf;
}
static void argument_text(unsigned pos,char out[128]){
 memset(out,0,128);
 for(unsigned i=0;i<128;i++){
  unsigned value;
  if(access32(&cpu,pos+i,&value,X86EMU_MEMIO_R))exit8(13);
  out[i]=(char)value;
  if(!value&&i)return;
  if(value<32||value>126)exit8(13);
 }
 exit8(13);
}
static unsigned slot(unsigned i){
 unsigned pos=cpu.x86.R_ESP;
 if(pos-stack_start>stack_bytes-4*(i+1))exit8(13);
 return dword(stack+(pos-stack_start)+4*i);
}

/* Single interpreted thread. Each guest lock owns separate native storage.
   Native addresses never enter guest memory. */
typedef struct {
 uint64_t debug;
 int32_t lock,depth;
 uint64_t owner,semaphore,spin;
} lock64;
API void InitializeCriticalSection(lock64*);
API void EnterCriticalSection(lock64*);
API int TryEnterCriticalSection(lock64*);
API void LeaveCriticalSection(lock64*);
API void DeleteCriticalSection(lock64*);
static struct {unsigned addr;lock64 lock;} state[128];
static unsigned return_call(unsigned value){
 unsigned args=operations[current].words;
 cpu.x86.R_EAX=value;
 cpu.x86.R_EIP=slot(0);
 cpu.x86.R_ESP+=4*(1+args);
 return 1;
}
static unsigned sync_call(unsigned op){
 if(op>=5)return 0;
 unsigned addr=slot(1),index=128,empty=128,ok=0;
 if(!addr||(addr&3)||addr>UINT32_MAX-24)return 0;
 for(unsigned i=0;i<128;i++){
  unsigned old=state[i].addr;
  if(!old){empty=i;continue;}
  if(old==addr)index=i;
  else if(old<addr+24&&addr<old+24)return 0;
 }
 if(op==0){
  if(index<128||empty==128)return 0;
  index=empty;
 }else if(index==128)return 0;
 lock64 *lock=&state[index].lock;
 switch(op){
 case 0:
  InitializeCriticalSection(lock);state[index].addr=addr;
  break;
 case 1:EnterCriticalSection(lock);break;
 case 2:ok=TryEnterCriticalSection(lock);break;
 case 3:
  if(!lock->owner||lock->depth<=0)return 0;
  LeaveCriticalSection(lock);break;
 case 4:
  if(lock->owner||lock->depth)return 0;
  DeleteCriticalSection(lock);state[index].addr=0;break;
 }
 unsigned words[6]={0,(unsigned)lock->lock,(unsigned)lock->depth,(unsigned)lock->owner,0,0};
 for(unsigned i=0;i<6;i++)
  if(access32(&cpu,addr+4*i,&words[i],X86EMU_MEMIO_W|2))exit8(13);
 report.calls[op]++;
 return return_call(ok);
}

API int MultiByteToWideChar(unsigned,unsigned,const char*,int,WCHAR*,int);
API unsigned GetLastError(void);
static unsigned last_error;
API int WideCharToMultiByte(unsigned,unsigned,const WCHAR*,int,char*,int,const char*,int*);
static unsigned read_unit(unsigned address,unsigned wide){
 unsigned value=0;
 if(access32(&cpu,address,&value,X86EMU_MEMIO_R|wide))exit8(13);
 return value;
}
static void write_unit(unsigned address,unsigned wide,unsigned value){
 if(access32(&cpu,address,&value,X86EMU_MEMIO_W|wide))exit8(13);
}
/* Validate the private UTF-16 copy, never the caller's buffer. Accept
   surrogate pairs intact and replace each unpaired unit in permissive mode. */
static unsigned utf16_input(WCHAR *text,unsigned n,unsigned strict){
 for(unsigned i=0;i<n;i++){
  unsigned ch=text[i];
  if(ch<0xd800||ch>0xdfff)continue;
  if(ch<=0xdbff&&i+1<n&&text[i+1]>=0xdc00&&text[i+1]<=0xdfff){++i;continue;}
  if(strict)return 0;
  text[i]=0xfffd;
 }
 return 1;
}
static unsigned convert(unsigned encode){
 unsigned cp=slot(1),flags=slot(2),src=slot(3),dst=slot(5);
 int count=(int)slot(4),cap=(int)slot(6);
 unsigned fallback=encode?slot(7):0,used=encode?slot(8):0;
 report.conversions++;
 if(!src||count==0||count< -1||cap<0||(cap&&(!dst||dst==src))||
    (cp==65001&&(fallback||used))){
  last_error=87;return return_call(0);
 }
 unsigned limit=src-base<length?length-(src-base):
                src-stack_start<stack_bytes?stack_bytes-(src-stack_start):0;
 limit>>=encode;
 if(!limit||(count>0&&(unsigned)count>limit))return 0;
 unsigned n=count>0?(unsigned)count:0;
 if(count<0){
  do{
   if(n==limit)return 0;
  }while(read_unit(src+(n++<<encode),encode));
 }
 unsigned char *in=alloc8(n<<encode);
 for(unsigned i=0;i<n;i++){
  unsigned value=read_unit(src+(i<<encode),encode);
  memcpy(in+(i<<encode),&value,1u<<encode);
 }
 if(encode&&cp==65001){
  if(flags&~0x80u){free8(in);last_error=1004;return return_call(0);}
  if(!utf16_input((WCHAR*)in,n,flags&0x80u)){
   free8(in);last_error=1113;return return_call(0);
  }
  /* Validation is complete. The current native codec takes valid units. */
  flags=0;
 }
 /* UTF-8 needs at most three bytes per UTF-16 unit. The input extent
    is bounded by the validated source mapping, never by caller capacity. */
 unsigned maximum=encode?3*n:n;
 if((unsigned)cap>maximum)cap=(int)maximum;
 unsigned char *out=cap?alloc8((unsigned)cap<<(!encode)):0;
 char def=fallback?(char)read_unit(fallback,0):0;
 int substituted=0;
 int result=encode?
  WideCharToMultiByte(cp,flags,(const WCHAR*)in,count,(char*)out,cap,
                      fallback?&def:0,used?&substituted:0):
  MultiByteToWideChar(cp,flags,(const char*)in,count,(WCHAR*)out,cap);
 if(!result)last_error=GetLastError();
 if(result<0||(cap&&result>cap))exit8(13);
 if(out){
  for(unsigned i=0;i<(unsigned)result;i++){
   unsigned value=0;
   memcpy(&value,out+(i<<(!encode)),1u<<(!encode));
   write_unit(dst+(i<<(!encode)),!encode,value);
  }
  free8(out);
 }
 if(result&&used)write_unit(used,2,(unsigned)substituted);
 free8(in);
 return return_call((unsigned)result);
}
static unsigned lookup(const char *dll,const char *name){
 if(same_leaf(dll,"kernel32.dll"))
  for(unsigned i=0;i<OP_COUNT;i++)if(equal8(name,operations[i].name))return i;
 return OP_COUNT;
}
static unsigned dispatch(void){
 if(at>=4096){
  current=at-4096;
  if(current>=OP_COUNT||!enabled[current])return 0;
 }else{
  check_name(names[at].dll);check_name(names[at].name);
  current=lookup((char*)image+names[at].dll,(char*)image+names[at].name);
  if(current>=OP_COUNT)return 0;
 }
 (void)slot(operations[current].words);
 if(operations[current].query)return return_call(operations[current].query());
 if(current==OEM){SetFileApisToOEM();return return_call(cpu.x86.R_EAX);}
 if(current==SET_ERROR){last_error=slot(1);return return_call(cpu.x86.R_EAX);}
 if(current<=DELETE_CS)return sync_call(current);
 if(current==DECODE||current==ENCODE)return convert(current==ENCODE);
 if(current==LAST){report.errors++;return return_call(last_error);}
 if(current==EXIT_PROCESS){report.exitcode=slot(1);reason=7;return 0;}
 if(current==LOAD_LIBRARY){
  argument_text(slot(1),report.module);
  for(unsigned i=1;i<PROVIDERS145;i++){
   if(!same_leaf(report.module,provider_names145[i]))continue;
   if(!modules[i])modules[i]=LoadLibraryA(provider_names145[i]);
   if(!modules[i])return 0;
   report.loads++;
   return return_call(0x71000000u+i*65536u);
  }
 }else if(current==LOOKUP){
  unsigned key=slot(1)-0x71000000u,id=key>>16;
  if((key&65535)||id>=PROVIDERS145||!modules[id]||slot(2)<65536)return 0;
  argument_text(slot(2),report.request);
  report.found=GetProcAddress(modules[id],report.request)!=0;
  unsigned op=lookup(provider_names145[id],report.request);
  if(report.found&&op<OP_COUNT){
   enabled[op]=1;
   return return_call(gates+16*(4096+op));
  }
 }
 return 0;
}
void entry(void){
 input=CreateFileW(DOC L"input.msi",0x80000000u,1,0,3,128,0);
 if(input==(HANDLE)-1||!GetFileSizeEx(input,&size)||size>UINT32_MAX)exit8(2);
 msi8_database_read(read_at,0,(unsigned)size);
 msi8_table actions=msi8_table_open("CustomAction");
 if(actions.columns<4)exit8(13);
 char binary[128]="Binary.";
 for(unsigned i=0;i<actions.rows;i++){
  if(msi8_integer(&actions,i,1)!=3074)continue;
  const char *s=msi8_text(&actions,i,2);
  if(!s||!*s||len8(s)>=sizeof(binary)-7)exit8(13);
  if(binary[7]&&!equal8(binary+7,s))exit8(50);
  copy8(binary+7,s,sizeof(binary)-7);
 }
 msi8_stream_reader r;
 if(!binary[7]||!msi8_open_stream(binary,&r))exit8(13);
 map_image(&r);
 msi8_close_stream(&r);free8(actions.data.data);msi8_database_close();
 if(!CloseHandle(input))exit8(1117);
 cpu.memio=access32;cpu.intr=fault;cpu.code_check=before;
 cpu.x86.msr=msrs;cpu.x86.msr_perm=perms;cpu.x86.R_EFLG=2;
 for(unsigned i=0;i<6;i++){cpu.x86.seg[i].limit=UINT32_MAX;cpu.x86.seg[i].acc=i==1?0x49b:0x493;}
 cpu.x86.R_EIP=base+report.entry;cpu.x86.R_ESP=stack_start+stack_bytes-16;
 cpu.max_instr=50000000;
 for(;;){
  reason=0;
  x86emu_run(&cpu,X86EMU_RUN_MAX_INSTR);
  if(reason!=1)break;
  reason=0;
  if(!dispatch()){if(!reason)reason=at>=4096?8:1;break;}
 }
 for(unsigned i=1;i<PROVIDERS145;i++)if(modules[i]){
  if(!FreeLibrary(modules[i]))exit8(6);
  report.released++;
 }
 report.version=6;report.stop=reason;report.steps=(unsigned)cpu.x86.R_TSC;report.reads=reads;report.writes=writes;
 if(reason==8&&at>=4096&&at<4096+OP_COUNT){copy8(report.dll,"kernel32.dll",128);copy8(report.symbol,operations[at-4096].name,128);}
 if(reason==1&&at<imports){
  check_name(names[at].dll);check_name(names[at].name);
  copy8(report.dll,(char*)image+names[at].dll,128);
  copy8(report.symbol,(char*)image+names[at].name,128);
 }
 HANDLE out=CreateFileW(DOC L"report.bin",0x40000000u,0,0,2,128,0);
 unsigned count=0;
 if(out==(HANDLE)-1||!WriteFile(out,&report,sizeof(report),&count,0)||count!=sizeof(report)||!CloseHandle(out))exit8(1117);
 exit8(reason==7?report.exitcode:reason==8?13:50);
}
