#include "runtime.h"
#include "../../include/engine/winshared36.h"
#include "../../include/engine/wintext36.h"

#include <engine/winmap146.h>
static uint32_t error8;
static unsigned global_contains146(const void*);
static void last8(unsigned);
static void cleanup_thread144(void);
#ifdef ENGINE_M14
static void wgl_thread_exit1413(void);
#endif
static WCHAR command8[1200],cwd8[512];
static lock142 cwd_lock143;
#include <engine/winargv36.h>
static char command_utf8[1200],argv_text8[1200],*argv8[601],**env8;
static char *command_pointer144=command_utf8;
static WCHAR *command_wide36=command8;
static void *guard_lookup144(unsigned,const char*,unsigned);
static unsigned guard_address144(void*);
static unsigned guard_address145(void*);
static unsigned argc8,console_mode8[3]={7,3,3};
static uint64_t console_base1411,console_generation1411;
#ifdef ENGINE_M14
#define CONSOLE_OUTPUT_TAG UINT64_C(0x434e000000000000)
static struct {HANDLE handle;uint64_t base;} console_outputs[16];
static unsigned console_output_serial;
static lock142 console_output_lock;

static HANDLE console_output_open(unsigned access,unsigned creation,unsigned inherit){
 if(access!=0x40000000u||creation!=3||inherit){last8(50);return UINT64_MAX;}
 lock_enter142(&console_output_lock);
 uint64_t base=__atomic_load_n(&console_base1411,__ATOMIC_ACQUIRE);
 if(base==UINT64_MAX){lock_leave142(&console_output_lock);last8(6);return UINT64_MAX;}
 for(unsigned i=0;i<16;++i){
  if(console_outputs[i].handle&&console_outputs[i].base==base)continue;
  if(console_output_serial==UINT32_MAX)break;
  HANDLE handle=CONSOLE_OUTPUT_TAG|((uint64_t)++console_output_serial<<4)|i;
  console_outputs[i].handle=handle;console_outputs[i].base=base;
  lock_leave142(&console_output_lock);return handle;
 }
 lock_leave142(&console_output_lock);last8(8);return UINT64_MAX;
}

static int console_output_handle(HANDLE handle,unsigned close){
 if((handle&UINT64_C(0xffff000000000000))!=CONSOLE_OUTPUT_TAG)return 0;
 unsigned index=(unsigned)handle&15u;
 lock_enter142(&console_output_lock);
 uint64_t base=__atomic_load_n(&console_base1411,__ATOMIC_ACQUIRE);
 int live=base!=UINT64_MAX&&console_outputs[index].handle==handle&&console_outputs[index].base==base;
 if(live&&close)console_outputs[index].handle=0;
 lock_leave142(&console_output_lock);return live?1:-1;
}
#endif
static int console_slot1411(HANDLE handle){
 uint64_t base=__atomic_load_n(&console_base1411,__ATOMIC_ACQUIRE);
 if(base!=UINT64_MAX&&handle>base&&handle-base<=3)return (int)(handle-base-1);
#ifdef ENGINE_M14
 if(console_output_handle(handle,0)>0)return 1;
#endif
 return -1;
}
static unsigned app_type8;static uint64_t matherr8;
static uint32_t fmode8=0x4000,commode8;static char **initenv8;
typedef struct {uint64_t ptr;uint32_t count,pad;uint64_t base;uint32_t flags,file,charbuf,bufsiz;uint64_t tmp;} crt_file8;
static crt_file8 iob8[3];
static HANDLE crt_std_handles8[3];
static uint64_t process_started8;
typedef struct {uint64_t base,size;unsigned live,protect;} virtual8;
static virtual8 virtual_blocks8[128];static uint64_t next_virtual8=UINT64_C(0x128000000);
enum { TLS_FIXED8=64, TLS_SLOTS8=1088 };
static uint64_t tls_values8[16][TLS_SLOTS8-TLS_FIXED8],tls_used8[TLS_SLOTS8/64];
static int crt_errno8[16];
static unsigned random_state36[16],random_seeded36[16];
static uint64_t activity_ids8[16][2],activity_sequence8;
static unsigned thread_error_modes1411[16];
static lock142 tls_lock142;
static void last8(unsigned e){error8=e;*(volatile uint32_t*)(uintptr_t)(teb142()+0x68)=e;}
#ifdef ENGINE_M14
#ifdef ENGINE_M14
static int serial_handle36(HANDLE h){return h>>48==0x434du;}
static int serial_control36(HANDLE,unsigned,void*);
#endif
#include "pipe147.inc"
#endif
static unsigned MS f_lstrlenA(const char*text){return text?win_units36(text,1,UINT32_MAX):0;}
static unsigned lower8(unsigned c){return c>='A'&&c<='Z'?c+32:c;}
#ifdef ENGINE_M14
static unsigned named_pipe_name1411(const WCHAR *name,wpipe_named1411 *request){
 static const char local[]="\\\\.\\pipe\\";
 if(!name)return 87;
 for(unsigned i=0;i<sizeof(local)-1;++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+i),sizeof(*name),1,0,0))return 998;
  if(lower8(name[i])!=(unsigned char)local[i])return 161;
 }
 name+=sizeof(local)-1;
 for(unsigned i=0;i<sizeof(request->name);++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+i),sizeof(*name),1,0,0))return 998;
  unsigned ch=name[i];
  if(!ch){request->name[i]=0;return i?0:87;}
  if(ch<32||ch>126||ch=='\\'||ch=='/')return 123;
  request->name[i]=(char)lower8(ch);
 }
 return 206;
}
static HANDLE MS f_CreateNamedPipeW(const WCHAR *name,unsigned access,unsigned mode,
                                   unsigned instances,unsigned output,unsigned input,
                                   unsigned timeout,const pipe_security147 *security){
 (void)output;
 (void)input;
 (void)timeout;
 wpipe_named1411 request={.access=access&3u,.mode=mode&6u,.instances=instances,
                          .first=(access&0x80000u)!=0,.overlapped=(access&0x40000000u)!=0};
 unsigned error=named_pipe_name1411(name,&request);
 if(!error&&(!instances||instances>255))error=87;
 if(!error&&(access&~0x40080003u||mode&~14u||security))error=50;
 if(error){last8(error);return UINT64_MAX;}
 int64_t status=pipe_api147(WPIPE_NAMED_CREATE1411,(uintptr_t)&request,0,0);
 return status<0?UINT64_MAX:(HANDLE)status;
}
static HANDLE MS f_CreateNamedPipeA(const char *name,unsigned access,unsigned mode,
                                   unsigned instances,unsigned output,unsigned input,
                                   unsigned timeout,const pipe_security147 *security){
 WCHAR wide[sizeof("\\\\.\\pipe\\")+sizeof(((wpipe_named1411 *)0)->name)];
 if(!name){last8(87);return UINT64_MAX;}
 for(unsigned i=0;i<sizeof(wide)/sizeof(*wide);++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+i),1,1,0,0)){last8(998);return UINT64_MAX;}
  wide[i]=(unsigned char)name[i];
  if(!wide[i])return f_CreateNamedPipeW(wide,access,mode,instances,output,input,timeout,security);
 }
 last8(206);
 return UINT64_MAX;
}
static int MS f_WaitNamedPipeW(const WCHAR *name,unsigned timeout){
 wpipe_named1411 request={0};
 unsigned error=named_pipe_name1411(name,&request);
 if(error){last8(error);return 0;}
 uint64_t start=sys8(W8_SYS_TIME,0,0,0,0,0);
 if(!timeout)timeout=50;
 for(;;){
  int64_t result=(int64_t)sys8(W8_SYS_PIPE147,WPIPE_NAMED_WAIT1411,(uintptr_t)&request,0,0,0);
  if(!result)return 1;
  if(result!=-231){last8((unsigned)-result);return 0;}
  if(timeout!=UINT32_MAX&&sys8(W8_SYS_TIME,0,0,0,0,0)-start>=timeout){last8(121);return 0;}
  sys8(W8_SYS_SLEEP,1,0,0,0,0);
 }
}
static int MS f_ConnectNamedPipe(HANDLE pipe,void *overlapped){
 return pipe_api147(WPIPE_NAMED_CONNECT1411,pipe,(uintptr_t)overlapped,0)>=0;
}
static int MS f_DisconnectNamedPipe(HANDLE pipe){
 return pipe_api147(WPIPE_NAMED_DISCONNECT1411,pipe,0,0)>=0;
}
#endif
static void widecopy8(WCHAR*out,const WCHAR*in,unsigned cap){unsigned n=0;while(n+1<cap&&in&&in[n]){out[n]=in[n];++n;}if(cap)out[n]=0;}
static void winpath8(const char*native,char*out,unsigned cap){
#ifdef ENGINE_M14
 if(equal8(native,"/System/Windows/Tools/cmd.exe")||equal8(native,"/System/Windows/Tools/xcopy.exe")){copy8(out,"C:\\Windows\\System32",cap);append8(out,native+len8("/System/Windows/Tools"),cap);for(unsigned i=0;out[i];++i)if(out[i]=='/')out[i]='\\';return;}
#endif
 unsigned bytes=len8(native),product=len8(job8->product_root),user=len8(job8->user_root);
 if(product&&bytes>=product&&!memcmp(native,job8->product_root,product)&&
    (!native[product]||native[product]=='/')){
  const char *suffix=native+product,*alias=job8->windows_root;
#ifdef ENGINE_M14
  const char *directories[]={"/System/System32","/System/SysWOW64","/System/Microsoft.NET"};
  const char *aliases[]={"C:\\Windows\\System32","C:\\Windows\\SysWOW64","C:\\Windows\\Microsoft.NET"};
  for(unsigned i=0;i<sizeof(directories)/sizeof(directories[0]);++i){
   unsigned n=len8(directories[i]);
   if(bytes-product>=n&&!memcmp(suffix,directories[i],n)&&(!suffix[n]||suffix[n]=='/')){
    suffix+=n;alias=aliases[i];break;
   }
  }
#endif
  copy8(out,alias,cap);append8(out,suffix,cap);
 }else if(user&&bytes>=user&&!memcmp(native,job8->user_root,user)&&(!native[user]||native[user]=='/')){
  copy8(out,"C:\\Users\\",cap);const char*name=job8->user_root;
  for(unsigned i=0;job8->user_root[i];++i)if(job8->user_root[i]=='/')name=job8->user_root+i+1;
  append8(out,name,cap);append8(out,native+user,cap);
 }
 else copy8(out,native,cap);for(unsigned i=0;out[i];++i)if(out[i]=='/')out[i]='\\';
}
static int nativepath_mode143(const WCHAR*wide,char*out,unsigned flags){
 w8_path_result143 result;WCHAR directory[512];lock_enter142(&cwd_lock143);widecopy8(directory,cwd8,512);lock_leave142(&cwd_lock143);
 int64_t status=(int64_t)sys8(W8_SYS_PATH143,(uint64_t)(uintptr_t)wide,(uint64_t)(uintptr_t)directory,(uint64_t)(uintptr_t)&result,flags,0);
 if(status<0){last8((unsigned)-status);return 0;}memcpy(out,result.native,256);return 1;
}
static int nativepath8(const WCHAR*wide,char*out){return nativepath_mode143(wide,out,0);}
/* Legacy contract: valid caller-owned destination capacity is required. */
static WCHAR*MS f_lstrcatW(WCHAR*destination,const WCHAR*source){if(!destination||!source){last8(87);return 0;}unsigned at=wlen8(destination),i=0;do{destination[at++]=source[i];}while(source[i++]);return destination;}
static WCHAR*MS f_lstrcpyW(WCHAR*destination,const WCHAR*source){
 if(!destination||!source){last8(87);return 0;}
 memmove(destination,source,(wlen8(source)+1u)*sizeof(*source));
 return destination;
}
static int MS f_MultiByteToWideChar(unsigned,unsigned,const char*,int,WCHAR*,int);
int MS f_WideCharToMultiByte(unsigned,unsigned,const WCHAR*,int,char*,int,const char*,int*);
#include "environment143.inc"
#include "crt-exit36.inc"
typedef void (MS *crt_detach36)(void*,unsigned,void*);
static crt_detach36 crt_tls_exit36;
#ifdef ENGINE_M14
static void MS crt_register_tls_exit36(crt_detach36 fn){
 __atomic_store_n(&crt_tls_exit36,fn,__ATOMIC_RELEASE);
}
#endif
static lock142 crt_shutdown36;
static void callbacks8(void){
 lock_enter142(&crt_shutdown36);
 crt_detach36 detach=__atomic_load_n(&crt_tls_exit36,__ATOMIC_ACQUIRE);
 if(detach)detach(0,0,0);
 if(crt_table_execute36(&process_exit36))fail8("Invalid CRT callback table.");
 lock_leave142(&crt_shutdown36);
}
static int MS f_fflush(crt_file8 *stream);
static NORETURN void MS f_exit(unsigned code){callbacks8();f_fflush(0);pe8_exit(code);}
static NORETURN void MS f__exit(unsigned code){pe8_exit(code);}
static NORETURN void MS f_ExitProcess(unsigned code){pe8_exit(code);}
static void MS f__cexit(void){callbacks8();f_fflush(0);}
/* _c_exit returns without draining callbacks or flushing streams.
 * A subsequent full _cexit must still run the registered functions. */
static void MS f__c_exit(void){
 lock_enter142(&crt_shutdown36);
 /* Wait for any full cleanup already executing on another thread. */
 lock_leave142(&crt_shutdown36);
}
static uint64_t MS f__onexit(uint64_t fn){return crt_atexit36(fn)?0:fn;}
static uint64_t MS f___dllonexit(uint64_t fn,uint64_t**begin,uint64_t**end){if(!begin||!end)return 0;size_t count=*begin&&*end>=*begin?(size_t)(*end-*begin):0;if(count>=64)return 0;uint64_t*p=realloc8(*begin,(count+1)*8);if(!p)return 0;p[count]=fn;*begin=p;*end=p+count+1;return fn;}
static void MS f__initterm(uint64_t *begin,uint64_t *end){
 if(begin==end)return;
 if(!begin||!end||end<begin)fail8("Invalid CRT initializer table.");
 while(begin<end){
  uint64_t fn=*begin++;
  if(fn)((void(MS*)(void))(uintptr_t)fn)();
 }
}
static int MS f__initterm_e(uint64_t *begin,uint64_t *end){
 if(begin==end)return 0;
 if(!begin||!end||end<begin)fail8("Invalid CRT initializer table.");
 while(begin<end){
  uint64_t fn=*begin++;
  if(fn){
   int result=((int(MS*)(void))(uintptr_t)fn)();
   if(result)return result;
  }
 }
 return 0;
}
static void MS f___set_app_type(unsigned type){app_type8=type;}
static uint64_t MS f___setusermatherr(uint64_t handler){uint64_t previous=matherr8;matherr8=handler;return previous;}
static int MS f___getmainargs(int*argc,char***argv,char***env,int expand,void*startup){(void)startup;if(expand){last8(50);return -1;}env8=environment_crt143();if(!env8)return -1;initenv8=env8;*argc=(int)argc8;*argv=argv8;*env=env8;return 0;}
static char***MS f___p___initenv(void){initenv8=environment_crt143();return &initenv8;}
static int *MS f__errno(void);
static int MS f__callnewh(size_t);
static int crt_new_mode36;
static int MS crt_new_query36(void){
 return __atomic_load_n(&crt_new_mode36,__ATOMIC_ACQUIRE);
}
#ifdef ENGINE_M14
static int MS crt_new_set36(int mode){
 if(mode!=0&&mode!=1){*f__errno()=22;return -1;}
 return __atomic_exchange_n(&crt_new_mode36,mode,__ATOMIC_ACQ_REL);
}
#endif
/* The allocation functions release the heap lock before calling back.
 * The handler may free storage or change the mode before a retry. */
static void *crt_alloc_retry36(void *prior,size_t bytes,int clear){
 if(bytes>SIZE_MAX-31){*f__errno()=12;return 0;}
 if(prior&&!bytes){free8(prior);return 0;}
 do{
  void *p=prior?realloc8(prior,bytes):alloc8(bytes);
  if(p){
   if(clear)memset(p,0,bytes);
   return p;
  }
 }while(crt_new_query36()&&f__callnewh(bytes));
 *f__errno()=12;return 0;
}
static void *MS f_malloc(size_t size){return crt_alloc_retry36(0,size,0);}
static void *MS f_calloc(size_t count,size_t size){
 if(size&&count>SIZE_MAX/size){*f__errno()=12;return 0;}
 return crt_alloc_retry36(0,count*size,1);
}
static void MS f_free(void*p){free8(p);}
static void *MS f_realloc(void*p,size_t size){return crt_alloc_retry36(p,size,0);}
static void *MS f_memcpy(void*d,const void*s,size_t n){return memcpy(d,s,n);}
static void *MS f_memset(void*d,int c,size_t n){return memset(d,c,n);}
static void *MS f_memmove(void*d,const void*s,size_t n){return memmove(d,s,n);}
static int *MS f__errno(void){return &crt_errno8[tid142()&255];}
#include "crt-strings1413.inc"
static int copy_error8(void *dest,size_t capacity,const void *source,size_t count){
 if(!dest||!source)return 22;
 return count>capacity?34:0;
}
static int MS f_memcpy_s(void *dest,size_t capacity,const void *source,size_t count){
 if(!count)return 0;
 int error=copy_error8(dest,capacity,source,count);
 if(error){
  if(dest)memset(dest,0,capacity);
  *f__errno()=error;
 }else memcpy(dest,source,count);
 return error;
}
static int MS f_memmove_s(void *dest,size_t capacity,const void *source,size_t count){
 if(!count)return 0;
 int error=copy_error8(dest,capacity,source,count);
 if(error)*f__errno()=error;
 else memmove(dest,source,count);
 return error;
}
static int64_t MS f__atoi64(const char *text){
 if(!text){*f__errno()=22;return 0;}
 while(*text==' '||(*text>='\t'&&*text<='\r'))++text;
 unsigned negative=*text=='-';
 if(negative||*text=='+')++text;
 uint64_t limit=(uint64_t)INT64_MAX+negative,value=0;
 while(*text>='0'&&*text<='9'){
  unsigned digit=(unsigned)(*text++-'0');
  if(value>(limit-digit)/10){
   *f__errno()=34;
   return negative?INT64_MIN:INT64_MAX;
  }
  value=value*10+digit;
 }
 if(value==(uint64_t)INT64_MAX+1)return INT64_MIN;
 return negative?-(int64_t)value:(int64_t)value;
}
typedef int (MS *crt_sort_compare8)(const void *,const void *);
static void crt_swap8(uint8_t *left,uint8_t *right,size_t width){
 for(size_t byte=0;byte<width;++byte){
  uint8_t value=left[byte];
  left[byte]=right[byte];
  right[byte]=value;
 }
}
static void crt_sift_down8(uint8_t *base,size_t root,size_t count,size_t width,
                           crt_sort_compare8 compare){
 while(root<count/2){
  size_t child=root*2+1;
  if(child+1<count&&compare(base+child*width,base+(child+1)*width)<0)++child;
  if(compare(base+root*width,base+child*width)>=0)return;
  crt_swap8(base+root*width,base+child*width,width);
  root=child;
 }
}
static void MS f_qsort(void *base,size_t count,size_t width,crt_sort_compare8 compare){
 if(count<2)return;
 if(!base||!compare||!width||count>SIZE_MAX/width){*f__errno()=22;return;}
 for(size_t i=count/2;i;--i)crt_sift_down8(base,i-1,count,width,compare);
 while(--count){
  crt_swap8(base,(uint8_t*)base+count*width,width);
  crt_sift_down8(base,0,count,width,compare);
 }
}
static int MS __attribute__((target("sse2"))) f__finite(double value){
 uint64_t bits;
 memcpy(&bits,&value,sizeof(bits));
 return (bits&UINT64_C(0x7ff0000000000000))!=UINT64_C(0x7ff0000000000000);
}
typedef struct {int kind;const char *name;double argument,other,result;} math_error36;
static double __attribute__((target("sse2"))) root36(double value,const char *name){
 uint64_t bits;
 memcpy(&bits,&value,sizeof(bits));
 uint64_t magnitude=bits&UINT64_C(0x7fffffffffffffff);
 if((bits>>63)&&magnitude&&magnitude<=UINT64_C(0x7ff0000000000000)){
  math_error36 e={1,name,value,0,__builtin_nan("")};
  uint64_t fn=matherr8;
  if(!fn||!((int(MS*)(math_error36*))(uintptr_t)fn)(&e))*f__errno()=33;
  return e.result;
 }
 double root;
 __asm__("sqrtsd %1,%0":"=x"(root):"x"(value));
 return root;
}
static double MS __attribute__((target("sse2"))) f_sqrt(double value){
 return root36(value,"sqrt");
}
static float MS __attribute__((target("sse2"))) f_sqrtf(float value){
 return (float)root36(value,"sqrtf");
}
#ifdef ENGINE_M14
float engacer_math_acosf(float);
float engacer_math_atan2f(float,float);
float engacer_math_cosf(float);
float engacer_math_sinf(float);
#define CRT_FLOAT8 __attribute__((target("sse2")))
static uint32_t CRT_FLOAT8 float_magnitude8(float value){
 uint32_t bits;
 memcpy(&bits,&value,sizeof(bits));
 return bits&UINT32_C(0x7fffffff);
}
static float MS CRT_FLOAT8 f_acosf(float value){
 if(float_magnitude8(value)>UINT32_C(0x3f800000))*f__errno()=33;
 return engacer_math_acosf(value);
}
static float MS CRT_FLOAT8 f_atan2f(float y,float x){
 if(float_magnitude8(x)>UINT32_C(0x7f800000)||
    float_magnitude8(y)>UINT32_C(0x7f800000))*f__errno()=33;
 return engacer_math_atan2f(y,x);
}
static float MS CRT_FLOAT8 f_cosf(float value){
 if(float_magnitude8(value)>=UINT32_C(0x7f800000))*f__errno()=33;
 return engacer_math_cosf(value);
}
static float MS CRT_FLOAT8 f_sinf(float value){
 if(float_magnitude8(value)>=UINT32_C(0x7f800000))*f__errno()=33;
 return engacer_math_sinf(value);
}
#undef CRT_FLOAT8
#endif
static int MS f_memcmp(const void*a,const void*b,size_t n){return memcmp(a,b,n);}
static size_t MS f_strlen(const char*s){return strlen(s);}
static int MS f_strcmp(const char*a,const char*b){while(*a&&*a==*b){++a;++b;}return (uint8_t)*a-(uint8_t)*b;}
static int MS f_strncmp(const char *a,const char *b,size_t count){
 while(count){
  unsigned left=(unsigned char)*a++,right=(unsigned char)*b++;
  if(left!=right||!left)return (int)left-(int)right;
  --count;
 }
 return 0;
}
static int MS f_wcscmp(const WCHAR*a,const WCHAR*b){while(*a&&*a==*b){++a;++b;}return (int)*a-(int)*b;}
static char *MS f_strchr(const char*s,int c){do{if((uint8_t)*s==(uint8_t)c)return (char*)s;}while(*s++);return 0;}
static char *MS f_strcpy(char *dst,const char *src){
 char *p=dst;
 do{*p++=*src;}while(*src++);
 return dst;
}
static char *MS f_strncpy(char *dst,const char *src,size_t count){
 size_t i=0;
 while(i<count&&src[i]){dst[i]=src[i];++i;}
 while(i<count)dst[i++]=0;
 return dst;
}
static char *MS f_strcat(char *dst,const char *src){
 char *p=dst;
 while(*p)++p;
 do{*p++=*src;}while(*src++);
 return dst;
}
static WCHAR *MS f_wcscpy(WCHAR *dst,const WCHAR *src){
 WCHAR *p=dst;
 do{*p++=*src;}while(*src++);
 return dst;
}
static WCHAR *MS f_wcsncpy(WCHAR *dst,const WCHAR *src,size_t count){
 size_t i=0;
 while(i<count&&src[i]){dst[i]=src[i];++i;}
 while(i<count)dst[i++]=0;
 return dst;
}
static WCHAR *MS f_wcscat(WCHAR *dst,const WCHAR *src){
 WCHAR *p=dst;
 while(*p)++p;
 do{*p++=*src;}while(*src++);
 return dst;
}
static char *MS f_strrchr(const char*s,int c){
 const char *last=0;
 do{if((uint8_t)*s==(uint8_t)c)last=s;}while(*s++);
 return (char*)last;
}
static char *MS f_strstr(const char*a,const char*b){
 if(!*b)return (char*)a;
 for(;*a;++a){
  size_t i=0;
  while(b[i]&&a[i]==b[i])++i;
  if(!b[i])return (char*)a;
  if(!a[i])break;
 }
 return 0;
}
static WCHAR *MS f_wcsstr(const WCHAR*a,const WCHAR*b){
 if(!*b)return (WCHAR*)a;
 for(;*a;++a){
  size_t i=0;
  while(b[i]&&a[i]==b[i])++i;
  if(!b[i])return (WCHAR*)a;
  if(!a[i])break;
 }
 return 0;
}
static crt_file8 *MS f___iob_func(void){return iob8;}
static HANDLE MS f_GetStdHandle(int32_t kind);
static int MS f_ReadFile(HANDLE h,void *out,unsigned size,unsigned *got,void *overlapped);
static int MS f_WriteFile(HANDLE h,const void *in,unsigned size,unsigned *written,void *overlapped);
#ifdef ENGINE_M14
#include <engine/crterror36.h>
#include <engine/wincontrol36.h>
static unsigned MS f__controlfp(unsigned value,unsigned mask){return fp_control36(value,mask,0);}
static int MS f_MessageBoxW(HANDLE,const WCHAR*,const WCHAR*,unsigned);
static int error_mode36;
static int MS f__set_error_mode(int mode){
 int old=error_mode36;
 if((unsigned)mode>3){*f__errno()=22;return -1;}
 if(mode!=3)error_mode36=mode;
 return old;
}
#include "crt-legacy1413.inc"
#endif
static uint32_t MS f_GetLastError(void);

enum { CRT_EOF8=0x10, CRT_ERROR8=0x20 };
#ifdef ENGINE_M14
static int crt_stream_getc1413(crt_file8 *);
static int crt_stream_write1413(crt_file8 *,const void *,unsigned);
static int crt_stream_flush1413(crt_file8 *);
static int crt_stream_flush_all1413(void);
static int64_t crt_stream_handle1413(int);
#endif
static int crt_write8(crt_file8 *stream,const void *bytes,unsigned size){
#ifdef ENGINE_M14
 return crt_stream_write1413(stream,bytes,size);
#else
 if(stream!=iob8+1&&stream!=iob8+2)return -1;
 unsigned written=0;
 HANDLE handle=crt_std_handles8[stream-iob8];
 if(f_WriteFile(handle,bytes,size,&written,0)&&written==size)return 0;
 __atomic_fetch_or(&stream->flags,CRT_ERROR8,__ATOMIC_RELAXED);
 return -1;
#endif
}
static int MS f_fputc(int c,crt_file8 *stream){
 unsigned char byte=(unsigned char)c;
 return crt_write8(stream,&byte,1)<0?-1:byte;
}
static int MS f_fputs(const char *text,crt_file8 *stream){
 size_t size=strlen(text);
 return size>UINT32_MAX?-1:crt_write8(stream,text,(unsigned)size);
}
static int MS f_fflush(crt_file8 *stream){
 if(stream==iob8||stream==iob8+1||stream==iob8+2){
#ifdef ENGINE_M14
  if(stream->bufsiz)return crt_stream_flush1413(stream);
#endif
  return 0;
 }
 if(!stream){
#ifdef ENGINE_M14
  return crt_stream_flush_all1413();
#else
  return 0;
#endif
 }
#ifdef ENGINE_M14
 return crt_stream_flush1413(stream);
#else
 return -1;
#endif
}
static int MS f_fgetc(crt_file8 *stream){
#ifdef ENGINE_M14
 return crt_stream_getc1413(stream);
#else
 if(stream!=iob8)return -1;
 if(__atomic_load_n(&stream->flags,__ATOMIC_RELAXED)&CRT_EOF8)return -1;
 unsigned char byte;
 unsigned got=0;
 if(f_ReadFile(crt_std_handles8[0],&byte,1,&got,0)){
  if(got==1)return byte;
 }else if(f_GetLastError()!=109){ /* ERROR_BROKEN_PIPE is end of input. */
  __atomic_fetch_or(&stream->flags,CRT_ERROR8,__ATOMIC_RELAXED);
  return -1;
 }
 __atomic_fetch_or(&stream->flags,CRT_EOF8,__ATOMIC_RELAXED);
 return -1;
#endif
}
#ifdef ENGINE_M14
static int MS f__isatty(int fd);
#else
static int MS f__isatty(int fd){return fd>=0&&fd<3;}
#endif
static int64_t MS f__get_osfhandle(int fd){
 if(fd>=0&&fd<3)return (int64_t)crt_std_handles8[fd];
#ifdef ENGINE_M14
 return crt_stream_handle1413(fd);
#else
 return -1;
#endif
}
static WCHAR *MS f_GetCommandLineW(void){return command8;}
static char *MS f_GetCommandLineA(void){return command_utf8;}
static uint32_t MS f_GetLastError(void){return *(volatile uint32_t*)(uintptr_t)(teb142()+0x68);}
static void MS f_SetLastError(uint32_t error){last8(error);}
static uint32_t MS f_GetCurrentProcessId(void){return *(volatile uint32_t*)(uintptr_t)(teb142()+0x40);}
static uint32_t MS f_GetCurrentThreadId(void){return tid142();}
static unsigned MS f_EventActivityIdControl(unsigned operation,void *activity){
 unsigned access;
 switch(operation){
 case 1:case 3:case 5:access=2;break;
 case 2:access=1;break;
 case 4:access=3;break;
 default:return 87;
 }
 if(!activity||sys8(W8_SYS_ACCESS,(uintptr_t)activity,16,access,0,0))return 87;
 uint64_t *current=activity_ids8[tid142()&255],previous[2];
 if(operation==1){memcpy(activity,current,16);return 0;}
 if(operation==2){memcpy(current,activity,16);return 0;}
 if(operation==4){
  memcpy(previous,current,16);
  memcpy(current,activity,16);
  memcpy(activity,previous,16);
  return 0;
 }

 /* Process IDs are unique until restart; reserve a sequence per process. */
 uint64_t sequence=__atomic_load_n(&activity_sequence8,__ATOMIC_RELAXED);
 do{
  if(sequence==UINT64_C(0x3fffffffffffffff))return 8;
 }while(!__atomic_compare_exchange_n(&activity_sequence8,&sequence,sequence+1,0,
                                     __ATOMIC_RELAXED,__ATOMIC_RELAXED));
 ++sequence;
 uint64_t generated[2]={((uint64_t)job8->process_id)|UINT64_C(0x8000000000000000),
                        ((sequence&~UINT64_C(63))<<2)|UINT64_C(0x80)|(sequence&63)};
 if(operation==3)memcpy(activity,generated,16);
 else{
  memcpy(activity,current,16);
  memcpy(current,generated,16);
 }
 return 0;
}
static HANDLE MS f_GetCurrentProcess(void){return UINT64_MAX;}
static HANDLE MS f_GetCurrentThread(void){return UINT64_MAX-1;}
static HANDLE MS f_GetStdHandle(int32_t kind){
#ifdef ENGINE_M14
 unsigned at=kind==-10?0:kind==-11?1:kind==-12?2:3;if(at==3){last8(87);return UINT64_MAX;}return __atomic_load_n(std_handles147+at,__ATOMIC_ACQUIRE);
#else
 uint64_t base=__atomic_load_n(&console_base1411,__ATOMIC_ACQUIRE);
 unsigned slot=kind==-10?1:kind==-11?2:kind==-12?3:0;
 return !slot?UINT64_MAX:base==UINT64_MAX?0:base+slot;
#endif
}
static uint32_t MS f_GetTickCount(void){return (uint32_t)sys8(W8_SYS_TIME,0,0,0,0,0);}
#ifdef ENGINE_M14
/* HPET starts at zero at boot. Engacer currently has no suspend state. */
static int MS f_QueryUnbiasedInterruptTime(uint64_t *out){
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 *out=sys8(W8_SYS_TIME,0,0,0,0,0)*UINT64_C(10000);
 return 1;
}
/* Uptime and unbiased uptime share the boot clock until suspend is supported. */
static void MS f_QueryInterruptTime(uint64_t *out){
 (void)f_QueryUnbiasedInterruptTime(out);
}
static void MS f_QueryUnbiasedInterruptTimePrecise(uint64_t *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return;}
 uint64_t hz=0,ticks=sys8(W8_SYS_TIME,2,(uintptr_t)&hz,0,0,0);
 if(!hz||hz>UINT64_MAX/10000000){last8(50);return;}
 *out=(ticks/hz)*10000000+(ticks%hz)*10000000/hz;
}
static int MS f_K32EnumProcessModules(HANDLE process,uint64_t *modules,unsigned bytes,unsigned *needed){
 if(process!=UINT64_MAX){last8(process?50:6);return 0;}
 unsigned capacity=bytes/sizeof(*modules);
 if(!needed||sys8(W8_SYS_ACCESS,(uintptr_t)needed,sizeof(*needed),2,0,0)||
    (capacity&&(!modules||sys8(W8_SYS_ACCESS,(uintptr_t)modules,capacity*sizeof(*modules),2,0,0)))){
  last8(998);return 0;
 }
 *needed=pe8_snapshot36(modules,capacity)*sizeof(*modules);
 return 1;
}
static uint64_t MS f_GetTickCount64(void){return sys8(W8_SYS_TIME,0,0,0,0,0);}
#endif
static int32_t MS f_clock(void){
 uint64_t now=sys8(W8_SYS_TIME,0,0,0,0,0);
 if(now<process_started8||now-process_started8>INT32_MAX)return -1;
 return (int32_t)(now-process_started8);
}
static int MS f_QueryPerformanceCounter(uint64_t*out){
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 *out=sys8(W8_SYS_TIME,2,0,0,0,0);
 return 1;
}
static int MS f_QueryPerformanceFrequency(uint64_t*out){
 if(!out){last8(87);return 0;}
 if((int64_t)sys8(W8_SYS_TIME,2,(uintptr_t)out,0,0,0)<0){last8(998);return 0;}
 return 1;
}
static void MS f_GetSystemTimeAsFileTime(uint64_t*out){if(out)*out=sys8(W8_SYS_TIME,1,0,0,0,0);}
static int64_t MS f_time(int64_t *out){
 if(out&&sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return -1;
 const uint64_t unix_epoch=UINT64_C(116444736000000000);
 uint64_t ticks=sys8(W8_SYS_TIME,1,0,0,0,0);
 uint64_t seconds=ticks>=unix_epoch?(ticks-unix_epoch)/10000000:UINT64_MAX;
 int64_t result=seconds<=UINT64_C(32535215999)?(int64_t)seconds:-1;
 if(out)*out=result;
 return result;
}
#include "version-mask148.h"
#include "version-profile148.h"
static uint64_t MS f_VerSetConditionMask(uint64_t mask,uint32_t type,uint8_t condition){return version_mask148(mask,type,condition);}
static uint32_t MS f_GetVersion(void){return win_version36();}
static int version_info8(void *data,unsigned base_size,unsigned extended_size){
 if(!data||sys8(W8_SYS_ACCESS,(uintptr_t)data,sizeof(uint32_t),1,0,0)){
  last8(87);return 0;
 }
 uint32_t *fields=data;
 unsigned bytes=fields[0];
 if((bytes!=base_size&&bytes!=extended_size)
    ||sys8(W8_SYS_ACCESS,(uintptr_t)data,bytes,2,0,0)){
  last8(87);return 0;
 }
 version_profile148(data,bytes,extended_size);
 return 1;
}
static int MS f_GetVersionExA(void *data){return version_info8(data,148,156);}
static int MS f_GetVersionExW(void *data){return version_info8(data,276,284);}
#ifdef ENGINE_M14
static void *MS f_RtlGetCurrentPeb(void){return (void *)(uintptr_t)W8_PEB;}
static int32_t MS f_RtlGetVersion(void *info){
 return f_GetVersionExW(info)?0:(int32_t)0xc000000d;
}
#endif
#include "version-compare148.h"
static int MS f_VerifyVersionInfoW(const void*data,unsigned types,uint64_t mask){
 if(!data||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)data,284,1,0,0)||*(const uint32_t*)data!=284){last8(87);return 0;}
 const uint32_t*n=data;const uint16_t*words=data;const uint8_t*bytes=data;
 uint32_t requested[8]={n[2],n[1],n[3],n[4],words[139],words[138],words[140],bytes[282]};
 /* The established compatibility profile, not the actual host Windows version.
  * This predicate never substitutes for feature discovery or API qualification. */
 const uint32_t current[8]={windows_minor148,windows_major148,windows_build148,windows_platform148,0,0,0,windows_product148};
 unsigned status=version_compare148(current,requested,types,mask);if(status){last8(status);return 0;}return 1;
}
static void MS f_GetSystemInfo(void*out){
 int64_t status=(int64_t)sys8(W8_SYS_INFO,W8_INFO_PROCESSOR36,(uintptr_t)out,0,0,0);
 if(status<0)last8((unsigned)-status);
}
static int MS f_GetProcessAffinityMask(HANDLE p,uint64_t*process,uint64_t*system){
 int64_t status=(int64_t)sys8(W8_SYS_INFO,W8_INFO_AFFINITY36,p,(uintptr_t)process,(uintptr_t)system,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
#ifdef ENGINE_M14
static unsigned MS f_WTSGetActiveConsoleSessionId(void){
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,0,W8_PROCESS_ACTIVE_CONSOLE1413,0,0,0);
 return result<0?UINT32_MAX:(unsigned)result;
}
typedef struct {
 uint32_t size,type,id;
 uint16_t group;
 uint8_t logical,core,cache,node,efficiency,flags;
 uint32_t scheduling;
 uint64_t tag;
} cpu_set_info36;
_Static_assert(sizeof(cpu_set_info36)==32,"CPU set ABI");
static int MS f_GetSystemCpuSetInformation(cpu_set_info36 *out,unsigned capacity,unsigned *needed,
                                             HANDLE process,unsigned flags){
 if(flags||!needed){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)needed,sizeof(*needed),2,0,0)){last8(998);return 0;}
 uint64_t allowed,online;
 if(!f_GetProcessAffinityMask(process?process:UINT64_MAX,&allowed,&online))return 0;
 // Engacer schedules Windows processes on a single logical worker.
 // Do not infer guest scheduling topology from host CPUID.
 if(!online||(online&(online-1))){last8(50);return 0;}
 *needed=sizeof(*out);
 if(capacity<sizeof(*out)){last8(122);return 0;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(998);return 0;}
 unsigned logical=(unsigned)__builtin_ctzll(online);
 // No exclusive allocations. ID is stable within the scheduler group.
 *out=(cpu_set_info36){.size=sizeof(*out),.id=logical+1,.logical=(uint8_t)logical};
 return 1;
}
#endif
static int MS f_SetProcessAffinityMask(HANDLE p,uint64_t mask){if(p!=UINT64_MAX||mask!=1){last8(87);return 0;}return 1;}
static uint64_t MS f_SetThreadAffinityMask(HANDLE p,uint64_t mask){if((p!=UINT64_MAX-1&&p!=1)||mask!=1){last8(87);return 0;}return 1;}
typedef struct {uint64_t mask;uint16_t group,reserved[3];} group_affinity1411;
typedef struct {uint64_t mask;uint32_t relationship,padding;uint64_t data[2];} processor_relation1411;

static int active_affinity_thread1411(HANDLE thread){
 return (int64_t)sys8(W8_SYS_THREAD_STATUS,thread,0,0,0,0)==259;
}

static int MS f_SetThreadGroupAffinity(HANDLE thread,const group_affinity1411 *input,
                                      group_affinity1411 *previous){
 if(!input||sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0)||
    (previous&&sys8(W8_SYS_ACCESS,(uintptr_t)previous,sizeof(*previous),2,0,0))){
  last8(998);return 0;
 }
 if(input->group||input->mask>1||input->reserved[0]||input->reserved[1]||input->reserved[2]){
  last8(87);return 0;
 }
 if(!active_affinity_thread1411(thread)){last8(6);return 0;}
 if(previous)*previous=(group_affinity1411){.mask=1};
 return 1;
}

static unsigned MS f_SetThreadIdealProcessor(HANDLE thread,unsigned processor){
 if(processor&&processor!=64){last8(87);return UINT32_MAX;}
 if(!active_affinity_thread1411(thread)){last8(6);return UINT32_MAX;}
 return 0;
}

static unsigned MS f_GetCurrentProcessorNumber(void){return 0;}
static int MS f_GetNumaHighestNodeNumber(unsigned *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0; /* The compatibility profile exposes one logical processor. */
 return 1;
}

static int MS f_GetLogicalProcessorInformation(processor_relation1411 *out,unsigned *bytes){
 static const processor_relation1411 relations[]={
  {.mask=1,.relationship=0}, {.mask=1,.relationship=1}, {.mask=1,.relationship=3}
 };
 if(!bytes||sys8(W8_SYS_ACCESS,(uintptr_t)bytes,sizeof(*bytes),3,0,0)){last8(998);return 0;}
 unsigned capacity=*bytes;
 *bytes=sizeof(relations);
 if(!out||capacity<sizeof(relations)){last8(122);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(relations),2,0,0)){last8(998);return 0;}
 memcpy(out,relations,sizeof(relations));
 return 1;
}
#ifdef ENGINE_M14
#include "processor-ex1411.inc"
#endif
static int MS f_GlobalMemoryStatusEx(void *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,64,3,0,0)||*(uint32_t *)out!=64){
  last8(87);return 0;
 }
 uint64_t total=sys8(W8_SYS_INFO,1,0,0,0,0),free=sys8(W8_SYS_INFO,2,0,0,0,0);
 uint64_t virtual_memory[2]={32*1024*1024,32*1024*1024};
#ifdef ENGINE_M14
 if((int64_t)sys8(W8_SYS_VMINFO,(uintptr_t)virtual_memory,1,0,0,0)<0){
  last8(998);return 0;
 }
#endif
 uint64_t *values=out;
 *(uint32_t *)((uint8_t *)out+4)=total?(uint32_t)((total-free)*100/total):0;
 values[1]=total;values[2]=free;values[3]=total;values[4]=free;
 values[5]=virtual_memory[0];values[6]=virtual_memory[1];values[7]=0;
 return 1;
}
static uint64_t MS f_GetLargePageMinimum(void){return 0;}
#include "memory-protect145.inc"
static int tls_live8(unsigned i){
 return i<TLS_SLOTS8&&(tls_used8[i/64]&(UINT64_C(1)<<(i%64)));
}
/* Native AMD64 code may read the dynamic TLS slots directly through GS. */
static uint64_t *tls_value_slot8(uint64_t teb,unsigned row,unsigned i){
 if(i<TLS_FIXED8)return (uint64_t*)(uintptr_t)(teb+0x1480)+i;
 return tls_values8[row]+(i-TLS_FIXED8);
}
static unsigned MS f_TlsAlloc(void){
 lock_enter142(&tls_lock142);
 for(unsigned word=0;word<TLS_SLOTS8/64;++word){
  uint64_t free_slots=~tls_used8[word];
  if(!free_slots)continue;
  unsigned bit=(unsigned)__builtin_ctzll(free_slots);
  tls_used8[word]|=UINT64_C(1)<<bit;
  lock_leave142(&tls_lock142);
  return word*64+bit;
 }
 lock_leave142(&tls_lock142);
 last8(259);
 return UINT32_MAX;
}
static int MS f_TlsFree(unsigned i){
 lock_enter142(&tls_lock142);
 int valid=tls_live8(i);
 if(valid){
  tls_used8[i/64]&=~(UINT64_C(1)<<(i%64));
  if(i<TLS_FIXED8){
   w8_thread_snapshot threads[16];
   if((int64_t)sys8(W8_SYS_THREAD_LIST,(uintptr_t)threads,0,0,0,0)<0)
    fail8("Windows dynamic TLS ownership could not be read.");
   for(unsigned t=0;t<16;++t)
    if(threads[t].teb)*tls_value_slot8(threads[t].teb,0,i)=0;
  }else{
   for(unsigned t=0;t<16;++t)tls_values8[t][i-TLS_FIXED8]=0;
  }
 }
 lock_leave142(&tls_lock142);
 if(!valid)last8(87);
 return valid;
}
static uint64_t MS f_TlsGetValue(unsigned i){
 lock_enter142(&tls_lock142);
 int valid=tls_live8(i);
 uint64_t value=valid?*tls_value_slot8(teb142(),tid142()&255,i):0;
 lock_leave142(&tls_lock142);
 last8(valid?0:87);
 return value;
}
static int MS f_TlsSetValue(unsigned i,uint64_t value){
 lock_enter142(&tls_lock142);
 int valid=tls_live8(i);
 if(valid){
  uint64_t teb=teb142();
  unsigned row=tid142()&255;
  if(i>=TLS_FIXED8)*(uint64_t*)(uintptr_t)(teb+0x1780)=(uintptr_t)tls_values8[row];
  *tls_value_slot8(teb,row,i)=value;
 }
 lock_leave142(&tls_lock142);
 if(!valid)last8(87);
 return valid;
}
#ifdef ENGINE_M14
#include "fls147.inc"
#endif
#ifdef ENGINE_M14
#include "processor147.h"
static int MS f_IsProcessorFeaturePresent(unsigned feature){return query_processor147(feature);}
#include "slist147.inc"
#else
static int MS f_IsProcessorFeaturePresent(unsigned feature){uint32_t a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1u),"c"(0));if(feature==6)return !!(d&(1u<<25));if(feature==10)return !!(d&(1u<<26));if(feature==13)return !!(d&(1u<<0));if(feature==17)return !!(c&(1u<<0));if(feature==23)return !!(c&(1u<<23));return 0;}
#endif
#ifdef ENGINE_M14
/* The scheduler already provides a fixed quantum. Only accept that
 * resolution, and require matching releases within this process. */
static unsigned period_requests8;
static unsigned MS f_timeBeginPeriod(unsigned ms){
 if(ms!=W8_CLOCK_QUANTUM_MS)return 97;
 unsigned n=__atomic_load_n(&period_requests8,__ATOMIC_RELAXED);
 while(n!=UINT32_MAX)
  if(__atomic_compare_exchange_n(&period_requests8,&n,n+1,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))return 0;
 return 97;
}
static unsigned MS f_timeEndPeriod(unsigned ms){
 if(ms!=W8_CLOCK_QUANTUM_MS)return 97;
 unsigned n=__atomic_load_n(&period_requests8,__ATOMIC_RELAXED);
 while(n)
  if(__atomic_compare_exchange_n(&period_requests8,&n,n-1,0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))return 0;
 return 97;
}
static unsigned MS f_timeGetDevCaps(unsigned *caps,unsigned size){
 if(size<8||sys8(W8_SYS_ACCESS,(uintptr_t)caps,8,2,0,0))return 97;
 caps[0]=caps[1]=W8_CLOCK_QUANTUM_MS;
 return 0;
}
static int MS f_ProcessPrng(void *output,uint64_t bytes){
 if(!bytes)return 1;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)output,bytes,2,0,0))return 0;
 while(bytes){
  unsigned n=bytes>65536?65536:(unsigned)bytes;
  if(!hardware_random8(output,n))return 0;
  output=(unsigned char*)output+n;
  bytes-=n;
 }
 return 1;
}
#endif
static int MS f_SystemFunction036(void *out,unsigned bytes){return hardware_random8(out,bytes);}
static uint64_t pointer_cookie1411;
static uint64_t process_pointer_cookie1411(void){
 uint64_t cookie=__atomic_load_n(&pointer_cookie1411,__ATOMIC_ACQUIRE);
 if(cookie)return cookie;
 uint64_t generated;
 if(!f_SystemFunction036(&generated,sizeof(generated))||!generated){
  uint32_t low,high;
  __asm__ volatile("rdtsc":"=a"(low),"=d"(high));
  /* Pointer encoding remains available on CPUs without hardware randomness.
   * This timing-based obfuscation is not an entropy source for other APIs. */
  generated=((uint64_t)high<<32)|low;
  generated^=sys8(W8_SYS_TIME,1,0,0,0,0);
  generated^=(uint64_t)job8->process_id*UINT64_C(0x9e3779b97f4a7c15);
  generated=(generated^(generated>>30))*UINT64_C(0xbf58476d1ce4e5b9);
  generated=(generated^(generated>>27))*UINT64_C(0x94d049bb133111eb);
  generated^=generated>>31;
  if(!generated)generated=1;
 }
 if(__atomic_compare_exchange_n(&pointer_cookie1411,&cookie,generated,0,
                                 __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return generated;
 return cookie;
}
static void *MS f_EncodePointer(const void *pointer){
 uint64_t cookie=process_pointer_cookie1411(),value=(uintptr_t)pointer^cookie;
 unsigned count=(unsigned)cookie&63;
 return (void*)(uintptr_t)((value>>count)|(value<<((64-count)&63)));
}
static void *MS f_DecodePointer(const void *pointer){
 uint64_t cookie=process_pointer_cookie1411(),value=(uintptr_t)pointer;
 unsigned count=(unsigned)cookie&63;
 return (void*)(uintptr_t)(((value<<count)|(value>>((64-count)&63)))^cookie);
}
static void *MS f_SysAllocStringByteLen(const char*s,unsigned bytes){if(bytes>16*1024*1024)return 0;uint8_t*p=alloc8((size_t)bytes+6);if(!p)return 0;*(uint32_t*)p=bytes;if(s)memcpy(p+4,s,bytes);else memset(p+4,0,bytes);p[4+bytes]=p[5+bytes]=0;return p+4;}
static WCHAR *MS f_SysAllocStringLen(const WCHAR*s,unsigned len){if(len>8*1024*1024)return 0;return f_SysAllocStringByteLen((const char*)s,len*2);}
static WCHAR *MS f_SysAllocString(const WCHAR*s){return s?f_SysAllocStringLen(s,wlen8(s)):0;}
static void MS f_SysFreeString(void*s){if(s)free8((uint8_t*)s-4);}
static unsigned MS f_SysStringLen(const void*s){return s?(*(const uint32_t*)((const uint8_t*)s-4))/2:0;}
static unsigned MS f_SysStringByteLen(const void*s){return s?*(const uint32_t*)((const uint8_t*)s-4):0;}
#include <engine/winvariant36.h>
static int MS f_VariantClear(void *v){
 if(!v)return (int)0x80070057u;
 uint16_t type=*(uint16_t*)v;
 unsigned error=variant_check36(type);
 if(error)return (int)error;
 if(type==8)f_SysFreeString(*(void**)((uint8_t*)v+8));
 *(uint16_t*)v=0;
 return 0;
}
static int MS f_VariantCopy(void *out,const void *in){
 if(!out||!in)return (int)0x80070057u;
 uint16_t type=*(const uint16_t*)in;
 unsigned error=variant_check36(type);
 if(error||out==in)return (int)error;
 void *copy=0;
 if(type==8){
  const void *s=*(void*const*)((const uint8_t*)in+8);
  if(s&&!(copy=f_SysAllocStringByteLen(s,f_SysStringByteLen(s))))return (int)0x8007000eu;
 }
 int status=f_VariantClear(out);
 if(status){f_SysFreeString(copy);return status;}
 memcpy(out,in,24);
 if(type==8)*(void**)((uint8_t*)out+8)=copy;
 return 0;
}

#ifdef ENGINE_M14
#include "ole-error1411.inc"
#include "ole-array1411.inc"
#include "ole-variant1411.inc"
typedef struct {uint16_t reserved;uint8_t scale,sign;uint32_t high;uint64_t low;} decimal1411;
static int MS f_VarCyFromDec(const decimal1411 *input,int64_t *out){
 if(!input||!out||sys8(W8_SYS_ACCESS,(uintptr_t)input,sizeof(*input),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0))return (int)0x80070057u;
 decimal1411 value=*input;
 if(value.scale>28||(value.sign&~128u))return (int)0x80070057u;
 const int overflow=(int)0x8002000au;
 uint64_t limit=value.sign?UINT64_C(0x8000000000000000):INT64_MAX;
 uint64_t magnitude=value.low;
 if(value.scale<4){
  if(value.high)return overflow;
  for(unsigned scale=value.scale;scale<4;++scale){
   if(magnitude>limit/10)return overflow;
   magnitude*=10;
  }
 }else if(value.scale>4){
  uint32_t limbs[]={(uint32_t)value.low,(uint32_t)(value.low>>32),value.high};
  unsigned sticky=0,remainder=0;
  for(unsigned scale=value.scale;scale>4;--scale){
   sticky|=remainder;
   remainder=0;
   for(unsigned i=3;i;--i){
    uint64_t partial=((uint64_t)remainder<<32)|limbs[i-1];
    limbs[i-1]=(uint32_t)(partial/10);
    remainder=(unsigned)(partial%10);
   }
  }
  if(limbs[2])return overflow;
  magnitude=((uint64_t)limbs[1]<<32)|limbs[0];
  unsigned round=remainder>5||(remainder==5&&(sticky||(magnitude&1)));
  if(magnitude>limit||(round&&magnitude==limit))return overflow;
  magnitude+=round;
 }else if(value.high)return overflow;
 if(magnitude>limit)return overflow;
 *out=value.sign?(int64_t)(UINT64_C(0)-magnitude):(int64_t)magnitude;
 return 0;
}
#endif

static int64_t file_api143(HANDLE handle,unsigned operation,uint64_t a,uint64_t b){
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,handle,operation,a,b,0);if(result<0)last8((unsigned)-result);return result;
}
typedef struct {uint64_t internal,high;uint32_t offset,offset_high;uint64_t event;} overlapped143;
#ifdef ENGINE_M14
static unsigned MS f_RtlNtStatusToDosError(uint32_t);
static int32_t driver_control_buffers1413(const char *,HANDLE,unsigned,const void *,uint32_t,void *,uint32_t,uint32_t *,const void *);
static unsigned usb_file_handle1413(HANDLE handle){return (handle>>62)==1;}
static int MS f_SetEvent(HANDLE handle);
static int MS f_ResetEvent(HANDLE handle);
static unsigned MS f_WaitForSingleObject(HANDLE handle,unsigned timeout);

static int file_overlapped1411(HANDLE handle,void *buffer,unsigned size,unsigned *transferred,
                               overlapped143 *overlapped,unsigned write){
 if((handle&UINT64_C(0xfffffffff0000000))!=W8_FILE_TAG143){last8(50);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)overlapped,sizeof(*overlapped),3,0,0)||
    (transferred&&sys8(W8_SYS_ACCESS,(uintptr_t)transferred,sizeof(*transferred),2,0,0))||
    (size&&sys8(W8_SYS_ACCESS,(uintptr_t)buffer,size,write?1:2,0,0))){
  last8(998);return 0;
 }
 if(transferred)*transferred=0;
 uint64_t start=((uint64_t)overlapped->offset_high<<32)|overlapped->offset;
 if(size>UINT64_MAX-start){last8(87);return 0;}
 HANDLE event=overlapped->event;
 if(event&&!f_ResetEvent(event))return 0;
 unsigned total=0,error=0;
 do{
  unsigned chunk=size-total;
  if(chunk>4096)chunk=4096;
  int64_t count=(int64_t)sys8(W8_SYS_FILE_OP143,handle,
                             write?W8_FILE_WRITE_AT1411:W8_FILE_READ_AT1411,
                             (uintptr_t)buffer+total,chunk,start+total);
  if(count<0){error=(unsigned)-count;break;}
  total+=(unsigned)count;
  if((unsigned)count<chunk){
   if(!total)error=write?29:38;
   break;
  }
 }while(total<size);
 overlapped->high=total;
 overlapped->internal=error?0xc0070000u|error:0;
 if(transferred)*transferred=total;
 if(event)f_SetEvent(event);
 if(error){last8(error);return 0;}
 return 1;
}

static unsigned MS f_WaitForSingleObjectEx(HANDLE,unsigned,int);
static int MS f_GetOverlappedResultEx(HANDLE handle,const volatile overlapped143 *overlapped,
                                      unsigned *transferred,unsigned timeout,int alertable){
 if(!overlapped||!transferred){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)overlapped,sizeof(*overlapped),1,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)transferred,sizeof(*transferred),2,0,0)){
  last8(998);return 0;
 }
 if(pipe_handle147(handle)){
  if(pipe_api147(WPIPE_QUERY147,handle,0,0)<0)return 0;
 }else if(usb_file_handle1413(handle)){
  if(pe8_usb_query_file1413(handle)<0){last8(6);return 0;}
 }else if(file_api143(handle,4,0,0)<0)return 0;
 unsigned status=(unsigned)overlapped->internal;
 if(status==0x103&&timeout){
  HANDLE event=overlapped->event&~UINT64_C(1);
  if(!event){last8(50);return 0;}
  unsigned result=f_WaitForSingleObjectEx(event,timeout,alertable);
  if(result){if(result!=UINT32_MAX)last8(result);return 0;}
  status=(unsigned)overlapped->internal;
 }
 if(status==0x103){last8(996);return 0;}
 *transferred=(unsigned)overlapped->high;
 if(status==0xc0000120u){last8(995);return 0;}
 if(status){last8((status>>16)==0xc007?status&0xffff:31);return 0;}
 return 1;
}
static int MS f_GetOverlappedResult(HANDLE handle,const overlapped143 *overlapped,
                                     unsigned *transferred,int wait){
 return f_GetOverlappedResultEx(handle,overlapped,transferred,wait?UINT32_MAX:0,0);
}
#endif
static w8_file_request143 file_request36(unsigned access,unsigned share,unsigned creation,
                                          unsigned flags,unsigned inherit){
 w8_file_request143 request={.access=((access&0x80000000u)?9u:0u)|((access&0x40000000u)?18u:0u)|((access&0x10000u)||(flags&0x04000000u)?4u:0u)|((access&0x80u)?8u:0u)|((access&0x100u)?16u:0u),.share=share,.creation=creation,.flags=flags&0x040001a7u};
#ifdef ENGINE_M14
 if(access&0xe0020000u)request.access|=W8_FILE_READ_CONTROL36;
 if(access&0x40000u)request.access|=W8_FILE_WRITE_DAC36;
#endif
 if(access&0x20000000u)request.access|=W8_FILE_EXECUTE1411|8u;
 if(access&0x20u)request.access|=W8_FILE_EXECUTE1411;
 if(inherit)request.flags|=W8_FILE_OPEN_INHERIT1411;
#ifdef ENGINE_M14
 request.flags|=flags&W8_FILE_OPEN_OVERLAPPED1413;
#endif
 return request;
}
#ifdef ENGINE_M14
#include "ntio36.inc"
#endif
#ifdef ENGINE_M14
#include "serial36.inc"
#endif
static HANDLE MS f_CreateFileW(const WCHAR*name,unsigned access,unsigned share,void*security,unsigned creation,unsigned flags,HANDLE template){
 unsigned inherit=0;
 if(template){last8(50);return UINT64_MAX;}
 if(security){
#ifdef ENGINE_M14
  const pipe_security147 *attributes=security;
  if(sys8(W8_SYS_ACCESS,(uintptr_t)attributes,sizeof(*attributes),1,0,0)){last8(998);return UINT64_MAX;}
  if(attributes->size!=sizeof(*attributes)){last8(87);return UINT64_MAX;}
  if(attributes->descriptor){last8(50);return UINT64_MAX;}
  inherit=attributes->inherit!=0;
#else
  last8(50);return UINT64_MAX;
#endif
 }
 if(access&~0xe00701a0u||share&~7u){last8(87);return UINT64_MAX;}
#ifdef ENGINE_M14
 if(serial_name36(name)){
  if(creation!=3||share){last8(87);return UINT64_MAX;}
  if(inherit||(flags&~0x80u)||(access&~0xc0000000u)){last8(50);return UINT64_MAX;}
  int64_t result=(int64_t)sys8(W8_SYS_UART36,0,((access>>31)&1u)|((access>>29)&2u),0,0,0);
  if(result<0){last8((unsigned)-result);return UINT64_MAX;}return (HANDLE)result;
 }
 unsigned usb_access=((access>>31)&1u)|((access>>29)&2u);
 int64_t usb=pe8_usb_open1413(name,usb_access,creation,flags,inherit);
 if(usb){last8(usb<0?(unsigned)-usb:0);return usb<0?UINT64_MAX:(HANDLE)usb;}
 char device[8];
 if(name&&utf16_to8(name,device,sizeof(device))>=0&&!case8(device,"CONOUT$"))
  return console_output_open(access,creation,inherit);
 wpipe_named1411 pipe={.access=((access>>31)&1u)|((access>>29)&2u)};
 unsigned pipe_error=named_pipe_name1411(name,&pipe);
 if(pipe_error!=161){
  if(inherit){last8(50);return UINT64_MAX;}
  if(pipe_error||creation!=3||flags&~128u){last8(pipe_error?pipe_error:50);return UINT64_MAX;}
  int64_t status=pipe_api147(WPIPE_NAMED_OPEN1411,(uintptr_t)&pipe,0,0);
  return status<0?UINT64_MAX:(HANDLE)status;
 }
#endif
 unsigned allowed_flags=0x1c0001a7u;
#ifdef ENGINE_M14
 allowed_flags|=0x40000000u;
 /* FILE_FLAG_BACKUP_SEMANTICS is also used when opening ordinary files.
  * The caller retains its usual access checks. No backup privilege is granted. */
 if(creation==3)allowed_flags|=0x02000000u;
#endif
 if(flags&~allowed_flags){last8(50);return UINT64_MAX;}
 /* READ_CONTROL grants no data I/O. Sequential and random access are cache hints. */
 w8_file_request143 request=file_request36(access,share,creation,flags,inherit);
 if(!nativepath8(name,request.path))return UINT64_MAX;
 w8_file_info info;int exists=!stat8(request.path,&info);
 int64_t result=(int64_t)sys8(W8_SYS_FILE_OPEN143,(uint64_t)&request,0,0,0,0);if(result<0){last8((unsigned)-result);return UINT64_MAX;}
 last8(exists&&(creation==2||creation==4)?183:0);return (HANDLE)result;
}
static int MS f_ReadFile(HANDLE h,void*out,unsigned size,unsigned*got,void*overlapped){
#ifdef ENGINE_M14
 if(serial_handle36(h))return serial_transfer36(h,out,size,got,overlapped,0);
 if(overlapped)return file_overlapped1411(h,out,size,got,overlapped,0);
#endif
 if(got)*got=0;if(!got||overlapped){last8(87);return 0;}
#ifdef ENGINE_M14
 if(pipe_handle147(h))return pipe_read147(h,out,size,got);
#endif
 if(console_slot1411(h)==0)return 1;
 unsigned total=0;while(total<size){unsigned count=size-total;if(count>4096)count=4096;int64_t read=file_api143(h,1,(uint64_t)(uintptr_t)((uint8_t*)out+total),count);if(read<0){*got=total;return 0;}total+=(unsigned)read;if((unsigned)read<count)break;}
 if(!size&&file_api143(h,1,(uint64_t)(uintptr_t)out,0)<0)return 0;*got=total;return 1;
}
static int MS f_WriteFile(HANDLE h,const void*in,unsigned size,unsigned*written,void*overlapped){
#ifdef ENGINE_M14
 if(serial_handle36(h))return serial_transfer36(h,(void*)in,size,written,overlapped,1);
 if(overlapped)return file_overlapped1411(h,(void *)in,size,written,overlapped,1);
#endif
 if(written)*written=0;if(!written||overlapped){last8(87);return 0;}
#ifdef ENGINE_M14
 if(pipe_handle147(h))return pipe_write147(h,in,size,written);
#endif
 if(console_slot1411(h)>0){const uint8_t*p=in;unsigned remain=size;while(remain){unsigned n=remain>4096?4096:remain;if((int64_t)sys8(W8_SYS_OUTPUT,(uint64_t)p,n,(uint64_t)console_slot1411(h),0,0)<0){last8(29);return 0;}p+=n;remain-=n;}*written=size;return 1;}
#ifdef ENGINE_M14
 if(size>65536){int64_t result=file_api143(h,W8_FILE_WRITE148,(uint64_t)(uintptr_t)in,size);if(result!=-50){if(result<0)return 0;*written=(unsigned)result;return 1;}}
#endif
 unsigned total=0;while(total<size){unsigned count=size-total;if(count>4096)count=4096;int64_t n=file_api143(h,2,(uint64_t)(uintptr_t)((const uint8_t*)in+total),count);if(n<0){*written=total;return 0;}total+=(unsigned)n;}
 if(!size&&file_api143(h,2,(uint64_t)(uintptr_t)in,0)<0)return 0;*written=total;return 1;
}
#ifdef ENGINE_M14
static int MS f_CancelSynchronousIo(HANDLE thread){
 int64_t id=(int64_t)sys8(W8_SYS_THREAD_ID,thread,2,0,0,0);
 if(id<0){last8((unsigned)-id);return 0;}
 if(!pe8_driver_cancel1413((unsigned)id)){last8(1168);return 0;}
 return 1;
}
static int cancel_socket147(HANDLE,const overlapped143*);
static int MS f_CancelIoEx(HANDLE handle,const overlapped143 *overlapped){
 if((handle>>48)==0x9357)return cancel_socket147(handle,overlapped);
 if(usb_file_handle1413(handle)){
  if(pe8_usb_cancel1413(handle,overlapped))return 1;
  last8(1168);return 0;
 }
 if(pipe_handle147(handle))return pipe_api147(WPIPE_NAMED_CANCEL1411,handle,(uintptr_t)overlapped,0)>=0;
 if(!f_GetFileType(handle))return 0;
 // The current file operations complete inline, leaving no pending request.
 last8(1168);
 return 0;
}
static int MS f_CancelIo(HANDLE handle){
 unsigned saved=f_GetLastError();
 if(pipe_handle147(handle)){
  if(pipe_api147(WPIPE_NAMED_CANCEL1411,handle,0,1)<0&&f_GetLastError()!=1168)return 0;
 }else{
  // Socket and USB queues do not yet retain the issuing thread.
  if((handle>>48)==0x9357||usb_file_handle1413(handle)){last8(50);return 0;}
  if(file_api143(handle,4,0,0)<0)return 0;
 }
 last8(saved);return 1;
}
static unsigned MS nt_cancel_io36(HANDLE handle,const void *request,uint64_t *result){
 if(!result||sys8(W8_SYS_ACCESS,(uintptr_t)result,16,2,0,0))return 0xc0000005u;
 unsigned saved=f_GetLastError(),status=0;
 if((handle>>48)==0x9357||usb_file_handle1413(handle))return 0xc00000bbu;
 if(!f_CancelIoEx(handle,request)){
  unsigned error=f_GetLastError();
  status=error==1168?0xc0000225u:error==6?0xc0000008u:0xc000000du;
 }
 last8(saved);
 result[0]=status;result[1]=0;
 return status;
}
#endif
static unsigned MS f_SetFilePointer(HANDLE h,int32_t low,int32_t*high,unsigned method){
 int64_t offset=high?(int64_t)(((uint64_t)(uint32_t)*high<<32)|(uint32_t)low):(int64_t)low;
 int64_t result=file_api143(h,3,(uint64_t)offset,method);if(result<0)return UINT32_MAX;if(high)*high=(int32_t)((uint64_t)result>>32);last8(0);return (unsigned)result;
}
static int MS f_SetFilePointerEx(HANDLE h,int64_t distance,int64_t*position,unsigned method){int64_t result=file_api143(h,3,(uint64_t)distance,method);if(result<0)return 0;if(position)*position=result;return 1;}
static unsigned MS f_GetFileSize(HANDLE h,unsigned*high){int64_t result=file_api143(h,4,0,0);if(result<0)return UINT32_MAX;uint32_t upper,low=win_size36((uint64_t)result,&upper);
 if(high){if(sys8(W8_SYS_ACCESS,(uintptr_t)high,4,2,0,0)){last8(998);return UINT32_MAX;}memcpy(high,&upper,4);}
 last8(0);return low;}
static int MS f_GetFileSizeEx(HANDLE h,uint64_t*out){if(!out){last8(87);return 0;}int64_t result=file_api143(h,4,0,0);if(result<0)return 0;*out=(uint64_t)result;return 1;}
static int MS f_SetEndOfFile(HANDLE h){return file_api143(h,5,0,0)>=0;}
static int MS f_FlushFileBuffers(HANDLE h){return file_api143(h,6,0,0)>=0;}
static int MS f_LockFileEx(HANDLE h,unsigned flags,unsigned reserved,unsigned low,unsigned high,overlapped143*overlapped){
 if(!overlapped||reserved||(flags&~3u)){last8(87);return 0;}if(overlapped->event){last8(50);return 0;}
 w8_file_lock_request143 request={.offset=((uint64_t)overlapped->offset_high<<32)|overlapped->offset,.length=((uint64_t)high<<32)|low,.flags=flags};return file_api143(h,12,(uint64_t)&request,0)>=0;
}
static int MS f_UnlockFileEx(HANDLE h,unsigned reserved,unsigned low,unsigned high,overlapped143*overlapped){
 if(!overlapped||reserved){last8(87);return 0;}if(overlapped->event){last8(50);return 0;}
 w8_file_lock_request143 request={.offset=((uint64_t)overlapped->offset_high<<32)|overlapped->offset,.length=((uint64_t)high<<32)|low};return file_api143(h,13,(uint64_t)&request,0)>=0;
}
static int MS f_LockFile(HANDLE h,unsigned offset,unsigned offset_high,unsigned low,unsigned high){overlapped143 request={.offset=offset,.offset_high=offset_high};return f_LockFileEx(h,3,0,low,high,&request);}
static int MS f_UnlockFile(HANDLE h,unsigned offset,unsigned offset_high,unsigned low,unsigned high){overlapped143 request={.offset=offset,.offset_high=offset_high};return f_UnlockFileEx(h,0,low,high,&request);}
static int MS f_GetFileInformationByHandle(HANDLE h,void*out){
 return file_api143(h,W8_FILE_HANDLE_INFO36,(uintptr_t)out,0)>=0;
}
static int MS f_GetFileTime(HANDLE h,FILETIME *creation,FILETIME *access,FILETIME *write){
 uint64_t times[3];
 if(file_api143(h,W8_FILE_GET_TIMES,(uintptr_t)times,0)<0)return 0;
 FILETIME *outputs[]={creation,access,write};
 for(unsigned i=0;i<3;i++){
  if(outputs[i]&&sys8(W8_SYS_ACCESS,(uintptr_t)outputs[i],sizeof(times[i]),2,0,0)){
   last8(998);return 0;
  }
 }
 for(unsigned i=0;i<3;i++)if(outputs[i])memcpy(outputs[i],times+i,sizeof(times[i]));
 return 1;
}
static int MS f_SetFileTime(HANDLE h,const FILETIME*creation,const FILETIME*access,const FILETIME*write){
 w8_file_info info;if(file_api143(h,8,(uint64_t)&info,0)<0)return 0;if(creation)memcpy(info.time,creation,8);if(access)memcpy(info.time+1,access,8);if(write)memcpy(info.time+2,write,8);return file_api143(h,9,(uint64_t)&info,0)>=0;
}
static int file_path_api143(unsigned operation,const WCHAR*name,w8_file_info*information,unsigned attributes){char path[256];if(!nativepath_mode143(name,path,(operation==15||operation==16)?8:0))return 0;int64_t status=(int64_t)sys8(W8_SYS_FILE_OP143,0,operation,(uint64_t)path,information?(uint64_t)information:attributes,0);if(status<0){last8((unsigned)-status);return 0;}return 1;}
static unsigned MS f_GetFileAttributesW(const WCHAR*name){w8_file_info information;if(!file_path_api143(15,name,&information,0))return UINT32_MAX;return information.attributes;}
#ifdef ENGINE_M14
#include "file-attributes148.inc"
#endif
static int MS f_SetFileAttributesW(const WCHAR*name,unsigned attributes){return file_path_api143(14,name,0,attributes);}
static int MS f_CreateDirectoryW(const WCHAR*name,void*security){if(security){last8(50);return 0;}return file_path_api143(16,name,0,0);}
static int MS f_DeleteFileW(const WCHAR*name){w8_file_info information;if(!file_path_api143(15,name,&information,0))return 0;if(information.kind!=1){last8(5);return 0;}return file_path_api143(10,name,0,0);}
static int MS f_RemoveDirectoryW(const WCHAR*name){return file_path_api143(17,name,0,0);}
#ifdef ENGINE_M14
#include "copy-file148.inc"
#endif
static int MS f_MoveFileExW(const WCHAR*from,const WCHAR*to,unsigned flags){char a[256],b[256];if(flags&~3u){last8(50);return 0;}if(!nativepath8(from,a)||!nativepath_mode143(to,b,4))return 0;int64_t result=(int64_t)sys8(W8_SYS_FILE_OP143,0,11,(uint64_t)a,(uint64_t)b,flags&1u);if(result<0){last8((unsigned)-result);return 0;}return 1;}
static int MS f_MoveFileW(const WCHAR*a,const WCHAR*b){return f_MoveFileExW(a,b,0);}
static int MS f_MoveFileWithProgressW(const WCHAR*a,const WCHAR*b,uint64_t callback,void*data,unsigned flags){if(callback){last8(50);return 0;}(void)data;return f_MoveFileExW(a,b,flags);}
static int MS f_CreateHardLinkW(const WCHAR*a,const WCHAR*b,void*c){(void)a;(void)b;(void)c;last8(50);return 0;}
static unsigned MS f_GetFullPathNameW(const WCHAR*name,unsigned cap,WCHAR*out,WCHAR**part){
 if(part)*part=0;if(!name||(cap&&!out)){last8(87);return 0;}w8_path_result143 result;WCHAR directory[512];
 lock_enter142(&cwd_lock143);widecopy8(directory,cwd8,512);lock_leave142(&cwd_lock143);
 int64_t status=(int64_t)sys8(W8_SYS_PATH143,(uint64_t)(uintptr_t)name,(uint64_t)(uintptr_t)directory,(uint64_t)(uintptr_t)&result,3,0);
 if(status<0){last8((unsigned)-status);return 0;}unsigned n=wlen8(result.windows);if(cap<=n)return n+1;widecopy8(out,result.windows,cap);
 if(part&&n&&out[n-1]!='\\'){unsigned at=n;while(at&&out[at-1]!='\\')--at;*part=out+at;}return n;
}
static unsigned MS f_GetFullPathNameA(const char*name,unsigned cap,char*out,char**part){
 if(part)*part=0;if(!name||(cap&&!out)){last8(87);return 0;}WCHAR input[1024],full[512];
 if(utf8_to16(name,input,1024)<0){last8(len8(name)>=1024?206:1113);return 0;}unsigned count=f_GetFullPathNameW(input,512,full,0);if(!count)return 0;
 char text[2048];if(utf16_to8(full,text,sizeof(text))<0){last8(1113);return 0;}unsigned bytes=len8(text);if(cap<=bytes)return bytes+1;memcpy(out,text,bytes+1);
 if(part&&bytes&&out[bytes-1]!='\\'){unsigned at=bytes;while(at&&out[at-1]!='\\')--at;*part=out+at;}return bytes;
}
static unsigned MS f_GetCurrentDirectoryW(unsigned cap,WCHAR*out){
 lock_enter142(&cwd_lock143);unsigned n=wlen8(cwd8);if(cap<=n){lock_leave142(&cwd_lock143);return n+1;}widecopy8(out,cwd8,cap);lock_leave142(&cwd_lock143);return n;
}
static unsigned MS f_GetCurrentDirectoryA(unsigned capacity,char *out){
 WCHAR path[512];
 if(!f_GetCurrentDirectoryW(512,path))return 0;
 int bytes=f_WideCharToMultiByte(0,0,path,-1,0,0,0,0);
 if(!bytes)return 0;
 if(capacity<(unsigned)bytes)return (unsigned)bytes;
 if(!out){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(unsigned)bytes,2,0,0)){last8(998);return 0;}
 return f_WideCharToMultiByte(0,0,path,-1,out,bytes,0,0)?(unsigned)bytes-1:0;
}
static int MS f_SetCurrentDirectoryW(const WCHAR*name){
 char path[256];w8_file_info info;if(!nativepath8(name,path))return 0;if(stat8(path,&info)||info.kind!=2){last8(3);return 0;}
 char win[512];WCHAR directory[512];winpath8(path,win,sizeof(win));if(utf8_to16(win,directory,512)<0){last8(206);return 0;}
 lock_enter142(&cwd_lock143);widecopy8(cwd8,directory,512);lock_leave142(&cwd_lock143);return 1;
}
#include "temporary143.inc"
/* The virtual C: root denotes the current volume, not a native directory.
 * Resolve all other paths under the caller's normal directory grants. */
static int disk_directory8(const WCHAR *name,int extended){
 if(!name)return 1;
 if(!*name){last8(3);return 0;}
 WCHAR full[512];
 if(!f_GetFullPathNameW(name,512,full,0)){
  if(f_GetLastError()==15)last8(3);
  return 0;
 }
 if(full[0]=='C'&&full[1]==':'&&full[2]=='\\'&&!full[3])return 1;
 char path[256];
 /* Keep the extended prefix: normalizing a literal component twice would
  * trim its trailing dots and spaces and could select another directory. */
 int literal=name[0]=='\\'&&name[1]=='\\'&&name[2]=='?'&&name[3]=='\\';
 if(!nativepath8(literal?name:full,path))return 0;
 w8_file_info info;
 int64_t status=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uintptr_t)path,(uintptr_t)&info,0);
 if(status==-2){
  /* The classic API distinguishes a missing leaf from a missing parent. */
  unsigned error=3;
  if(!extended){
   unsigned end=len8(path);
   while(end&&path[end-1]!='/')--end;
   if(end>1){
    path[end-1]=0;
    if(!stat8(path,&info)&&info.kind==2)error=2;
   }
  }
  last8(error);return 0;
 }
 if(status<0){last8((unsigned)-status);return 0;}
 if(info.kind!=2){last8(267);return 0;}
 return 1;
}
static int MS f_GetDiskFreeSpaceExW(const WCHAR*root,uint64_t*available,uint64_t*total,uint64_t*free){
 if(!disk_directory8(root,1))return 0;
 uint64_t space=sys8(W8_SYS_INFO,3,0,0,0,0);
 if(available)*available=space;
 if(free)*free=space;
 if(total)*total=sys8(W8_SYS_INFO,4,0,0,0,0);
 return 1;
}
#include <engine/winfilecp36.h>
static unsigned file_oem8;
static unsigned file_mode36(void){return __atomic_load_n(&file_oem8,__ATOMIC_ACQUIRE);}
static unsigned file_page36(void){return win_file_cp36(file_mode36());}
static unsigned MS f_GetFileAttributesA(const char *name){
 WCHAR wide[512];
 if(!name){last8(87);return UINT32_MAX;}
 if(!f_MultiByteToWideChar(file_page36(),8,name,-1,wide,512))return UINT32_MAX;
 return f_GetFileAttributesW(wide);
}
static int MS f_SetFileAttributesA(const char *name,unsigned attributes){
 WCHAR wide[512];
 if(!name){last8(87);return 0;}
 if(!f_MultiByteToWideChar(file_page36(),8,name,-1,wide,512))return 0;
 return f_SetFileAttributesW(wide,attributes);
}
static int file_name_wide36(const char *name,WCHAR *wide){
 if(!name){last8(87);return 0;}
 return f_MultiByteToWideChar(file_page36(),8,name,-1,wide,512);
}
static int MS f_CreateDirectoryA(const char *name,void *security){
 WCHAR path[512];
 return file_name_wide36(name,path)&&f_CreateDirectoryW(path,security);
}
static int MS f_RemoveDirectoryA(const char *name){
 WCHAR path[512];
 return file_name_wide36(name,path)&&f_RemoveDirectoryW(path);
}
static int MS f_DeleteFileA(const char *name){
 WCHAR path[512];
 return file_name_wide36(name,path)&&f_DeleteFileW(path);
}
static int MS f_ReplaceFileW(const WCHAR*target,const WCHAR*source,const WCHAR*backup,
                             unsigned flags,void*exclude,void*reserved){
 char a[256],b[256],c[256];
 if(!target||!source||exclude||reserved||flags&~7u){last8(87);return 0;}
 if(flags&1){last8(50);return 0;}
 if(!nativepath8(target,a)||!nativepath8(source,b)||(backup&&!nativepath_mode143(backup,c,4)))return 0;
 int64_t s=(int64_t)sys8(W8_SYS_FILE_OP143,0,W8_FILE_REPLACE36,(uintptr_t)a,(uintptr_t)b,backup?(uintptr_t)c:0);
 if(s<0){last8((unsigned)-s);return 0;}return 1;
}
static int MS f_ReplaceFileA(const char*target,const char*source,const char*backup,
                             unsigned flags,void*exclude,void*reserved){
 WCHAR a[512],b[512],c[512];
 return file_name_wide36(target,a)&&file_name_wide36(source,b)&&(!backup||file_name_wide36(backup,c))&&
        f_ReplaceFileW(a,b,backup?c:0,flags,exclude,reserved);
}
static int MS f_MoveFileExA(const char *from,const char *to,unsigned flags){
 WCHAR src[512],dst[512];
 return file_name_wide36(from,src)&&file_name_wide36(to,dst)&&f_MoveFileExW(src,dst,flags);
}
static int MS f_MoveFileA(const char *from,const char *to){
 return f_MoveFileExA(from,to,0);
}
static int MS f_SetCurrentDirectoryA(const char *name){
 WCHAR wide[512];
 if(!name){last8(87);return 0;}
 return f_MultiByteToWideChar(file_page36(),8,name,-1,wide,512)&&f_SetCurrentDirectoryW(wide);
}
static HANDLE MS f_CreateFileA(const char *name,unsigned access,unsigned share,void *security,
                               unsigned creation,unsigned flags,HANDLE template){
 WCHAR wide[512];
 if(!name){last8(87);return UINT64_MAX;}
 unsigned bytes=0;
 while(bytes<sizeof(wide)/sizeof(*wide)){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(name+bytes),1,1,0,0)){last8(998);return UINT64_MAX;}
  if(!name[bytes++])break;
 }
 if(name[bytes-1]){last8(206);return UINT64_MAX;}
 if(!f_MultiByteToWideChar(file_page36(),8,name,(int)bytes,wide,512))return UINT64_MAX;
 return f_CreateFileW(wide,access,share,security,creation,flags,template);
}

static int MS f_GetDiskFreeSpaceExA(const char *root,uint64_t *available,uint64_t *total,uint64_t *free){
 WCHAR wide[512];
 if(root&&!f_MultiByteToWideChar(file_page36(),8,root,-1,wide,512))return 0;
 return f_GetDiskFreeSpaceExW(root?wide:0,available,total,free);
}
static int MS f_GetDiskFreeSpaceW(const WCHAR*root,unsigned*sectors,unsigned*bytes,unsigned*free,unsigned*total){
 if(!disk_directory8(root,0))return 0;
 if(sectors)*sectors=8;
 if(bytes)*bytes=512;
 if(free)*free=(unsigned)(sys8(W8_SYS_INFO,3,0,0,0,0)/4096);
 if(total)*total=(unsigned)(sys8(W8_SYS_INFO,4,0,0,0,0)/4096);
 return 1;
}
static int MS f_GetDiskFreeSpaceA(const char *root,unsigned *sectors,unsigned *bytes,
                                 unsigned *free,unsigned *total){
 WCHAR wide[512];
 if(root&&!f_MultiByteToWideChar(file_page36(),8,root,-1,wide,512))return 0;
 return f_GetDiskFreeSpaceW(root?wide:0,sectors,bytes,free,total);
}
static unsigned MS f_GetLogicalDriveStringsW(unsigned cap,WCHAR*out){if(cap<5)return 5;out[0]='C';out[1]=':';out[2]='\\';out[3]=out[4]=0;return 4;}
#ifdef ENGINE_M14
static unsigned MS f_GetLogicalDrives(void){return 1u<<2;}
static unsigned MS f_GetDriveTypeW(const WCHAR *root){
 if(!root)return 3;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)root,3*sizeof(*root),1,0,0))return 1;
 if((root[0]!='C'&&root[0]!='c')||root[1]!=':')return 1;
 if(!root[2])return 3;
 return root[2]=='\\'&&!sys8(W8_SYS_ACCESS,(uintptr_t)(root+3),sizeof(*root),1,0,0)&&!root[3]?3:1;
}
#endif
typedef struct {unsigned live,index,single,stream,generation;char folder[256],pattern[256];w8_file_info item;} find8;
static find8 finds8[16];static lock142 find_lock143;static unsigned find_generation143;
static HANDLE find_token143(unsigned slot){return UINT64_C(0xe0000000)|((uint64_t)finds8[slot].generation<<4)|slot;}
static int find_slot143(HANDLE handle){unsigned slot=(unsigned)(handle&15);return (handle&UINT64_C(0xfffffffff0000000))==UINT64_C(0xe0000000)&&finds8[slot].live&&finds8[slot].generation==((handle&0x0fffffffu)>>4)?(int)slot:-1;}
static void find_data8(const w8_file_info*info,void*out){memset(out,0,592);uint8_t*b=out;*(uint32_t*)b=info->attributes;memcpy(b+4,info->time,24);*(uint32_t*)(b+28)=(uint32_t)(info->size>>32);*(uint32_t*)(b+32)=(uint32_t)info->size;utf8_to16(info->name,(WCHAR*)(b+44),260);}
static int next_find8(find8*search,void*out){
 if(search->single){if(search->index)return 0;search->index=1;find_data8(&search->item,out);return 1;}
 for(;;){int64_t next=(int64_t)sys8(W8_SYS_FILE_OP143,0,18,(uint64_t)search->folder,(uint64_t)&search->item,search->index);if(next<0){last8((unsigned)-next);return -1;}if(!next)return 0;search->index=(unsigned)next;
  int64_t matched=(int64_t)sys8(W8_SYS_TEXT143,2,(uint64_t)search->pattern,(uint64_t)search->item.name,0,0);if(matched<0){last8((unsigned)-matched);return -1;}if(matched){find_data8(&search->item,out);return 1;}}
}
static HANDLE MS f_FindFirstFileW(const WCHAR*name,void*out){
 char path[256];if(!out){last8(87);return UINT64_MAX;}if(!nativepath_mode143(name,path,1))return UINT64_MAX;lock_enter142(&find_lock143);
 unsigned slot=0;while(slot<16&&finds8[slot].live)++slot;if(slot==16||find_generation143==0xffffffu){lock_leave142(&find_lock143);last8(4);return UINT64_MAX;}
 find8*search=finds8+slot;memset(search,0,sizeof(*search));unsigned wild=0;for(unsigned i=0;path[i];++i)if(path[i]=='*'||path[i]=='?')wild=1;
 if(!wild){int64_t status=(int64_t)sys8(W8_SYS_FILE_OP143,0,15,(uint64_t)path,(uint64_t)&search->item,0);if(status<0){lock_leave142(&find_lock143);last8((unsigned)-status);return UINT64_MAX;}search->single=1;}
 else{char*last=0;for(unsigned i=0;path[i];++i)if(path[i]=='/')last=path+i;if(!last){lock_leave142(&find_lock143);last8(3);return UINT64_MAX;}copy8(search->pattern,last+1,256);*last=0;copy8(search->folder,path,256);}
 int found=next_find8(search,out);if(found<=0){memset(search,0,sizeof(*search));lock_leave142(&find_lock143);if(!found)last8(2);return UINT64_MAX;}
 search->live=1;search->generation=++find_generation143;HANDLE result=find_token143(slot);lock_leave142(&find_lock143);return result;
}
#ifdef ENGINE_M14
static HANDLE MS f_FindFirstFileExW(const WCHAR *path,unsigned information,void *out,
                                    unsigned search,void *filter,unsigned flags){
 if(information>1||search>2||filter||flags&~7u){last8(87);return UINT64_MAX;}
 if(search!=0||(flags&1u)){last8(50);return UINT64_MAX;}
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,592,2,0,0)){last8(998);return UINT64_MAX;}
 return f_FindFirstFileW(path,out);
}
/* Ask the kernel whether a diagnostics sink is listening before reading
 * from the caller. The sink uses an independent channel from stdout. */
static void debug_message36(const void*text,unsigned wide){
 if(!text||sys8(W8_SYS_OUTPUT,0,0,5,0,0)!=1)return;
 unsigned saved=f_GetLastError(),more=0;
 const unsigned char*p=text;
 for(;;){
  unsigned n=0;
  while(n<128&&(wide?((const WCHAR*)p)[n/2]:p[n]))n+=wide?2:1;
  int end=n<128||!(wide?((const WCHAR*)p)[n/2]:p[n]);
  if((int64_t)sys8(W8_SYS_OUTPUT,(uintptr_t)p,n,wide?7:6,more,end)!=(int64_t)n||end)break;
  more=1;p+=n;
 }
 last8(saved);
}
static void MS f_OutputDebugStringW(const WCHAR *text){debug_message36(text,1);}
static void MS f_OutputDebugStringA(const char *text){debug_message36(text,0);}
#endif
static int MS f_FindNextFileW(HANDLE handle,void*out){
 if(!out){last8(87);return 0;}lock_enter142(&find_lock143);int slot=find_slot143(handle);if(slot<0||finds8[slot].stream){lock_leave142(&find_lock143);last8(6);return 0;}int found=next_find8(finds8+slot,out);lock_leave142(&find_lock143);if(!found)last8(18);return found>0;
}
static int MS f_FindClose(HANDLE handle){lock_enter142(&find_lock143);int slot=find_slot143(handle);if(slot<0){lock_leave142(&find_lock143);last8(6);return 0;}memset(finds8+slot,0,sizeof(find8));lock_leave142(&find_lock143);return 1;}
static int find_data_ansi1411(const void *wide,void *out,unsigned codepage){
 const uint8_t *source=wide;
 uint8_t data[320]={0};
 memcpy(data,source,44);
 if(!f_WideCharToMultiByte(codepage,0,(const WCHAR*)(source+44),-1,
                           (char*)data+44,260,0,0))return 0;
 memcpy(out,data,sizeof(data));
 return 1;
}
static HANDLE MS f_FindFirstFileExA(const char *name,unsigned level,void *out,
                                    unsigned operation,void *filter,unsigned flags){
 if(!name||!out||level>1||operation>2||filter||(flags&~7u)){
  last8(87);return UINT64_MAX;
 }
 if(operation==2||(flags&1u)){last8(50);return UINT64_MAX;}
 unsigned codepage=file_mode36();
 WCHAR path[512];
 if(!f_MultiByteToWideChar(codepage,0,name,-1,path,512))return UINT64_MAX;
 unsigned length=wlen8(path);
 if(!length||path[length-1]=='\\'||path[length-1]=='/'){last8(2);return UINT64_MAX;}
 uint32_t wide[148];
 HANDLE handle=f_FindFirstFileW(path,wide);
 if(handle==UINT64_MAX||find_data_ansi1411(wide,out,codepage))return handle;
 f_FindClose(handle);
 return UINT64_MAX;
}
static HANDLE MS f_FindFirstFileA(const char *name,void *out){
 if(!out){last8(87);return UINT64_MAX;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,320,2,0,0)){last8(998);return UINT64_MAX;}
 return f_FindFirstFileExA(name,0,out,0,0,0);
}
static int MS f_FindNextFileA(HANDLE handle,void *out){
 if(!out){last8(87);return 0;}
 uint32_t wide[148];
 return f_FindNextFileW(handle,wide)&&find_data_ansi1411(wide,out,file_mode36());
}
static HANDLE MS f_FindFirstStreamW(const WCHAR*name,unsigned level,void*out,unsigned flags){
 if(!out){last8(87);return UINT64_MAX;}if(level||flags){last8(50);return UINT64_MAX;}w8_file_info info;if(!file_path_api143(15,name,&info,0))return UINT64_MAX;if(info.kind!=1){last8(50);return UINT64_MAX;}
 lock_enter142(&find_lock143);unsigned slot=0;while(slot<16&&finds8[slot].live)++slot;if(slot==16||find_generation143==0xffffffu){lock_leave142(&find_lock143);last8(4);return UINT64_MAX;}
 memset(out,0,600);*(uint64_t*)out=info.size;utf8_to16("::$DATA",(WCHAR*)((uint8_t*)out+8),296);memset(finds8+slot,0,sizeof(find8));finds8[slot].live=finds8[slot].stream=1;finds8[slot].generation=++find_generation143;HANDLE result=find_token143(slot);lock_leave142(&find_lock143);return result;
}
static int MS f_FindNextStreamW(HANDLE handle,void*out){if(!out){last8(87);return 0;}lock_enter142(&find_lock143);int slot=find_slot143(handle);unsigned valid=slot>=0&&finds8[slot].stream;lock_leave142(&find_lock143);last8(valid?38:6);return 0;}
static int MS f_DeviceIoControl(HANDLE h,unsigned code,void*in,unsigned in_bytes,void*out,unsigned out_bytes,unsigned*returned,void*overlap){
#ifdef ENGINE_M14
 if(!returned&&!overlap){last8(87);return 0;}
 overlapped143 *completion=overlap;
 if((returned&&sys8(W8_SYS_ACCESS,(uintptr_t)returned,sizeof(*returned),2,0,0))||
    (completion&&sys8(W8_SYS_ACCESS,(uintptr_t)completion,sizeof(*completion),3,0,0))){
  last8(998);return 0;
 }
 HANDLE event=completion?completion->event&~UINT64_C(1):0;
 if(event&&!f_ResetEvent(event))return 0;
 w8_file_control1413 request={.input=(uintptr_t)in,.output=(uintptr_t)out,
                            .code=code,.input_bytes=in_bytes,.output_bytes=out_bytes};
 int64_t status;
 if(usb_file_handle1413(h)){
  uint32_t done=0;
  int32_t nt=driver_control_buffers1413(0,h,code,in,in_bytes,out,out_bytes,&done,completion);
  status=nt<0?-(int64_t)f_RtlNtStatusToDosError((uint32_t)nt):done;
 }else status=file_api143(h,W8_FILE_CONTROL1413,(uintptr_t)&request,0);
 unsigned bytes=status<0?0:(unsigned)status;
 if(completion){
  completion->high=bytes;
  completion->internal=status<0?0xc0070000u|(unsigned)-status:0;
 }
 if(returned)*returned=bytes;
 if(event)f_SetEvent(event);
 if(status<0)last8((unsigned)-status);
 return status>=0;
#else
 (void)code;(void)in;(void)in_bytes;(void)out;(void)out_bytes;(void)overlap;
 if(returned)*returned=0;last8(h>=256&&h<288?1:6);return 0;
#endif
}

typedef struct {uint64_t debug;int32_t lock,recursion;uint64_t owner,semaphore,spin;} critical8;
static void MS f_InitializeCriticalSection(critical8*c){memset(c,0,sizeof(*c));c->lock=-1;}
static int MS f_InitializeCriticalSectionAndSpinCount(critical8*c,unsigned spin){f_InitializeCriticalSection(c);c->spin=spin;return 1;}
static int MS f_InitializeCriticalSectionEx(critical8*c,unsigned spin,unsigned flags){if(flags&~0x1000000u){last8(87);return 0;}return f_InitializeCriticalSectionAndSpinCount(c,spin);}
static void MS f_EnterCriticalSection(critical8*c){uint64_t self=tid142();for(;;){uint64_t owner=__atomic_load_n(&c->owner,__ATOMIC_ACQUIRE);if(owner==self){++c->recursion;return;}if(!owner&&__atomic_compare_exchange_n(&c->owner,&owner,self,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){c->recursion=1;c->lock=0;return;}if(owner)sys8(W8_SYS_PARK,(uint64_t)(uintptr_t)&c->owner,owner,UINT32_MAX,0,0);}}
static int MS f_TryEnterCriticalSection(critical8*c){uint64_t self=tid142(),owner=0;if(c->owner==self){++c->recursion;return 1;}if(!__atomic_compare_exchange_n(&c->owner,&owner,self,0,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED))return 0;c->recursion=1;c->lock=0;return 1;}
static void MS f_LeaveCriticalSection(critical8*c){if(c->owner!=tid142()||c->recursion<=0)fail8("A Windows critical section was released without ownership.");if(!--c->recursion){c->lock=-1;__atomic_store_n(&c->owner,0,__ATOMIC_RELEASE);sys8(W8_SYS_WAKE,(uint64_t)(uintptr_t)&c->owner,UINT32_MAX,0,0,0);}}
static void MS f_DeleteCriticalSection(critical8*c){if(c->owner||c->recursion)fail8("A Windows process deleted an owned critical section.");memset(c,0,sizeof(*c));}
static critical8 crt_locks8[64];
static critical8 *crt_lock8(unsigned index){
 if(index>=sizeof(crt_locks8)/sizeof(*crt_locks8))fail8("Unsupported CRT lock index.");
 return &crt_locks8[index];
}
static void MS f__lock(unsigned index){f_EnterCriticalSection(crt_lock8(index));}
static void MS f__unlock(unsigned index){f_LeaveCriticalSection(crt_lock8(index));}
#ifdef ENGINE_M14
static int MS f_RtlInitializeCriticalSection(critical8 *section){
 f_InitializeCriticalSection(section);
 return 0;
}
static int MS f_RtlEnterCriticalSection(critical8 *section){
 f_EnterCriticalSection(section);
 return 0;
}
static int MS f_RtlLeaveCriticalSection(critical8 *section){
 f_LeaveCriticalSection(section);
 return 0;
}
static int MS f_RtlDeleteCriticalSection(critical8 *section){
 f_DeleteCriticalSection(section);
 return 0;
}
static unsigned MS f_vDbgPrintExWithPrefix(const char *prefix,unsigned component,
                                             unsigned level,const char *format,const void *arguments){
 (void)prefix;
 (void)component;
 (void)level;
 (void)format;
 (void)arguments;
 // No kernel debugger subscribes to protected Windows process diagnostics.
 return 0;
}
typedef struct { uint64_t status, information; } io_status_block1413;
static unsigned MS f_GetMaximumProcessorCount(uint16_t group){
 if(group!=0&&group!=0xffff){last8(87);return 0;}
 uint32_t info[12];f_GetSystemInfo(info);
 return info[8];
}
/* The kernel does not expose power telemetry to user processes. Do not
 * invent CPU frequencies or battery state. Let callers take their fallback. */
static int32_t MS f_CallNtPowerInformation(unsigned level,const void *in,unsigned in_size,
 void *out,unsigned out_size){
 if(level==11){
  if(in||in_size)return (int32_t)0xc000000du;
  if(out_size<24*f_GetMaximumProcessorCount(0xffff))return (int32_t)0xc0000023u;
  if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,out_size,2,0,0))return (int32_t)0xc0000005u;
 }
 return (int32_t)0xc00000bbu;
}
/* Synchronous device control uses the same kernel grants as DeviceIoControl.
 * No completion APC may be requested until we can deliver one. */
static int32_t MS f_NtDeviceIoControlFile(HANDLE file,HANDLE event,void *apc,void *context,
 io_status_block1413 *ios,unsigned code,void *input,unsigned in_size,void *output,unsigned out_size){
 if(apc||context)return (int32_t)0xc00000bbu;
 if(!ios||sys8(W8_SYS_ACCESS,(uintptr_t)ios,sizeof(*ios),2,0,0))return (int32_t)0xc0000005u;
 if(event&&!f_ResetEvent(event))return (int32_t)0xc0000008u;
 unsigned transferred=0;
 uint32_t status=0;
 if(!f_DeviceIoControl(file,code,input,in_size,output,out_size,&transferred,0)){
  unsigned error=f_GetLastError();
  switch(error){
   case 1:status=0xc0000010u;break;
   case 5:status=0xc0000022u;break;
   case 6:status=0xc0000008u;break;
   case 87:status=0xc000000du;break;
   case 122:status=0xc0000023u;break;
   case 998:status=0xc0000005u;break;
   default:status=0xc0070000u|(error&65535u);
  }
 }
 ios->information=status?0:transferred;
 ios->status=status;
 if(event&&!f_SetEvent(event))return (int32_t)0xc0000008u;
 return (int32_t)status;
}
static int32_t MS f_NtQueryInformationFile(HANDLE handle,io_status_block1413 *ios,
                                          unsigned *mode,unsigned bytes,unsigned info_class){
 if(info_class!=16)return (int32_t)0xc0000003u; /* FileModeInformation */
 if(bytes<sizeof(*mode))return (int32_t)0xc0000004u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)ios,sizeof(*ios),2,0,0)||
    sys8(W8_SYS_ACCESS,(uintptr_t)mode,sizeof(*mode),2,0,0))
  return (int32_t)0xc0000005u;
 int64_t result=usb_file_handle1413(handle)?pe8_usb_query_file1413(handle):
                (int64_t)sys8(W8_SYS_FILE_OP143,handle,W8_FILE_QUERY_MODE1413,0,0,0);
 if(result<0)return (int32_t)0xc0000008u;
 *mode=(unsigned)result;
 *ios=(io_status_block1413){0,sizeof(*mode)};
 return 0;
}
static unsigned MS f_RtlNtStatusToDosError(uint32_t status){
 if((status>>16)==0xc007u||(status>>16)==0x8007u)return status&0xffffu;
 if((status>>28)==0xdu)status&=~0x10000000u;
 if(status&0x20000000u)return status;
 switch(status){
  case 0:return 0;
  case 0x102:return 1460;
  case 0x103:return 997;
  case 0x80000005:return 234;
  case 0x80000006:return 18;
  case 0xc0000001:return 31;
  case 0xc0000002:return 1;
  case 0xc0000005:return 998;
  case 0xc0000008:return 6;
  case 0xc000000d:return 87;
  case 0xc0000010:return 1;
  case 0xc0000011:return 38;
  case 0xc0000017:return 8;
  case 0xc0000022:return 5;
  case 0xc0000034:return 2;
  case 0xc0000035:return 183;
  case 0xc000003a:return 3;
  case 0xc000003e:return 23;
  case 0xc0000043:return 32;
  case 0xc0000056:return 5;
  case 0xc0000061:return 1314;
  case 0xc000007b:return 193;
  case 0xc000009a:return 1450;
  case 0xc000009d:return 1167;
  case 0xc00000b5:return 121;
  case 0xc0000185:return 1117;
  case 0xc00000bb:return 50;
  case 0xc0000236:return 1225;
  case 0xc000020d:return 64;
  case 0xc000023c:return 1231;
  case 0xc0000120:return 995;
  case 0xc0000135:return 126;
  case 0xc0000139:return 127;
  default:return 317;
 }
}
#endif
#ifdef ENGINE_M14
#include "process-snapshot148.inc"
#endif
#ifdef ENGINE_M14
static int token_close1411(HANDLE handle);
#endif
#ifdef ENGINE_M14
static int tx_close36(HANDLE);
static int directory_close36(HANDLE);
#endif
#include "sync142.inc"
#ifdef ENGINE_M14
#include "crt-streams1413.inc"
#include "crt-path36.inc"
#include "crt-io36.inc"
#include "crt-basicio36.inc"
#endif
#ifdef ENGINE_M14
static HANDLE associate_socket147(HANDLE,HANDLE,uintptr_t);
#include "completion-port1411.inc"
#include "winsock147.inc"
#include "ip-local147.inc"
static int MS f_EnumProcesses(unsigned *out,unsigned bytes,unsigned *used){
 w8_process_snapshot148 view;
 int64_t status=(int64_t)sys8(W8_SYS_PROCESSES148,(uintptr_t)&view,0,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 unsigned n=bytes/sizeof(*out);
 if(n>view.count)n=view.count;
 if(!access_wsa147(used,sizeof(*used),2)||!access_wsa147(out,n*sizeof(*out),2)){last8(998);return 0;}
 for(unsigned i=0;i<n;i++)out[i]=view.records[i].pid;
 *used=n*sizeof(*out);return 1;
}
#include "stream-sockets147.inc"
#include "pdh147.inc"
static int MS f_GetSystemTimes(void *idle,void *kernel,void *user){
 uint64_t times[3];
 if((idle&&!access_wsa147(idle,8,2))||(kernel&&!access_wsa147(kernel,8,2))||
    (user&&!access_wsa147(user,8,2))||sys8(W8_SYS_INFO,W8_INFO_SYSTEM_TIMES147,(uintptr_t)times,0,0,0)){
  last8(998);return 0;
 }
 if(idle)memcpy(idle,times,8);
 if(kernel)memcpy(kernel,times+1,8);
 if(user)memcpy(user,times+2,8);
 return 1;
}
#endif
static unsigned MS f_SuspendThread(HANDLE h){
 int64_t result=(int64_t)sys8(W8_SYS_THREAD_RESUME,h,1,0,0,0);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return (unsigned)result;
}
static unsigned MS f_ResumeThread(HANDLE h){int64_t result=(int64_t)sys8(W8_SYS_THREAD_RESUME,h,0,0,0,0);if(result<0)last8(6);return (unsigned)result;}
static void actctx_thread_exit1411(void);
static NORETURN void MS f_ExitThread(unsigned code){if(sys8(W8_SYS_THREAD_BEGIN_EXIT,0,0,0,0,0)==1)pe8_exit(code);cleanup_thread144();
#ifdef ENGINE_M14
 wgl_thread_exit1413();
#endif
 pe8_thread_detach();
#ifdef ENGINE_M14
fls_thread_exit147();
#endif
actctx_thread_exit1411();sys8(W8_SYS_THREAD_EXIT,code,0,0,0,0);pe8_exit(code);}
static void thread_entry142(uint64_t entry,void*arg){
 unsigned row=tid142()&255;lock_enter142(&tls_lock142);memset(tls_values8[row],0,sizeof(tls_values8[row]));lock_leave142(&tls_lock142);
 crt_errno8[row]=0;random_seeded36[row]=0;
 memset(activity_ids8[row],0,sizeof(activity_ids8[row]));
 thread_error_modes1411[row]=0;
 pe8_thread_attach();
 dispatch_user_apcs1411();
 unsigned code=((unsigned(MS*)(void*))(uintptr_t)entry)(arg);f_ExitThread(code);
}
static HANDLE MS f_CreateThread(void*security,size_t stack,uint64_t entry,void*arg,unsigned flags,unsigned*id){
 if(security||stack>0x100000||!entry||(flags&~0x10004u)){last8(50);return 0;}
 if(id&&sys8(W8_SYS_ACCESS,(uintptr_t)id,sizeof(*id),2,0,0)){last8(998);return 0;}
 unsigned mode=((flags&4)!=0)|((flags&0x10000u)?2:0);
 int64_t token=(int64_t)sys8(W8_SYS_THREAD_CREATE,(uintptr_t)thread_entry142,entry,(uintptr_t)arg,mode,stack);
 if(token<0){last8(8);return 0;}if(id)*id=(unsigned)token;return (HANDLE)token;
}
#ifdef ENGINE_M14
HANDLE driver_worker_start1413(unsigned (MS *entry)(void *),void *context){
 return f_CreateThread(0,0,(uintptr_t)entry,context,0,0);
}
void driver_worker_join1413(HANDLE worker){
 if(f_WaitForSingleObject(worker,UINT32_MAX)!=0)fail8("Driver worker wait failed.");
 f_CloseHandle(worker);
}
#endif
static NORETURN void MS f__endthreadex(unsigned code){f_ExitThread(code);}
#ifdef ENGINE_M14
static HANDLE MS f_OpenThread(unsigned access,int inherit,unsigned id){
 if(inherit){last8(50);return 0;}
 int64_t h=(int64_t)sys8(W8_SYS_THREAD_ID,id,4,access,0,0);
 if(h<0){last8((unsigned)-h);return 0;}return (HANDLE)h;
}
static int MS f_TerminateThread(HANDLE h,unsigned code){
 int64_t result=(int64_t)sys8(W8_SYS_THREAD_ID,h,5,code,0,0);
 if(result<0){last8((unsigned)-result);return 0;}return 1;
}
static unsigned MS f_GetProcessIdOfThread(HANDLE thread){
 int64_t value=(int64_t)sys8(W8_SYS_THREAD_ID,thread,3,0,0,0);
 if(value<0){last8((unsigned)-value);return 0;}
 return (unsigned)value;
}
#endif
static unsigned MS f_GetThreadId(HANDLE h){int64_t id=(int64_t)sys8(W8_SYS_THREAD_ID,h,0,0,0,0);if(id<0){last8(id==-5?5:6);return 0;}return (unsigned)id;}
static uint64_t MS f__beginthreadex(void*security,unsigned stack,uint64_t entry,void*arg,unsigned flags,unsigned*id){return f_CreateThread(security,stack,entry,arg,flags,id);}
static int MS f_GetExitCodeThread(HANDLE h,unsigned*code){if(!code){last8(87);return 0;}int64_t state=(int64_t)sys8(W8_SYS_THREAD_STATUS,h,(uint64_t)(uintptr_t)code,0,0,0);if(state<0){last8(state==-5?5:6);return 0;}if(state==259)*code=259;return 1;}
static int MS f_SetThreadStackGuarantee(unsigned *size){
 int64_t status=(int64_t)sys8(W8_SYS_STACK_GUARANTEE1411,(uint64_t)(uintptr_t)size,0,0,0,0);
 if(status<0){last8((unsigned)-status);return 0;}
 return 1;
}
#ifdef ENGINE_M14
#include "socket-io147.inc"
#include "wsprovider36.inc"
#include "legacy-winsock36.inc"
#endif
#include <engine/winatomic36.h>
static uint32_t MS f_InterlockedExchange(volatile uint32_t *p,uint32_t x){return exchange36(p,x);}
static uint32_t MS f_InterlockedCompareExchange(volatile uint32_t *p,uint32_t x,uint32_t y){return compare_exchange36(p,x,y);}
static uint32_t MS f_InterlockedExchangeAdd(volatile uint32_t *p,uint32_t x){return exchange_add36(p,x);}
static uint32_t MS f_InterlockedIncrement(volatile uint32_t *p){return increment36(p);}
static uint32_t MS f_InterlockedDecrement(volatile uint32_t *p){return decrement36(p);}
static void MS f_Sleep(unsigned timeout){sys8(W8_SYS_SLEEP,timeout,0,0,0,0);}
static int MS f_SwitchToThread(void){return sys8(W8_SYS_YIELD,1,0,0,0,0)==1;}
static int MS f_GetProcessTimes(HANDLE h,FILETIME*a,FILETIME*b,FILETIME*c,FILETIME*d){(void)h;(void)a;(void)b;(void)c;(void)d;last8(50);return 0;}
static int MS f_GetConsoleMode(HANDLE h,unsigned*mode){int slot=console_slot1411(h);if(slot<0||!mode){last8(6);return 0;}*mode=console_mode8[slot];return 1;}
#ifdef ENGINE_M14
static int MS f_GetNumberOfConsoleInputEvents(HANDLE input,unsigned *count){
 if(console_slot1411(input)!=0){last8(6);return 0;}
 if(!count){last8(87);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)count,sizeof(*count),2,0,0)){last8(998);return 0;}
 // Engacer's output console currently has no input event source.
 *count=0;
 return 1;
}
static int MS f_PeekConsoleInputA(HANDLE input,void *records,unsigned capacity,unsigned *count){
 if(capacity&&!records){last8(87);return 0;}
 return f_GetNumberOfConsoleInputEvents(input,count);
}
static int MS f_ReadConsoleInputW(HANDLE input,void *records,unsigned capacity,unsigned *count){
 if(!f_PeekConsoleInputA(input,records,capacity,count))return 0;
 if(capacity){last8(50);return 0;}
 return 1;
}
#endif
static lock142 console_title_lock1411;
#ifndef ENGINE_M14
static WCHAR *console_title1411;
static unsigned console_title_length1411;
#endif

static int MS f_SetConsoleTitleW(const WCHAR *title){
 if(!title){last8(87);return 0;}
 unsigned length=0;
 for(;length<32767;++length){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(title+length),sizeof(*title),1,0,0)){
   last8(998);return 0;
  }
  if(!title[length])break;
 }
 if(length==32767){last8(87);return 0;}
#ifdef ENGINE_M14
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,3,W8_PROCESS_CONSOLE36,(uintptr_t)title,length,0);
 if(result<0){last8((unsigned)-result);return 0;}return 1;
#else
 WCHAR *copy=0;
 if(length){
  copy=alloc8((length+1)*sizeof(*copy));
  if(!copy){last8(8);return 0;}
  memcpy(copy,title,length*sizeof(*copy));
  copy[length]=0;
 }
 lock_enter142(&console_title_lock1411);
 if(console_base1411==UINT64_MAX){
  lock_leave142(&console_title_lock1411);free8(copy);last8(6);return 0;
 }
 WCHAR *previous=console_title1411;
 console_title1411=copy;
 console_title_length1411=length;
 lock_leave142(&console_title_lock1411);
 free8(previous);
 return 1;
#endif
}

static unsigned MS f_GetConsoleTitleW(WCHAR *out,unsigned capacity){
 if(!capacity)return 0;
#ifdef ENGINE_M14
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,4,W8_PROCESS_CONSOLE36,(uintptr_t)out,capacity,0);
 if(result<0){last8((unsigned)-result);return 0;}return (unsigned)result;
#else
 lock_enter142(&console_title_lock1411);
 if(console_base1411==UINT64_MAX){lock_leave142(&console_title_lock1411);last8(6);return 0;}
 unsigned length=console_title_length1411,copy=length<capacity?length:capacity-1;
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,(copy+1)*sizeof(*out),2,0,0)){
  lock_leave142(&console_title_lock1411);last8(998);return 0;
 }
 if(copy)memcpy(out,console_title1411,copy*sizeof(*out));
 out[copy]=0;
 lock_leave142(&console_title_lock1411);
 return length;
#endif
}
static int MS f_SetConsoleMode(HANDLE h,unsigned mode){
 int slot=console_slot1411(h);
 if(slot<0){last8(6);return 0;}
 // The current console profile has fixed behavior.
 if(mode!=console_mode8[slot]){last8(50);return 0;}
 return 1;
}
// The job console is a byte stream. Report missing screen-buffer support
// to the caller so it can still write plain-text diagnostics.
static int MS f_SetConsoleTextAttribute(HANDLE h,uint16_t attributes){
 (void)attributes;
 last8(console_slot1411(h)<=0?6:50);
 return 0;
}
static int MS f_GetConsoleScreenBufferInfo(HANDLE h,void*out){
 if(console_slot1411(h)<=0){last8(6);return 0;}
 if(!out){last8(87);return 0;}
 // The job console provides a byte stream without a Win32 screen buffer.
 last8(50);
 return 0;
}
static uint64_t console_handlers8[16];
static unsigned console_handler_count8,ignore_console8;
static int MS f_FreeConsole(void){
 lock_enter142(&console_title_lock1411);
 uint64_t previous=console_base1411;
 if(previous!=UINT64_MAX){
#ifdef ENGINE_M14
  for(unsigned i=0;i<3;++i){
   HANDLE expected=__atomic_load_n(std_handles147+i,__ATOMIC_ACQUIRE);
   if(console_slot1411(expected)>=0)
    __atomic_compare_exchange_n(std_handles147+i,&expected,0,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED);
  }
#endif
  console_handler_count8=ignore_console8=0;
  __atomic_store_n(&console_base1411,UINT64_MAX,__ATOMIC_RELEASE);
 }
#ifdef ENGINE_M14
 sys8(W8_SYS_PROCESSES148,0,W8_PROCESS_CONSOLE36,0,0,0);
 lock_leave142(&console_title_lock1411);
#else
 WCHAR *title=console_title1411;
 console_title1411=0;
 console_title_length1411=0;
 lock_leave142(&console_title_lock1411);
 free8(title);
#endif
 return 1;
}
static int join_console36(unsigned op,unsigned pid){
 lock_enter142(&console_title_lock1411);
 if(console_base1411!=UINT64_MAX){lock_leave142(&console_title_lock1411);last8(5);return 0;}
 if(console_generation1411>=UINT32_MAX){lock_leave142(&console_title_lock1411);last8(8);return 0;}
#ifdef ENGINE_M14
 int64_t result=(int64_t)sys8(W8_SYS_PROCESSES148,op,W8_PROCESS_CONSOLE36,pid,0,0);
 if(result<0){lock_leave142(&console_title_lock1411);last8((unsigned)-result);return 0;}
#else
 (void)op;(void)pid;
#endif
 uint64_t base=UINT64_C(0x434f000000000000)|(++console_generation1411<<2);
 console_mode8[0]=7;console_mode8[1]=console_mode8[2]=3;
 __atomic_store_n(&console_base1411,base,__ATOMIC_RELEASE);
#ifdef ENGINE_M14
 for(unsigned i=0;i<3;++i)__atomic_store_n(std_handles147+i,base+i+1,__ATOMIC_RELEASE);
#endif
 lock_leave142(&console_title_lock1411);
 return 1;
}
static int MS f_AllocConsole(void){return join_console36(1,0);}
#ifdef ENGINE_M14
static int MS f_AttachConsole(unsigned pid){return join_console36(2,pid);}
#endif
static int MS f_SetConsoleCtrlHandler(uint64_t callback,int add){
 lock_enter142(&console_title_lock1411);
 unsigned error=0;
 if(console_base1411==UINT64_MAX)error=6;
 else if(!callback)ignore_console8=add!=0;
 else if(add){
  if(console_handler_count8==16)error=8;
  else if(sys8(W8_SYS_ACCESS,callback,1,5,0,0))error=998;
  else console_handlers8[console_handler_count8++]=callback;
 }else{
  unsigned i=console_handler_count8;
  while(i&&console_handlers8[i-1]!=callback)--i;
  if(!i)error=87;
  else{
   --console_handler_count8;
   memmove(console_handlers8+i-1,console_handlers8+i,
           (console_handler_count8-i+1)*sizeof(*console_handlers8));
  }
 }
 lock_leave142(&console_title_lock1411);
 if(error)last8(error);
 return !error;
}
typedef struct {
 unsigned event,count;
 uint64_t handlers[16];
} console_control1413;
static unsigned MS console_control_worker1413(void *context){
 console_control1413 signal=*(const console_control1413 *)context;
 free8(context);
 while(signal.count){
  uint64_t callback=signal.handlers[--signal.count];
  if(((int(MS*)(unsigned))(uintptr_t)callback)(signal.event))return 0;
 }
 f_ExitProcess(0xc000013au);
}
static int MS f_GenerateConsoleCtrlEvent(unsigned event,unsigned group){
 if(event>1){last8(87);return 0;}
 // Each runtime owns a private output console. Process groups are absent.
 if(group){last8(50);return 0;}
 lock_enter142(&console_title_lock1411);
 if(console_base1411==UINT64_MAX){
  lock_leave142(&console_title_lock1411);
  last8(6);
  return 0;
 }
 if(!event&&ignore_console8){lock_leave142(&console_title_lock1411);return 1;}
 console_control1413 *signal=alloc8(sizeof(*signal));
 if(signal){
  signal->event=event;
  signal->count=console_handler_count8;
  memcpy(signal->handlers,console_handlers8,signal->count*sizeof(*signal->handlers));
 }
 lock_leave142(&console_title_lock1411);
 if(!signal){last8(8);return 0;}
 HANDLE thread=f_CreateThread(0,0,(uintptr_t)console_control_worker1413,signal,0,0);
 if(!thread){free8(signal);last8(8);return 0;}
 f_CloseHandle(thread);
 return 1;
}
static void MS f_SetFileApisToOEM(void){__atomic_store_n(&file_oem8,1,__ATOMIC_RELEASE);}
static void MS f_SetFileApisToANSI(void){__atomic_store_n(&file_oem8,0,__ATOMIC_RELEASE);}
static int MS f_AreFileApisANSI(void){return !file_mode36();}
#include "codepage147.inc"
#ifdef ENGINE_M14
#include "crt-wide-format1413.inc"
#endif
static unsigned MS f_GetConsoleCP(void){if(__atomic_load_n(&console_base1411,__ATOMIC_ACQUIRE)==UINT64_MAX){last8(6);return 0;}return f_GetOEMCP();}
static unsigned MS f_GetConsoleOutputCP(void){return f_GetConsoleCP();}
static int MS f_WriteConsoleW(HANDLE handle,const WCHAR *text,unsigned units,
                                unsigned *written,void *reserved){
 if(console_slot1411(handle)<=0){last8(6);return 0;}
 if(reserved){last8(87);return 0;}
 if((written&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)written,sizeof(*written),2,0,0))||
    (units&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)text,(uint64_t)units*2,1,0,0))){
  last8(998);return 0;
 }
 if(written)*written=0;
 unsigned total=0;
 char utf8[1024];
 while(total<units){
  unsigned chunk=units-total;
  if(chunk>256)chunk=256;
  if(chunk<units-total&&text[total+chunk-1]>=0xd800&&text[total+chunk-1]<=0xdbff)--chunk;
  int bytes=f_WideCharToMultiByte(65001,0,text+total,(int)chunk,utf8,sizeof(utf8),0,0);
  if(!bytes)return 0;
  unsigned sent;
  if(!f_WriteFile(handle,utf8,(unsigned)bytes,&sent,0))return 0;
  total+=chunk;
  if(written)*written=total;
 }
 return 1;
}
static int MS f_ReadConsoleW(HANDLE handle,WCHAR *text,unsigned units,
                              unsigned *read,void *control){
 if(console_slot1411(handle)!=0){last8(6);return 0;}
 if(control){last8(50);return 0;}
 if(!read||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)read,sizeof(*read),2,0,0)||
    (units&&sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)text,(uint64_t)units*2,2,0,0))){
  last8(998);return 0;
 }
 /* The job console has no interactive input. Match the byte stream's EOF. */
 return f_ReadFile(handle,text,0,read,0);
}
#ifdef ENGINE_M14
#include "version147.inc"
#include "atom147.inc"
#include "srw148.inc"
#include "condition1411.inc"
#include "system-directory148.inc"
#include "pathappend148.inc"
static unsigned url_scheme_matches1411(const WCHAR *url,unsigned units,const char *scheme){
 unsigned i=0;
 for(;i<units&&scheme[i];++i)if(lower8(url[i])!=(unsigned char)scheme[i])return 0;
 return i==units&&!scheme[i];
}
static unsigned url_separator1411(WCHAR ch){return ch=='/'||ch=='\\';}
static int url_hex1411(WCHAR value){
 unsigned c=lower8(value);
 if(c>='0'&&c<='9')return (int)(c-'0');
 if(c>='a'&&c<='f')return (int)(c-'a'+10);
 return -1;
}
static int MS f_UrlUnescapeW(WCHAR *url,WCHAR *out,unsigned *capacity,unsigned flags){
 unsigned inplace=flags&0x00100000u;
 if(!url||(!inplace&&(!out||!capacity)))return (int)0x80070057u;
 if(flags&~0x02100000u)return (int)0x80004001u;
 if(!inplace&&sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 WCHAR source[2084],decoded[2084];
 unsigned length=0;
 for(;length<2084;++length){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(url+length),sizeof(*url),1,0,0))
   return (int)0x80004003u;
  source[length]=url[length];
  if(!source[length])break;
 }
 if(length==2084)return (int)0x80070057u;
 unsigned size=0,decode=1;
 for(unsigned i=0;i<length;++i){
  WCHAR c=source[i];
  if((flags&0x02000000u)&&(c=='?'||c=='#'))decode=0;
  if(decode&&c=='%'&&length-i>=3){
   int high=url_hex1411(source[i+1]),low=url_hex1411(source[i+2]);
   if(high>=0&&low>=0){c=(WCHAR)((high<<4)|low);i+=2;}
  }
  decoded[size++]=c;
 }
 decoded[size]=0;
 if(inplace)out=url;
 else if(*capacity<=size){*capacity=size+1;return (int)0x80004003u;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(size+1)*sizeof(*out),2,0,0))
  return (int)0x80004003u;
 memcpy(out,decoded,(size+1)*sizeof(*out));
 if(!inplace)*capacity=size;
 return 0;
}
static int MS f_StrCmpW(const WCHAR *a,const WCHAR *b){return f_wcscmp(a,b);}
static WCHAR *MS f_StrStrW(const WCHAR *a,const WCHAR *b){return a&&b?f_wcsstr(a,b):0;}
static int MS f_UrlCanonicalizeW(const WCHAR *url,WCHAR *out,unsigned *capacity,unsigned flags){
 if(!url||!out||!capacity)return (int)0x80070057u;
 if(flags&~0x08000000u)return (int)0x80004001u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 WCHAR input[2084],result[2084];
 unsigned length=0;
 for(;length<2084;++length){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(url+length),sizeof(*url),1,0,0))
   return (int)0x80004003u;
  input[length]=url[length];
  if(!input[length])break;
 }
 if(length==2084)return (int)0x80070057u;
 unsigned read=0,write=0;
 while(read<length&&input[read]!=':'&&input[read]!='/'&&input[read]!='\\')++read;
 if(read<length&&input[read]==':'&&(read!=1||input[read+1]=='/')){
  for(unsigned i=0;i<read;++i)result[write++]=(WCHAR)lower8(input[i]);
  result[write++]=input[read++];
  if(input[read]=='/'&&input[read+1]=='/'){
   result[write++]='/';result[write++]='/';read+=2;
   while(read<length&&input[read]!='/'&&input[read]!='?'&&input[read]!='#')
    result[write++]=input[read++];
  }
 }else read=0;
 if(!(flags&0x08000000u)&&input[read]=='/'){
  unsigned root=write;
  result[write++]=input[read++];
  while(read<length&&input[read]!='?'&&input[read]!='#'){
   unsigned start=read;
   while(read<length&&input[read]!='/'&&input[read]!='?'&&input[read]!='#')++read;
   unsigned units=read-start;
   if(units==2&&input[start]=='.'&&input[start+1]=='.'){
    if(write>root+1){
     --write;
     while(write>root+1&&result[write-1]!='/')--write;
    }
   }else if(units!=1||input[start]!='.'){
    memcpy(result+write,input+start,units*sizeof(WCHAR));
    write+=units;
    if(input[read]=='/')result[write++]='/';
   }
   if(input[read]=='/')++read;
  }
 }
 while(read<length)result[write++]=input[read++];
 result[write]=0;
 if(*capacity<=write){*capacity=write+1;return (int)0x80004003u;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(write+1)*sizeof(*out),2,0,0))
  return (int)0x80004003u;
 memcpy(out,result,(write+1)*sizeof(*out));
 *capacity=write;
 return 0;
}
static unsigned url_bounded_length1411(const WCHAR *url){
 for(unsigned i=0;url&&i<2084;++i){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)(url+i),sizeof(*url),1,0,0))break;
  if(!url[i])return i;
 }
 return 2084;
}
static unsigned url_scheme_end1411(const WCHAR *url,unsigned length){
 for(unsigned i=0;i<length;++i){
  unsigned c=lower8(url[i]);
  if(c==':'&&i)return i+1;
  if((c<'a'||c>'z')&&(!i||((c<'0'||c>'9')&&c!='+'&&c!='-'&&c!='.')))break;
 }
 return 0;
}
static int MS f_UrlEscapeW(const WCHAR *url,WCHAR *out,unsigned *capacity,unsigned flags){
 const unsigned spaces=0x04000000u,extra=0x02000000u,percent=0x1000u,segment=0x2000u;
 if(!url||!out||!capacity)return (int)0x80070057u;
 if((flags&~(spaces|extra|percent|segment))||
    ((flags&spaces)&&(flags&(percent|segment)))||((flags&segment)&&(flags&extra)))
  return (int)0x80070057u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 unsigned length=url_bounded_length1411(url);
 if(length>=2084)return (int)0x80070057u;
 static const WCHAR hex[]=u"0123456789ABCDEF";
 WCHAR escaped[6260];
 unsigned used=0,start=0,query=0;
 unsigned file=!(flags&(spaces|segment))&&length>=5&&lower8(url[0])=='f'&&
               lower8(url[1])=='i'&&lower8(url[2])=='l'&&lower8(url[3])=='e'&&url[4]==':';
 if(file){
  while(start+5<length&&url_separator1411(url[start+5]))++start;
  unsigned slash=start;
  start+=5;
  if(length-start>=3&&url[start+1]==':'&&url_separator1411(url[start+2]))slash=3;
  memcpy(escaped,u"file:",5*sizeof(*escaped));used=5;
  for(unsigned i=0;i<slash;++i)escaped[used++]='/';
 }
 for(unsigned i=start;i<length;++i){
  WCHAR ch=url[i];
  if(!(flags&segment)&&(ch=='?'||(!file&&ch=='#')))query=1;
  unsigned encode=0;
  if(flags&spaces)encode=ch==' '&&(!(flags&extra)||!query);
  else if(!query){
   if(file&&ch=='\\')ch='/';
   encode=ch<=' '||(ch>=127&&ch<=255)||ch=='^'||ch=='&'||ch=='\x60'||
          ch=='{'||ch=='}'||ch=='|'||ch==']'||ch=='['||ch=='"'||ch=='<'||
          ch=='>'||ch=='\\'||(ch=='%'&&(flags&percent))||(file&&ch=='#')||
          ((flags&segment)&&(ch=='/'||ch=='?'||ch=='#'));
  }
  if(!encode){escaped[used++]=ch;continue;}
  escaped[used++]='%';escaped[used++]=hex[ch>>4];escaped[used++]=hex[ch&15];
 }
 escaped[used]=0;
 if(*capacity<=used){*capacity=used+1;return (int)0x80004003u;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(used+1)*sizeof(*out),2,0,0))
  return (int)0x80004003u;
 memcpy(out,escaped,(used+1)*sizeof(*out));
 *capacity=used;
 return 0;
}
static int url_escaped_separator1411(const WCHAR *url,unsigned length){
 return length>=3&&url[0]=='%'&&
        ((url[1]=='5'&&lower8(url[2])=='c')||(url[1]=='2'&&lower8(url[2])=='f'));
}
static int path_create_from_url1411(const WCHAR *url,WCHAR *out,unsigned *capacity,unsigned flags,
                                    unsigned escaped_drive){
 if(!url||!out||!capacity||flags)return (int)0x80070057u;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 unsigned length=url_bounded_length1411(url);
 if(length>=2084||(!escaped_drive&&(length<8||lower8(url[0])!='f'||lower8(url[1])!='i'||
    lower8(url[2])!='l'||lower8(url[3])!='e'||url[4]!=':')))
  return (int)0x80070057u;
 unsigned start=escaped_drive?0:5;
 while(start<length&&url_separator1411(url[start]))++start;
 if(start>8)return (int)0x80070057u;
 if(start==7&&length-start>=10){
  static const unsigned char host[]="localhost";
  unsigned i=0;
  while(i<9&&lower8(url[start+i])==host[i])++i;
  if(i==9&&url_separator1411(url[start+9]))start+=10;
 }
 if(length-start<3||lower8(url[start])<'a'||lower8(url[start])>'z'||
    url[start+1]!=':'||
    (escaped_drive?!url_escaped_separator1411(url+start+2,length-start-2):
                    !url_separator1411(url[start+2])))
  return (int)0x80070057u;
 WCHAR path[2084];
 unsigned used=0;
 for(unsigned i=start;i<length;){
  WCHAR ch=url[i++];
  if(ch=='?'||ch=='#')return (int)0x80070057u;
  if(ch!='%'){
   path[used++]=ch=='/'?'\\':ch;
   continue;
  }
  char encoded[2084];
  unsigned count=0;
  do{
   if(length-i<2)return (int)0x80070057u;
   int high=url_hex1411(url[i]),low=url_hex1411(url[i+1]);
   if(high<0||low<0||(!high&&!low))return (int)0x80070057u;
   encoded[count++]=(char)((high<<4)|low);
   i+=2;
   if(i==length||url[i]!='%')break;
   ++i;
  }while(1);
  encoded[count]=0;
  int decoded=utf8_to16(encoded,path+used,2084-used);
  if(decoded<0)return (int)0x80070057u;
  for(int j=0;j<decoded;++j)if(path[used+(unsigned)j]=='/')path[used+(unsigned)j]='\\';
  used+=(unsigned)decoded;
 }
 path[used]=0;
 if(*capacity<=used){*capacity=used+1;return (int)0x80004003u;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(used+1)*sizeof(*out),2,0,0))
  return (int)0x80004003u;
 memcpy(out,path,(used+1)*sizeof(*out));
 *capacity=used;
 return 0;
}
static int MS f_PathCreateFromUrlW(const WCHAR *url,WCHAR *out,unsigned *capacity,unsigned flags){
 return path_create_from_url1411(url,out,capacity,flags,0);
}
static int MS f_UrlCombineW(const WCHAR *base,const WCHAR *relative,WCHAR *out,
                            unsigned *capacity,unsigned flags){
 unsigned a=url_bounded_length1411(base),b=url_bounded_length1411(relative);
 if(a==2084||b==2084)return (int)0x80070057u;
 if(url_scheme_end1411(relative,b))return f_UrlCanonicalizeW(relative,out,capacity,flags);
 if(!b)return f_UrlCanonicalizeW(base,out,capacity,flags);
 unsigned scheme=url_scheme_end1411(base,a),root=scheme;
 if(a-root>=2&&base[root]=='/'&&base[root+1]=='/'){
  root+=2;
  while(root<a&&base[root]!='/'&&base[root]!='?'&&base[root]!='#')++root;
 }
 unsigned prefix=root,slash=0;
 if(relative[0]=='/'&&b>1&&relative[1]=='/')prefix=scheme;
 else if(relative[0]!='/'){
  unsigned end=root;
  while(end<a&&base[end]!='?'&&base[end]!='#')++end;
  if(relative[0]=='#'){
   while(end<a&&base[end]!='#')++end;
   prefix=end;
  }else if(relative[0]=='?')prefix=end;
  else{
   prefix=end;
   while(prefix>root&&base[prefix-1]!='/')--prefix;
   slash=prefix==root&&root>scheme;
  }
 }
 if(prefix+slash+b>=2084)return (int)0x80070057u;
 WCHAR combined[2084];
 memcpy(combined,base,prefix*sizeof(WCHAR));
 if(slash)combined[prefix++]='/';
 memcpy(combined+prefix,relative,(b+1)*sizeof(WCHAR));
 return f_UrlCanonicalizeW(combined,out,capacity,flags);
}
static int MS f_UrlGetPartW(const WCHAR *url,WCHAR *out,unsigned *capacity,
                             unsigned part,unsigned flags){
 unsigned length=url_bounded_length1411(url);
 if(length==2084||!out||!capacity||part<1||part>6||(flags&~1u))
  return (int)0x80070057u;
 unsigned scheme=url_scheme_end1411(url,length);
 if(!scheme)return (int)0x80004005u;
 unsigned first=0,last=0;
 if(part==1)last=scheme-1;
 else if(part==6){
  first=scheme;
  while(first<length&&url[first]!='?'&&url[first]!='#')++first;
  if(first<length&&url[first]=='?'){
   last=++first;
   while(last<length&&url[last]!='#')++last;
  }else last=first;
 }else{
  if(length-scheme<2||url[scheme]!='/'||url[scheme+1]!='/')return (int)0x80004005u;
  unsigned start=scheme+2,end=start,user_end=start,host=start;
  while(end<length&&url[end]!='/'&&url[end]!='?'&&url[end]!='#'){
   if(url[end]=='@'){user_end=end;host=end+1;}
   ++end;
  }
  unsigned host_end=host;
  if(host_end<end&&url[host_end]=='['){
   while(host_end<end&&url[host_end]!=']')++host_end;
   if(host_end<end)++host_end;
  }
  while(host_end<end&&url[host_end]!=':')++host_end;
  if(part==2){first=host;last=host_end;}
  else if(part==5){
   if(host_end==end)return (int)0x80070057u;
   first=host_end+1;last=end;
  }else{
   if(user_end==start)return (int)0x80070057u;
   unsigned colon=start;
   while(colon<user_end&&url[colon]!=':')++colon;
   if(part==3){first=start;last=colon;}
   else{
    if(colon==user_end)return (int)0x80070057u;
    first=colon+1;last=user_end;
   }
  }
 }
 unsigned prefix=(flags&1)&&part>1&&part<6&&last>first?scheme:0;
 unsigned units=prefix+last-first;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)capacity,sizeof(*capacity),3,0,0))
  return (int)0x80004003u;
 if(*capacity<=units){*capacity=units+1;return (int)0x80004003u;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)out,(units+1)*sizeof(*out),2,0,0))
  return (int)0x80004003u;
 WCHAR result[2084];
 for(unsigned i=0;i<prefix;++i)result[i]=(WCHAR)lower8(url[i]);
 for(unsigned i=first;i<last;++i)result[prefix+i-first]=part==1?(WCHAR)lower8(url[i]):url[i];
 result[units]=0;
 memcpy(out,result,(units+1)*sizeof(*out));
 *capacity=units;
 return 0;
}
static int MS f_PathIsURLW(const WCHAR *url){
 unsigned length=url_bounded_length1411(url);
 return length<2084&&url_scheme_end1411(url,length)>2;
}
static int MS f_UrlIsW(const WCHAR *url,unsigned kind){
 if(!url||kind>6||kind==4)return 0;
 unsigned units=0;
 while(units<2084&&url[units])++units;
 if(!units||units==2084)return 0;
 unsigned scheme=0;
 while(scheme<units&&url[scheme]!=':'){
  unsigned ch=lower8(url[scheme]);
  if(!((ch>='a'&&ch<='z')||(ch>='0'&&ch<='9')||ch=='+'||ch=='-'||ch=='.'))return 0;
  ++scheme;
 }
 if(scheme<2||scheme==units)return 0;
 if(!kind)return 1;
 unsigned file=url_scheme_matches1411(url,scheme,"file");
 if(kind==3)return file;
 unsigned script=url_scheme_matches1411(url,scheme,"javascript")||
                 url_scheme_matches1411(url,scheme,"vbscript")||
                 url_scheme_matches1411(url,scheme,"about");
 unsigned opaque=script||url_scheme_matches1411(url,scheme,"mailto")||
                        url_scheme_matches1411(url,scheme,"shell");
 if(kind==1)return opaque;
 if(kind==2)return script||url_scheme_matches1411(url,scheme,"mk")||
                          url_scheme_matches1411(url,scheme,"res");
 unsigned tail=scheme+1;
 if(kind==6){
  if(opaque)return 0;
  for(unsigned i=tail;i+1<units;++i)
   if(url[i]=='?')return url[i+1]!='#';
  return 0;
 }
 unsigned last=tail;
 while(last<units&&url[last]!='?'&&url[last]!='#')++last;
 if(last==tail||url_separator1411(url[last-1]))return 1;
 if(last-tail<2||!url_separator1411(url[tail])||!url_separator1411(url[tail+1]))return 0;
 for(unsigned i=tail+2;i<last;++i)if(url_separator1411(url[i]))return 0;
 return 1;
}
#include "error-mode148.inc"
#include "shell-folders148.inc"
#endif
static WCHAR *MS f_CharUpperW(WCHAR*p){if((uintptr_t)p<=65535){unsigned v=(unsigned)(uintptr_t)p;if(v>='a'&&v<='z')v-=32;return (WCHAR*)(uintptr_t)v;}for(unsigned i=0;p&&p[i];++i)if(p[i]>='a'&&p[i]<='z')p[i]-=32;return p;}
static const char *MS f_CharPrevExA(unsigned cp,const char*start,const char*current,unsigned flags){(void)flags;if(current<=start)return start;const char*p=current-1;if(cp==65001||cp==0||cp==1)while(p>start&&((uint8_t)*p&0xc0)==0x80)--p;return p;}
#include "format-message148.inc"
static void *MS f_LocalFree(void*p){if(!p)return 0;if(global_contains146(p)||allocation_size8(p)==SIZE_MAX){last8(6);return p;}free8(p);return 0;}
static int leap8(unsigned year){return !(year%4)&&(year%100||!(year%400));}
static int MS f_FileTimeToSystemTime(const uint64_t*time,uint16_t*out){if(!time||!out)return 0;uint64_t seconds=*time/10000000,days=seconds/86400;unsigned year=1601;uint64_t remaining=days;while(year<=9999&&remaining>=(uint64_t)(365+leap8(year))){remaining-=365+(unsigned)leap8(year);++year;}if(year>9999){last8(87);return 0;}static const unsigned months[]={31,28,31,30,31,30,31,31,30,31,30,31};unsigned month=0;while(month<11){unsigned n=months[month]+(month==1&&leap8(year));if(remaining<n)break;remaining-=n;++month;}out[0]=(uint16_t)year;out[1]=(uint16_t)(month+1);out[2]=(uint16_t)((days+1)%7);out[3]=(uint16_t)(remaining+1);out[4]=(uint16_t)((seconds/3600)%24);out[5]=(uint16_t)((seconds/60)%60);out[6]=(uint16_t)(seconds%60);out[7]=(uint16_t)((*time%10000000)/10000);return 1;}
#ifdef ENGINE_M14
static void MS f_GetSystemTime(uint16_t*out){
 if(!out||sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)out,16,2,0,0))fail8("GetSystemTime requires a writable SYSTEMTIME output.");
 uint64_t time=sys8(W8_SYS_TIME,1,0,0,0,0);if(!time||!f_FileTimeToSystemTime(&time,out))fail8("The UTC system clock could not be read.");
}
#include "time-zone1411.inc"
#endif
static int MS f_FileTimeToDosDateTime(const uint64_t*time,uint16_t*date,uint16_t*clock){uint16_t s[8];if(!date||!clock||!f_FileTimeToSystemTime(time,s)||s[0]<1980||s[0]>2107)return 0;*date=(uint16_t)(((s[0]-1980)<<9)|(s[1]<<5)|s[3]);*clock=(uint16_t)((s[4]<<11)|(s[5]<<5)|(s[6]/2));return 1;}
static int MS f_DosDateTimeToFileTime(unsigned date,unsigned time,uint64_t*out){unsigned year=1980+(date>>9),month=(date>>5)&15,day=date&31,hour=time>>11,minute=(time>>5)&63,second=(time&31)*2;static const unsigned lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};if(!out||month<1||month>12||!day||day>lengths[month-1]+(month==2&&leap8(year))||hour>23||minute>59||second>59){last8(87);return 0;}uint64_t days=0;for(unsigned y=1601;y<year;++y)days+=365+(unsigned)leap8(y);for(unsigned m=1;m<month;++m)days+=lengths[m-1]+(m==2&&leap8(year));days+=day-1;*out=(days*86400+hour*3600+minute*60+second)*10000000;return 1;}
static int MS f_FileTimeToLocalFileTime(const uint64_t*in,uint64_t*out){if(!in||!out)return 0;*out=*in;return 1;}
static int MS f_LocalFileTimeToFileTime(const uint64_t*in,uint64_t*out){return f_FileTimeToLocalFileTime(in,out);}
static int MS f_CompareFileTime(const uint64_t*a,const uint64_t*b){return win_compare36(*a,*b);}

#include "providers145.inc"
static unsigned provider8(const char*name){
#ifdef ENGINE_M14
 if(!case8(name,"combase.dll"))return 9;
#endif
 if(!case8(name,"kernelbase.dll"))return 1;for(unsigned id=1;id<PROVIDERS145;++id)if(!case8(name,provider_names145[id]))return id;return 0;}

static unsigned dll_leaf_suffix8(const char *name,char out[256]){
 unsigned i=0;
 for(;i<256&&name[i];++i)
  if(name[i]=='.'||name[i]=='/'||name[i]=='\\')return 0;
 if(!i||i>256-sizeof(".dll"))return 0;
 memmove(out,name,i);
 memcpy(out+i,".dll",sizeof(".dll"));
 return 1;
}
#ifdef ENGINE_M14
#include <engine/winmodtemp36.h>
static const struct {unsigned id;const char *native,*windows,*stem;} system_aliases36[]={
 {1,SYSTEM_K32_PATH36,SYSTEM_K32_WIN36,"kernel32"},
 {30,SYSTEM_NT_PATH36,SYSTEM_NT_WIN36,"ntdll"},
 {44,SYSTEM_WS_PATH36,SYSTEM_WS_WIN36,"wsock32"},
 {37,SYSTEM_WS2_PATH36,SYSTEM_WS2_WIN36,"ws2_32"},
 {45,SYSTEM_RPC_PATH36,SYSTEM_RPC_WIN36,"rpcrt4"}
};
#define SYSTEM_ALIASES36 (sizeof(system_aliases36)/sizeof(system_aliases36[0]))
static int mapped_provider36(unsigned id){
 for(unsigned i=0;i<SYSTEM_ALIASES36;++i)if(system_aliases36[i].id==id)return 1;
 return 0;
}
static int obsolete_token36(HANDLE h){
 return h>=0x70000000&&h<0x80000000&&!(h&65535)&&mapped_provider36((unsigned)(h-0x70000000)>>16);
}
#endif
static unsigned module_path_alias36(const char *path,char *out,unsigned cap){
#ifdef ENGINE_M14
 for(unsigned i=0;i<SYSTEM_ALIASES36;++i){
  if(case8(path,system_aliases36[i].native))continue;
  const char *alias=system_aliases36[i].windows;
  if(cap<=len8(alias))return 206;
  copy8(out,alias,cap);return 0;
 }
 unsigned e=module_temp_alias36(path,job8->product_root,job8->user_root,out,cap);
 if(e)return e==1?0:e;
#endif
 winpath8(path,out,cap);
 return 0;
}
static HANDLE MS f_GetModuleHandleA(const char*name){
 if(!name)return pe8_main();
 char normalized[512];
 if(len8(name)>=sizeof(normalized)){last8(206);return 0;}
 copy8(normalized,name,sizeof(normalized));
 char *leaf=normalized;
 unsigned dot=0;
 for(char *p=normalized;*p;++p){
  if(*p=='/')*p='\\';
  if(*p=='\\'){leaf=p+1;dot=0;}
  if(*p=='.')dot=1;
 }
 if(!*leaf){last8(126);return 0;}
 if(!dot){
  if(len8(normalized)+sizeof(".dll")>sizeof(normalized)){last8(206);return 0;}
  append8(normalized,".dll",sizeof(normalized));
 }
 name=normalized;
 uint64_t real=pe8_module(leaf);
 if(real){
  if(leaf==name)return real;
  const char *path=pe8_path(real);
  if(path){
   char full[512];if(module_path_alias36(path,full,sizeof(full))){last8(206);return 0;}
   if(!case8(full,name))return real;
  }
 }
 unsigned id=provider8(leaf);
 if(id){
  if(leaf!=name){
   char system[512]="C:\\Windows\\System32\\";
   append8(system,provider_names145[id],sizeof(system));
   if(case8(name,system)){last8(126);return 0;}
  }
#ifdef ENGINE_M14
  if(mapped_provider36(id))return pe8_system36(id);
#endif
  return 0x70000000+id*0x10000;
 }
 last8(126);
 return 0;
}
static HANDLE MS f_GetModuleHandleW(const WCHAR*name){if(!name)return pe8_main();char text[512];if(utf16_to8(name,text,512)<0){last8(206);return 0;}return f_GetModuleHandleA(text);}
static int MS f_GetModuleHandleExW(unsigned flags,const WCHAR *name,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
 *out=0;
 if((flags&~7u)||(flags&3u)==3u||((flags&4u)&&!name)){last8(87);return 0;}
 unsigned error;
 if((flags&4u)||!name)error=pe8_module_handle1411(0,(uintptr_t)name,flags,0,out);
 else{
  char text[256],path[256];
  int length=utf16_to8(name,text,sizeof(text));
  if(length<0){last8(206);return 0;}
  int full_path=0,dot=0;
  for(int i=0;i<length;++i){
   if(text[i]=='/'||text[i]=='\\'||text[i]==':'){full_path=1;dot=0;}
   else if(text[i]=='.')dot=1;
  }
  if(!length){last8(126);return 0;}
#ifdef ENGINE_M14
  for(unsigned i=0;i<SYSTEM_ALIASES36;++i){
   unsigned id=system_aliases36[i].id;
   if(!case8(text,system_aliases36[i].windows)||
      (!full_path&&(!case8(text,provider_names145[id])||!case8(text,system_aliases36[i].stem)))){
    *out=pe8_system36(id);if(!*out)last8(126);return *out!=0;
   }
  }
#endif
  if(full_path){
   if(!nativepath8(name,path)){last8(126);return 0;}
   length=(int)len8(path);
  }else copy8(path,text,sizeof(path));
  if(!dot){
   if((unsigned)length+sizeof(".dll")>sizeof(path)){last8(206);return 0;}
   append8(path,".dll",sizeof(path));
  }else if(length&&path[length-1]=='.')path[length-1]=0;
  error=pe8_module_handle1411(path,0,flags,full_path,out);
  if(error==126&&!full_path){
   unsigned provider=provider8(path);
#ifdef ENGINE_M14
   if(mapped_provider36(provider)){*out=pe8_system36(provider);error=*out?0:126;}
   else
#endif
   if(provider){*out=0x70000000+provider*0x10000;error=0;}
  }
 }
 if(error)last8(error);
 return !error;
}
static void *MS f_RtlPcToFileHeader(const void *address,void **image){
 if(!image||sys8(W8_SYS_ACCESS,(uintptr_t)image,sizeof(*image),2,0,0))return 0;
 uint64_t base=0;
 pe8_module_handle1411(0,(uintptr_t)address,6,0,&base);
 return *image=(void*)(uintptr_t)base;
}
#ifdef ENGINE_M14
static unsigned provider_misses1411;
static void provider_miss1411(const char *library,const char *name){
 if((uintptr_t)name<65536)return;
 unsigned seen=__atomic_load_n(&provider_misses1411,__ATOMIC_RELAXED);
 if(seen>=24||!__atomic_compare_exchange_n(&provider_misses1411,&seen,seen+1,
                                          0,__ATOMIC_RELAXED,__ATOMIC_RELAXED))return;
 char symbol[97];
 unsigned i=0;
 for(;i<sizeof(symbol)-1;++i){
  uintptr_t address=(uintptr_t)name+i;
  if(address<(uintptr_t)name||sys8(W8_SYS_ACCESS,address,1,1,0,0))break;
  char c=*(const char *)address;
  if(c<33||c>126)break;
  symbol[i]=c;
 }
 symbol[i]=0;
 print8("Unavailable provider export: ");print8(library);
 print8("!");print8(symbol);print8("\n");
}
#endif
static void *MS f_GetProcAddress(HANDLE module,const char*name){
 if(module>=0x70010000&&module<UINT64_C(0x70000000)+PROVIDERS145*65536u&&!(module&65535)){
#ifdef ENGINE_M14
  if(obsolete_token36(module)){last8(126);return 0;}
#endif
  const char *library=provider_names145[(module-0x70000000)/65536];
  void *p=resolve8(library,(uintptr_t)name<65536?0:name,
                   (uintptr_t)name<65536?(unsigned)(uintptr_t)name:0);
  if(guard_address144(p)||guard_address145(p))p=0;
  if(!p){
#ifdef ENGINE_M14
   provider_miss1411(library,name);
#endif
   last8(127);
  }
  return p;
 }

 void*p=pe8_symbol(module,(uintptr_t)name<65536?0:name,(uintptr_t)name<65536?(unsigned)(uintptr_t)name:0);if(guard_address144(p)||guard_address145(p))p=0;if(!p)last8(127);return p;
}
#ifdef ENGINE_M14
static HANDLE MS f_AddDllDirectory(const WCHAR *name){
 char path[256];
 w8_file_info info;
 if(!name||!nativepath8(name,path)){last8(87);return 0;}
 if(stat8(path,&info)||info.kind!=2){last8(3);return 0;}
 HANDLE cookie=pe8_add_directory1411(path);
 if(!cookie)last8(5);
 return cookie;
}
static int MS f_RemoveDllDirectory(HANDLE cookie){
 unsigned removed=pe8_remove_directory1411(cookie);
 if(!removed)last8(87);
 return removed;
}
static int MS f_SetDllDirectoryW(const WCHAR *name){
 if(!name||!*name)return pe8_set_directory36(0);
 char path[256];
 w8_file_info info;
 if(!nativepath8(name,path)){last8(87);return 0;}
 if(stat8(path,&info)||info.kind!=2){last8(3);return 0;}
 if(!pe8_set_directory36(path)){last8(5);return 0;}
 return 1;
}
static int MS f_SetDefaultDllDirectories(unsigned flags){
 if(!flags||(flags&~0x1e00u)){last8(87);return 0;}
 if(flags&0x1000u)flags|=0xe00u;
 pe8_set_default_search1412(flags&0xe00u);
 return 1;
}
#endif
static HANDLE MS f_LoadLibraryExW(const WCHAR*name,HANDLE file,unsigned flags){
 unsigned search=flags&0x1f00u;
#ifdef ENGINE_M14
 if(file||(flags&~0x1f08u)||((flags&8u)&&search)){last8(50);return 0;}
#else
 if(file||(flags&~8u)){last8(50);return 0;}
#endif
 if(search&0x1000u)search|=0xe00u;
 search&=~0x1000u;
 char text[256];if(!name||utf16_to8(name,text,256)<0){last8(206);return 0;}
 unsigned separator=0,dot=0,i=0;
 for(;text[i];++i){
  if(text[i]=='/'||text[i]=='\\'){separator=1;dot=0;}
  else if(text[i]=='.')dot=1;
 }
 if(!separator&&!dot&&i){
  if(i>sizeof(text)-sizeof(".dll")){last8(206);return 0;}
  dll_leaf_suffix8(text,text);
 }
 if((search&0x100u)&&(!separator||i<3||text[1]!=':'||(text[2]!='/'&&text[2]!='\\'))){
  last8(87);return 0;
 }
 /* Only the exact native system directory can name an in-memory
  * system provider. Private absolute paths still require a real file. */
 const char *provider_name=text;
 static const char system_dir[]="C:\\Windows\\System32\\";
 if(separator&&i>sizeof(system_dir)-1){
  char prefix[sizeof(system_dir)];
  for(unsigned j=0;j<sizeof(system_dir)-1;j++)
   prefix[j]=text[j]=='/'?'\\':text[j];
  prefix[sizeof(system_dir)-1]=0;
  if(!case8(prefix,system_dir))provider_name+=sizeof(system_dir)-1;
 }
 unsigned id=provider8(provider_name);
#ifdef ENGINE_M14
 if(mapped_provider36(id))return pe8_system36(id);
#endif
 if(id)return 0x70000000+id*0x10000;
 char path[256];
 unsigned error=126;
 if(!separator){HANDLE found=pe8_named(text,&error,search);if(!found)last8(error);return found;}
 if(!nativepath8(name,path)){last8(126);return 0;}
 w8_file_info info;if(stat8(path,&info)){last8(126);return 0;}
 unsigned load_flags=search|(flags&8u);
 HANDLE found=pe8_load_search1411(path,&error,load_flags);
 if(!found)last8(error);
 return found;
}
static int MS f_DisableThreadLibraryCalls(HANDLE module){
 unsigned error=pe8_disable_thread_notifications(module);
 if(error)last8(error);
 return !error;
}
static HANDLE MS f_LoadLibraryW(const WCHAR*name){return f_LoadLibraryExW(name,0,0);}
static HANDLE MS f_LoadLibraryExA(const char*name,HANDLE file,unsigned flags){WCHAR wide[256];if(!name){last8(87);return 0;}if(!f_MultiByteToWideChar(0,8,name,-1,wide,256))return 0;return f_LoadLibraryExW(wide,file,flags);}
static HANDLE MS f_LoadLibraryA(const char*name){WCHAR wide[256];if(utf8_to16(name,wide,256)<0)return 0;return f_LoadLibraryW(wide);}
static int MS f_FreeLibrary(HANDLE module){
#ifdef ENGINE_M14
 if(obsolete_token36(module)){last8(6);return 0;}
#endif
 for(unsigned id=1;id<PROVIDERS145;++id)if(module==0x70000000+id*0x10000)return 1;if(pe8_release(module))return 1;last8(6);return 0;}
#ifdef ENGINE_M14
static NORETURN void MS f_FreeLibraryAndExitThread(HANDLE module,unsigned code){
 f_FreeLibrary(module);
 f_ExitThread(code);
}
#endif
#include <engine/winmodule36.h>
static unsigned module_name36(HANDLE module,void *out,unsigned cap,unsigned wide){
 if(!cap){last8(122);return 0;}
 if(!out){last8(998);return 0;}
 char win[512];WCHAR units[512];
 const char *path=pe8_path(module?module:pe8_main());
 if(path){if(module_path_alias36(path,win,sizeof(win))){last8(206);return 0;}}
 else if(module>=0x70010000&&module<UINT64_C(0x70000000)+PROVIDERS145*65536u&&!(module&65535)){
#ifdef ENGINE_M14
  if(obsolete_token36(module)){last8(126);return 0;}
#endif
  copy8(win,"C:\\Windows\\System32\\",sizeof(win));
  append8(win,provider_names145[(module-0x70000000)/65536],sizeof(win));
 }else{last8(126);return 0;}
 int n=utf8_to16(win,units,512);
 if(n<0){last8(1113);return 0;}
 void *text=wide?(void*)units:(void*)win;
 unsigned bytes,result=module_result36(text,wide,wide?(unsigned)n:len8(win),cap,&bytes);
 memcpy(out,text,bytes);
 if(result==cap)last8(122);
 return result;
}
static unsigned MS f_GetModuleFileNameW(HANDLE module,WCHAR*out,unsigned cap){
 return module_name36(module,out,cap,1);
}
static unsigned MS f_GetModuleFileNameA(HANDLE module,char*out,unsigned cap){
 return module_name36(module,out,cap,0);
}
#ifdef ENGINE_M14
#include "search-path1411.inc"
#endif
#ifdef ENGINE_M14
#include "argv148.inc"
#include "long-path148.inc"
#include "sid148.inc"
static int MS f_AllocateLocallyUniqueId(void *out){
 if(!out){last8(998);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_SECURITY148,4,(uintptr_t)out,0,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
static int MS f_ConvertSidToStringSidA(const void *sid,char **out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
 WCHAR *wide=0;
 if(!f_ConvertSidToStringSidW(sid,&wide)){*out=0;return 0;}
 // The SID grammar is ASCII. Narrow in place and keep LocalFree ownership.
 char *text=(char *)wide;
 for(unsigned i=0;;++i){
  WCHAR unit=wide[i];
  text[i]=(char)unit;
  if(!unit)break;
 }
 *out=text;
 return 1;
}
static int MS f_IsUserAnAdmin(void){
 const uint32_t sid[]={0x201u,0x05000000u,32,544};
 int member=0;
 return f_CheckTokenMembership(0,sid,&member)&&member;
}
#include "muldiv148.inc"
/* Native desktop and setup currently ship one UI language: US English. */
static uint16_t MS f_GetUserDefaultUILanguage(void){return windows_ui_language36;}
static uint16_t MS f_GetSystemDefaultUILanguage(void){return windows_ui_language36;}
#endif
static int MS f_IsDebuggerPresent(void){return 0;}
#include <engine/profile36.h>
static int MS f_LookupPrivilegeValueW(const WCHAR*system,const WCHAR*name,void*luid){
 if(!name||!luid){last8(87);return 0;}
 if(system&&sys8(W8_SYS_ACCESS,(uintptr_t)system,2,1,0,0)){last8(998);return 0;}
 if(system&&*system){last8(50);return 0;}
 uint16_t text[64];
 for(unsigned j=0;j<64;++j){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)name+2*j,2,1,0,0)){last8(998);return 0;}
  text[j]=name[j];
  if(!text[j])break;
  if(j==63){last8(1313);return 0;}
 }
 uint64_t id=profile_luid36(text);
 if(!id){last8(1313);return 0;}
 if(sys8(W8_SYS_ACCESS,(uintptr_t)luid,8,2,0,0)){last8(998);return 0;}
 memcpy(luid,&id,8);return 1;
}
#ifdef ENGINE_M14
/* USB sessions occupy the entire 01 prefix. Token handles stay local to
 * this runtime and never enter the USB file dispatch path. */
#define TOKEN_TAG36 UINT64_C(0x1754000000000000)
_Static_assert((TOKEN_TAG36>>62)!=1,"Profile tokens must not enter USB dispatch");
_Static_assert(TOKEN_TAG36!=W8_THREAD_DUP_TAG1411,"Token and thread handles must differ");
static lock142 token_lock1411;
static struct {HANDLE handle;unsigned access,type,level;} tokens1411[32];
static unsigned token_generation1411;
static unsigned token_create1411(unsigned access,unsigned type,unsigned level,HANDLE *out){
 unsigned i=0;
 while(i<32&&tokens1411[i].handle)++i;
 if(i==32||token_generation1411==UINT32_MAX)return 8;
 *out=TOKEN_TAG36|((uint64_t)++token_generation1411<<5)|i;
 tokens1411[i].handle=*out;
 tokens1411[i].access=access;
 tokens1411[i].type=type;
 tokens1411[i].level=level;
 return 0;
}
static int token_close1411(HANDLE handle){
 if((handle&UINT64_C(0xffff000000000000))!=TOKEN_TAG36)return 0;
 unsigned i=handle&31;
 lock_enter142(&token_lock1411);
 int valid=tokens1411[i].handle==handle;
 if(valid)tokens1411[i].handle=0;
 lock_leave142(&token_lock1411);
 return valid?1:-1;
}
static int MS f_OpenProcessToken(HANDLE process,unsigned access,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 if(process!=UINT64_MAX){last8(6);return 0;}
 if(access&~0x2002au){last8(5);return 0;}
 int64_t profile=(int64_t)sys8(W8_SYS_SECURITY148,0,0,0,0,0);
 if(profile<0){last8((unsigned)-profile);return 0;}
 lock_enter142(&token_lock1411);
 unsigned error=token_create1411(access,1,0,out);
 lock_leave142(&token_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_DuplicateToken(HANDLE token,unsigned level,HANDLE *out){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 if(level>1){last8(level>3?87:50);return 0;}
 unsigned i=token&31;
 lock_enter142(&token_lock1411);
 unsigned error=!token||tokens1411[i].handle!=token?6:
                !(tokens1411[i].access&2)?5:token_create1411(8,2,level,out);
 lock_leave142(&token_lock1411);
 if(error)last8(error);
 return !error;
}
static int MS f_GetTokenInformation(HANDLE token,unsigned kind,void *out,
                                    unsigned bytes,unsigned *required){
 if(!required||sys8(W8_SYS_ACCESS,(uintptr_t)required,sizeof(*required),2,0,0)){
  last8(87);return 0;
 }
 unsigned i=token&31,error=0,value=0;
 lock_enter142(&token_lock1411);
 if(!token||tokens1411[i].handle!=token)error=6;
 else if(!(tokens1411[i].access&8))error=5;
 else if(kind==3)value=PROFILE_PRIVILEGE_COUNT36; /* TokenPrivileges */
 else if(kind==8)value=tokens1411[i].type;
 else if(kind==9&&tokens1411[i].type==2)value=tokens1411[i].level;
 else if(kind!=1)error=kind==9?1349:50;
 lock_leave142(&token_lock1411);
 if(!error&&kind==1){
  struct { void *sid; unsigned attributes; unsigned padding; uint8_t data[W8_PROFILE_SID_BYTES1411]; } user={0};
  *required=offsetof(__typeof__(user),data)+sizeof(user.data);
  if(bytes<*required)error=122;
  else if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,*required,2,0,0))error=998;
  else {
   int64_t status=(int64_t)sys8(W8_SYS_SECURITY148,1,(uintptr_t)user.data,sizeof(user.data),0,0);
   if(status<0)error=(unsigned)-status;
   else {
    user.sid=(uint8_t *)out+offsetof(__typeof__(user),data);
    memcpy(out,&user,*required);
    return 1;
   }
  }
 }
 if(!error){
  *required=sizeof(value);
  if(bytes<sizeof(value))error=122;
  else if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(value),2,0,0))error=998;
  else memcpy(out,&value,sizeof(value));
 }
 if(error)last8(error);
 return !error;
}
static int MS f_ImpersonateLoggedOnUser(HANDLE token){
 (void)token;
 last8(50);
 return 0;
}
static int MS f_SetThreadToken(const HANDLE *thread,HANDLE token){
 if(!thread&&!token)return 1;
 last8(50);
 return 0;
}
static int MS f_RevertToSelf(void){return 1;}
static int MS f_OpenThreadToken(HANDLE thread,unsigned access,int as_self,HANDLE *out){
 (void)access;(void)as_self;
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 last8(thread==UINT64_MAX-1?1008:6);
 return 0;
}
#else
static int MS f_OpenProcessToken(HANDLE process,unsigned access,HANDLE*out){(void)process;(void)access;if(out)*out=0;last8(50);return 0;}
#endif
static int MS f_AdjustTokenPrivileges(HANDLE token,int disable,void*new_state,unsigned size,void*previous,unsigned*needed){
#ifdef ENGINE_M14
 unsigned i=token&31,count=0,changed=0;
 lock_enter142(&token_lock1411);
 unsigned valid=token&&tokens1411[i].handle==token,access=tokens1411[i].access;
 lock_leave142(&token_lock1411);
 if(!valid){last8(6);return 0;}
 if(!disable){
  if(!new_state){last8(87);return 0;}
  if(sys8(W8_SYS_ACCESS,(uintptr_t)new_state,4,1,0,0)){last8(998);return 0;}
  memcpy(&count,new_state,4);
  if(count>(UINT32_MAX-4)/12||sys8(W8_SYS_ACCESS,(uintptr_t)new_state,4u+12u*count,1,0,0)){
   last8(998);return 0;
  }
 }
 unsigned status=profile_adjust36(access,previous!=0,disable,count,size,&changed);
 if(status==5){last8(5);return 0;}
 if(previous){
  if(!needed||sys8(W8_SYS_ACCESS,(uintptr_t)needed,4,2,0,0)){last8(998);return 0;}
  *needed=4;
  if(status==122){last8(122);return 0;}
  if(sys8(W8_SYS_ACCESS,(uintptr_t)previous,4,2,0,0)){last8(998);return 0;}
  memcpy(previous,&changed,4);
 }
 last8(status);return 1;
#else
 (void)token;(void)disable;(void)new_state;(void)size;(void)previous;(void)needed;last8(50);return 0;
#endif
}
static int MS f_GetFileSecurityW(const WCHAR*file,unsigned info,void*out,unsigned length,unsigned*needed){
 if(info!=4){last8(50);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_SECURITY148,3,(uintptr_t)file,(uintptr_t)out,length,(uintptr_t)needed);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
static int MS f_SetFileSecurityW(const WCHAR*file,unsigned info,const void*data){
 if(info!=4){last8(50);return 0;}
 int64_t result=(int64_t)sys8(W8_SYS_SECURITY148,2,(uintptr_t)file,(uintptr_t)data,0,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
typedef struct {unsigned live;char key[256];} reg_handle8;
static reg_handle8 registry_handles8[16];
static int MS legacy_RegOpenKeyExW(HANDLE root,const WCHAR*key,unsigned options,unsigned access,HANDLE*out){
 (void)options;(void)access;if(!out)return 87;*out=0;char text[256];if(utf16_to8(key,text,256)<0)return 87;
 if((root&UINT64_C(0xffffffff))!=0x80000001u&&(root&UINT64_C(0xffffffff))!=0x80000002u)return 2;
 char file[256];copy8(file,job8->product_root,256);append8(file,"/registry.txt",256);void*data=0;unsigned bytes=load8(file,&data,65536);if(!bytes)return 2;
 unsigned match=0;char wanted[280];wanted[0]=(root&0xffffffffu)==0x80000001u?'1':'2';wanted[1]='|';copy8(wanted+2,text,sizeof(wanted)-2);append8(wanted,"|",sizeof(wanted));unsigned n=len8(wanted);
 for(unsigned at=0;at<bytes;){unsigned end=at;while(end<bytes&&((char*)data)[end]!='\n')++end;if(end-at>=n&&!memcmp((char*)data+at,wanted,n))match=1;at=end+1;}free8(data);if(!match)return 2;
 unsigned id=0;while(id<16&&registry_handles8[id].live)++id;if(id==16)return 8;registry_handles8[id].live=1;copy8(registry_handles8[id].key,wanted,256);*out=0x4000+id;return 0;
}
static int MS legacy_RegQueryValueExW(HANDLE h,const WCHAR*name,unsigned*reserved,unsigned*type,void*out,unsigned*bytes){
 if(reserved||!bytes||h<0x4000||h>=0x4010||!registry_handles8[h-0x4000].live)return 87;char key[512],value[128];copy8(key,registry_handles8[h-0x4000].key,512);if(utf16_to8(name,value,128)<0)return 87;append8(key,value,512);append8(key,"|",512);
 char file[256];copy8(file,job8->product_root,256);append8(file,"/registry.txt",256);void*data=0;unsigned size=load8(file,&data,65536);if(!size)return 2;unsigned n=len8(key),status=2;
 for(unsigned at=0;at<size;){unsigned end=at;while(end<size&&((char*)data)[end]!='\n')++end;if(end-at>=n&&!memcmp((char*)data+at,key,n)){char temp[512];unsigned len=end-at-n;if(len>=sizeof(temp)){status=87;break;}memcpy(temp,(char*)data+at+n,len);temp[len]=0;WCHAR wide[512];int count=utf8_to16(temp,wide,512);if(count<0){status=87;break;}unsigned needed=((unsigned)count+1)*2;if(type)*type=1;unsigned capacity=*bytes;*bytes=needed;if(out&&capacity<needed){status=234;break;}if(out)memcpy(out,wide,needed);status=0;break;}at=end+1;}
 free8(data);return (int)status;
}
static int MS legacy_RegCloseKey(HANDLE h){if(h<0x4000||h>=0x4010||!registry_handles8[h-0x4000].live)return 6;memset(registry_handles8+(h-0x4000),0,sizeof(reg_handle8));return 0;}

#ifdef ENGINE_M14
static int MS f_RegCreateKeyTransactedW(HANDLE,const WCHAR*,unsigned,WCHAR*,unsigned,unsigned,void*,HANDLE*,unsigned*,HANDLE,void*);
#endif
#include "registry143.inc"
#ifdef ENGINE_M14
static int MS f_RegNotifyChangeKeyValue(HANDLE key,int tree,unsigned filter,HANDLE event,int async){
 unsigned saved=f_GetLastError();
 if(!async){
  event=f_CreateEventW(0,0,0,0);
  if(!event){unsigned error=f_GetLastError();last8(saved);return (int)error;}
 }
 w8_registry_request143 r={.root=key,.index=tree!=0,.bytes=filter,.data=event};
 int rc=registry_api143(13,&r,0);
 if(!async){
  if(!rc&&f_WaitForSingleObject(event,UINT32_MAX)!=0)rc=(int)f_GetLastError();
  f_CloseHandle(event);
 }
 last8(saved);
 return rc;
}
#endif

#define GUARD8(symbol,label) static NORETURN void MS symbol(void){fail8(label " is not implemented in this Windows profile.");}
/* Default terminate invokes abort. This profile has no installed SIGABRT
 * handler or error-reporting service. Do not run normal CRT exit callbacks. */
static NORETURN void MS f_abort(void){exit8(3);}
/* The UCRT reporting bit records a local process failure. No remote WER service. */
static unsigned abort_flags36=2;
static unsigned MS crt_abort_flags36(unsigned flags,unsigned mask){
 unsigned old=__atomic_load_n(&abort_flags36,__ATOMIC_ACQUIRE);
 for(;;){
  unsigned next=(old&~mask)|(flags&mask);
  if(__atomic_compare_exchange_n(&abort_flags36,&old,next,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return old;
 }
}
static NORETURN void MS crt_abort36(void){
 unsigned flags=__atomic_load_n(&abort_flags36,__ATOMIC_ACQUIRE);
 if(flags&1){
  static const char message[]="\nThis application has requested the Runtime to terminate it in an unusual way.\n";
  unsigned written=0;
  if(!f_WriteFile(f_GetStdHandle((unsigned)-12),message,sizeof(message)-1,&written,0))print8(message);
 }
 /* Commit redirected writes without running normal CRT exit callbacks. */
 for(int i=-11;i>=-12;--i){
  HANDLE h=f_GetStdHandle(i);
  if(h&&h!=UINT64_MAX&&f_GetFileType(h)==1)f_FlushFileBuffers(h);
 }
 if(flags&2){
  copy8(job8->message,"Abnormal program termination (SIGABRT).",sizeof(job8->message));
  print8("\nAbnormal program termination (SIGABRT).\n");
 }
 exit8(3);
}
/* Windows long stays 32 bits on AMD64. */
static int32_t MS crt_atol36(const char *text){
 int64_t value=f__atoi64(text);
 if(value>INT32_MAX){*f__errno()=34;return INT32_MAX;}
 if(value<INT32_MIN){*f__errno()=34;return INT32_MIN;}
 return (int32_t)value;
}
static NORETURN void MS crt_terminate36(void){f_abort();}
/* Keep throw calls distinct from language handlers reached by a hardware fault. */
#ifndef ENGINE_M14
static NORETURN void MS guard_throw146(void*object,const void*info){
 print8("Unsupported C++ throw: caller=");number8((uint64_t)(uintptr_t)__builtin_return_address(0));print8(" object=");number8((uint64_t)(uintptr_t)object);if(object&&!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)object,4,1,0,0)){uint32_t word;memcpy(&word,object,4);print8(" object-word=");number8(word);}print8(" throw-info=");number8((uint64_t)(uintptr_t)info);print8(" main=");number8(pe8_main());print8("\n");fail8("C++ throw propagation is not implemented in this Windows profile.");
}
#endif
#ifndef ENGINE_M14
static NORETURN void MS guard_frame146(w8_exception_record142*record,uint64_t frame,w8_context142*context,void*dispatcher){
 (void)frame;(void)dispatcher;print8("Unsupported C++ language handler:");
 if(record&&!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)record,sizeof(*record),1,0,0)){print8(" exception=");number8(record->code);print8(" address=");number8(record->address);}
 if(context&&!sys8(W8_SYS_ACCESS,(uint64_t)(uintptr_t)context,sizeof(*context),1,0,0)){print8(" instruction=");number8(context->rip);}
 print8(" main=");number8(pe8_main());print8("\n");fail8("C++ language-handler dispatch is not implemented in this Windows profile.");
}
#endif
#include <engine/winsignal36.h>
typedef struct {uint32_t owner;uintptr_t actions[3];} signal_state36;
static signal_state36 signals36[256];
static uintptr_t *thread_signals36(void){
 uint32_t id=tid142();
 signal_state36 *s=&signals36[id&255];
 if(s->owner!=id){memset(s,0,sizeof(*s));s->owner=id;}
 return s->actions;
}
/* Hardware signals are local to the faulting thread. Software signal
 * dispositions belong to the process and reset before callback entry. */
static uintptr_t software_signals36[4];
static uintptr_t *signal_action36(unsigned sig){
 unsigned slot=signal_slot36(sig);
 if(slot<3)return thread_signals36()+slot;
 switch(sig){
  case 2:return software_signals36;
  case 21:return software_signals36+1;
  case 15:return software_signals36+2;
  case 6:case 22:return software_signals36+3;
  default:return 0;
 }
}
static uintptr_t MS f_signal(unsigned sig,uintptr_t fn){
 uintptr_t *action=signal_action36(sig);
 if(!action||fn==UINTPTR_MAX){*f__errno()=22;last8(87);return UINTPTR_MAX;}
 return __atomic_exchange_n(action,fn,__ATOMIC_ACQ_REL);
}
static int MS f__XcptFilter(unsigned code,void *pointers){
 (void)pointers;
 unsigned subtype,sig=signal_class36(code,&subtype),slot=signal_slot36(sig);
 if(slot>=3)return 0;
 uintptr_t *actions=thread_signals36(),fn=actions[slot];
 if(!fn)return 0;
 if(fn!=1){
  actions[slot]=0;
  if(sig==8)((void(MS*)(unsigned,unsigned))fn)(sig,subtype);
  else ((void(MS*)(unsigned))fn)(sig);
 }
 return -1;
}
/* DLL startup filters only dispatch MS C++ exceptions. Hardware
 * faults must continue to the outer frame without consuming a signal
 * handler installed by the executable. Zero means continue search. */
static int MS crt_dll_filter36(unsigned code,void *pointers){
 if(code!=0xe06d7363u)return 0;
 return f__XcptFilter(code,pointers);
}
static int MS f___C_specific_handler(w8_exception_record142*r,uint64_t frame,w8_context142*c,void*d){return seh_c_specific142(r,frame,c,d);}
#ifdef ENGINE_M14
/* Use the CRT fatal-error route for an abstract virtual dispatch.
 * Legacy system msvcrt may instead raise STATUS_NOT_IMPLEMENTED. */
static NORETURN void MS f__purecall(void){f__amsg_exit(25);}
#else
GUARD8(f__purecall,"A pure virtual C++ call")
#endif
static void MS f_type_info_destructor(void *descriptor){
 /* The optional human-readable name belongs to the CRT heap. Metadata
  * with an empty cache may live in a read-only image section. */
 void **cache=(void**)descriptor+1;
 if(__atomic_load_n(cache,__ATOMIC_ACQUIRE)){
  void *name=__atomic_exchange_n(cache,(void*)0,__ATOMIC_ACQ_REL);
  if(name)f_free(name);
 }
}

#include "mapping146.inc"
#include "process142.inc"
#include "exception142.inc"
#ifdef ENGINE_M14
#include "volume36.inc"
#include "ordinal36.inc"
#include "file-info36.inc"
#include "nt-queries.inc"
#include "software-exception148.inc"
#include "init-once148.inc"
#include "shell-notify148.inc"
#endif
#include "heap-api144.inc"
#include "calendar1411.inc"
#ifdef ENGINE_M14
#include "geo36.inc"
#include "package36.inc"
#endif
#include "format-date36.inc"
#include "format-number36.inc"
#include "urlmon1411.inc"
static int MS f_EnumTimeFormatsW(int(MS *callback)(WCHAR*),unsigned locale,unsigned flags){
 static const WCHAR long_us[][12]={u"h:mm:ss tt",u"hh:mm:ss tt",u"H:mm:ss",u"HH:mm:ss"};
 static const WCHAR short_us[][12]={u"h:mm tt",u"hh:mm tt",u"H:mm",u"HH:mm"};
 static const WCHAR short_invariant[][12]={u"HH:mm",u"hh:mm tt",u"H:mm",u"h:mm tt"};
 if(!callback||sys8(W8_SYS_ACCESS,(uintptr_t)callback,1,5,0,0)){
  last8(87);return 0;
 }
 locale=locale_profile1411(locale);
 if(locale!=0x409&&locale!=0x7f){last8(87);return 0;}
 if(flags&~0x40000002u){last8(1004);return 0;}
 const WCHAR (*formats)[12]=flags&2?(locale==0x7f?short_invariant:short_us):long_us;
 unsigned count=locale==0x7f&&!(flags&2)?1:4;
 for(unsigned i=0;i<count;++i){
  WCHAR value[12];
  memcpy(value,formats[locale==0x7f&&!(flags&2)?3:i],sizeof(value));
  if(!callback(value))break;
 }
 return 1;
}
#include "global-memory146.inc"
#include "global-resize36.inc"
#include "resource-api144.inc"
#include "actctx-api1411.inc"
#ifdef ENGINE_M14
#include "classic-trace36.inc"
#endif
#include "etw1411.inc"
#include "threadpool-timer1411.inc"
#include "pool-wait36.inc"
#ifdef ENGINE_M14
#include "font-object148.inc"
#endif
#include "images144.inc"
#include "local-dispatch36.inc"
#include "ui144.inc"
#ifdef ENGINE_M14
#include "window-name36.h"
static int MS f_GetClassNameW(HANDLE window,WCHAR *out,int cap){
 if(!out||cap<=0){last8(87);return 0;}
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(window);
 if(!w){lock_leave142(&ui_lock144);last8(1400);return 0;}
 int n=copy_class_name36(w->description.class_name,out,cap);
 lock_leave142(&ui_lock144);return n;
}
static unsigned MS f_GetWindowThreadProcessId(HANDLE window,unsigned *pid){
 lock_enter142(&ui_lock144);
 ui_window_runtime144 *w=ui_window_lookup144(window);
 unsigned tid=w?w->thread:0;
 lock_leave142(&ui_lock144);
 if(!tid){last8(1400);return 0;}
 if(pid)*pid=f_GetCurrentProcessId();
 return tid;
}
#endif
#include "cls64.inc"
#include "window-api144.inc"
#include "keys145.inc"
#include "painting144.inc"
#ifdef ENGINE_M14
#include "message-wait148.inc"
#endif
#ifdef ENGINE_M14
#include "gdi-memory148.inc"
#include "font-api148.inc"
#include "drawtext148.inc"
#include "userformat36.inc"
#include "gdiplus-startup148.inc"
#include "gdiplus-bitmap148.inc"
#include "gdiplus-graphics148.inc"
#include "gdiplus-font148.inc"
#include "gdiplus-transform148.inc"
#include "gdiplus-format148.inc"
#include "gdiplus-brush148.inc"
#include "gdiplus-image148.inc"
#include "gdiplus-text148.inc"
#include "gdiplus-draw-text148.inc"
#endif
#include "image-draw145.inc"
#include "image-list145.inc"
#include "menus144.inc"
#include "menubar145.inc"
#include "menu-popup145.inc"
#include "accelerators144.inc"
#include "controls144.inc"
#include "dialog145.inc"
#include "route36.inc"
#include "task-dialog1413.inc"
#include "com144.inc"
#ifdef ENGINE_M14
#include "agile36.inc"
#endif
#include "shell-link148.inc"
#ifdef ENGINE_M14
#include "com-marshal1411.inc"
#include "com-broker1411.inc"
#include "winrt1411.inc"
#include "scm1411.inc"
#endif
#include "shell-file148.inc"
#include "security-api144.inc"
#include "crypto-context1411.inc"
#include "acl1411.inc"
#ifdef ENGINE_M14
#include "private-security36.inc"
#endif
static unsigned mapping_private_attributes1411(const void *pointer){
 typedef struct {unsigned length;const security_descriptor1411 *descriptor;int inherit;} attributes1411;
 attributes1411 attributes;
 if(sys8(W8_SYS_ACCESS,(uintptr_t)pointer,sizeof(attributes),1,0,0))return 998;
 memcpy(&attributes,pointer,sizeof(attributes));
 if(attributes.length!=sizeof(attributes))return 87;
 if(attributes.inherit)return 50;
 if(!attributes.descriptor)return 0;
 int present,defaulted;
 acl1411 *dacl=0;
 if(!f_GetSecurityDescriptorDacl(attributes.descriptor,&present,&dacl,&defaulted))
  return f_GetLastError();
 if(attributes.descriptor->control&0x10u)return 50;
 if(present&&dacl){
  unsigned offset=0,used;
  unsigned error=acl_scan1411(dacl,UINT32_MAX,&offset,&used);
  if(error)return error;
 }
 /* Only the creating handle can reach an unnamed, noninheritable section. */
 return 0;
}

static int MS f_SaferCloseLevel(HANDLE level){
  /* This provider does not issue SAFER policy level handles. */
  (void)level;
  last8(6);
  return 0;
}
#ifdef ENGINE_M14
#include "eventlog147.inc"
#else
static HANDLE MS f_RegisterEventSourceW(const WCHAR *server,const WCHAR *source){
 /* No Windows Event Log session is available. */
 (void)server;(void)source;
 last8(50);
 return 0;
}
static int MS f_DeregisterEventSource(HANDLE source){
 (void)source;
 last8(6);
 return 0;
}
static int MS f_ReportEventW(HANDLE source,uint16_t type,uint16_t category,
                             uint32_t event,const void *sid,uint16_t count,
                             uint32_t bytes,const WCHAR *const *strings,const void *data){
 (void)source;(void)type;(void)category;(void)event;(void)sid;
 (void)count;(void)bytes;(void)strings;(void)data;
 last8(6);
 return 0;
}
#endif
static int MS f_SaferCreateLevel(unsigned scope,unsigned level,unsigned flags,
                                 HANDLE *out,void *reserved){
 if(!out||sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){
  last8(87);return 0;
 }
 *out=0;
 if((scope!=1&&scope!=2)||flags!=1||reserved||
    (level!=0&&level!=0x1000&&level!=0x10000&&level!=0x20000&&level!=0x40000)){
  last8(87);return 0;
 }
 /* There is no Windows software restriction policy provider to open. */
 last8(50);
 return 0;
}
static int MS f_SaferComputeTokenFromLevel(HANDLE level,HANDLE input,HANDLE *out,
                                           unsigned flags,void *reserved){
 (void)level;(void)input;(void)flags;(void)reserved;
 if(out){
  if(sys8(W8_SYS_ACCESS,(uintptr_t)out,sizeof(*out),2,0,0)){last8(87);return 0;}
  *out=0;
 }
 last8(6);
 return 0;
}
static int MS f_SetTokenInformation(HANDLE token,unsigned kind,const void *data,
                                    unsigned bytes){
 /* Native authorization does not expose mutable Windows tokens. */
 (void)token;(void)kind;(void)data;(void)bytes;
 last8(50);
 return 0;
}
#include "shell-icons144.inc"
#include "shell-folders145.inc"
#include "change-notify145.inc"
#include "clipboard146.inc"
#include "picker146.inc"
#ifdef ENGINE_M14
/* CF_HDROP to native folders. The source retains control of materialization
 * until QueryContinueDrag accepts the drop. Never pass COM pointers to the OS. */
typedef struct {uint16_t format;void *device;unsigned aspect;int index;unsigned medium;} drop_format14;
typedef struct {unsigned type;HANDLE memory;void *owner;} drop_medium14;
_Static_assert(sizeof(drop_format14)==32&&sizeof(drop_medium14)==24,"Win64 OLE transfer structures");
static int drop_copy14(void *object,const char *folder){
 void **ops=*(void***)object;
 drop_format14 format={15,0,1,-1,1};
 drop_medium14 medium={0};
 int status=((int(MS*)(void*,drop_format14*,drop_medium14*))ops[3])(object,&format,&medium);
 if(status)return status<0?status:(int)0x80040064;
 status=(int)0x80040064;
 if(medium.type==1){
  size_t size=f_GlobalSize(medium.memory);
  const uint8_t *data=f_GlobalLock(medium.memory);
  if(data&&size>=24){
   uint32_t offset,wide;
   memcpy(&offset,data,4);memcpy(&wide,data+16,4);
   if(wide&&offset>=20&&!(offset&1)&&offset<=size-4){
    const WCHAR *source=(const WCHAR*)(data+offset);
    size_t units=(size-offset)/2,n=0,leaf=0;
    while(n<units&&n<512&&source[n]){
     if(source[n]=='\\'||source[n]=='/')leaf=n+1;
     ++n;
    }
    /* Reject multiple items before writing anything. This target offers
       single-file copy only. Never replace an existing destination. */
    if(n<512&&n>leaf&&n+1<units&&!source[n]&&!source[n+1]){
     char win[512];WCHAR target[512];winpath8(folder,win,sizeof(win));
     int prefix=utf8_to16(win,target,512);
     if(prefix>0&&(unsigned)prefix+n-leaf+2<=512){
      target[prefix]='\\';
      memcpy(target+prefix+1,source+leaf,(n-leaf+1)*sizeof(*target));
      if(f_CopyFileW(source,target,1))status=0;
      else{unsigned error=f_GetLastError();status=(int)(0x80070000u|(error?error&65535:31));}
     }
    }
   }
  }
  if(data)f_GlobalUnlock(medium.memory);
  if(!medium.owner)f_GlobalFree(medium.memory);
 }
 if(medium.owner){
  void **owner=*(void***)medium.owner;
  ((unsigned(MS*)(void*))owner[2])(medium.owner);
 }
 return status;
}
static int MS f_DoDragDrop(void *object,void *source,unsigned allowed,unsigned *effect){
 if(!effect||!object||!source)return (int)0x80070057;
 *effect=0;
 if(!(allowed&1))return 0x40101;
 void **ops=*(void***)source;
 int(MS *query)(void*,int,unsigned)=(int(MS*)(void*,int,unsigned))ops[3];
 int(MS *feedback)(void*,unsigned)=(int(MS*)(void*,unsigned))ops[4];
 HANDLE window=f_GetCapture();
 if(!window){window=f_GetFocus();if(!window)return 0x40101;f_SetCapture(window);}
 int result=0x40101;
 while(f_GetCapture()==window){
  ui_msg144 msg;
  int state=f_GetMessageW(&msg,0,0,0);
  if(state<=0){if(!state)f_PostQuitMessage((int)msg.wp);break;}
  if(msg.message==0x100&&msg.wp==27){query(source,1,1);break;}
  if(msg.message<0x200||msg.message>0x209){
   f_TranslateMessage(&msg);f_DispatchMessageW(&msg);continue;
  }
  char folder[256]={0};
  int valid=ui_call144(WUI_DROP_FOLDER14,window,folder,0)==0&&folder[0];
  unsigned keys=(unsigned)msg.wp&0x7f;
  int response=feedback(source,valid?1:0);
  if(response<0){result=response;break;}
  response=query(source,0,keys);
  if(response==0)continue;
  if(response==0x40100&&valid&&!(keys&3)){
   if(f_GetCapture()==window)f_ReleaseCapture();
   int error=drop_copy14(object,folder);
   if(error)result=error;
   else{*effect=1;result=0x40100;}
  }else if(response<0)result=response;
  break;
 }
 if(f_GetCapture()==window)f_ReleaseCapture();
 return result;
}

#endif
typedef struct {const char*name;void*address;unsigned provider;} api8;
#ifdef ENGINE_M14
#include "ansi-kernel36.inc"
#endif
#ifdef ENGINE_M14
#include "symbols36.inc"
#endif
#define API8(name,provider) {#name,(void*)(uintptr_t)&f_##name,provider}
/* Case-sensitive UTF-16 ordering. Locale-specific collation remains
 * outside this runtime's invariant string subset. */
#include "lstrings36.inc"
#ifdef ENGINE_M14
#include "profile36.inc"
#include "guidtext36.inc"
#include "rpcuuid36.inc"
#endif
static int MS f_lstrcmpW(const WCHAR *left,const WCHAR *right){
 if(!left||!right){last8(87);return left?1:right?-1:0;}
 while(*left&&*left==*right){++left;++right;}
 return win_compare36(*left,*right);
}
static const api8 api8_table[]={
 API8(CreateSolidBrush,8),API8(CreateBrushIndirect,8),API8(lstrcmpW,1),
 API8(lstrcpyA,1),API8(lstrcpynW,1),API8(lstrcmpiA,1),API8(lstrcmpiW,1),
#ifdef ENGINE_M14
 API8(DoDragDrop,9),
#endif
 API8(VerSetConditionMask,1),API8(CoCreateInstance,9),API8(CoGetClassObject,9),API8(CoRegisterClassObject,9),API8(CoRevokeClassObject,9),API8(CLSIDFromProgID,9),
 API8(VerifyVersionInfoW,1),
 API8(GetOpenFileNameW,7),API8(GetSaveFileNameW,7),API8(CommDlgExtendedError,7),
 API8(OpenClipboard,4),API8(CloseClipboard,4),API8(EmptyClipboard,4),API8(SetClipboardData,4),API8(GetClipboardData,4),API8(IsClipboardFormatAvailable,4),API8(CountClipboardFormats,4),API8(EnumClipboardFormats,4),API8(GetClipboardOwner,4),API8(GetOpenClipboardWindow,4),API8(GetClipboardSequenceNumber,4),
 API8(GlobalAlloc,1),API8(GlobalReAlloc,1),API8(GlobalFree,1),API8(GlobalLock,1),API8(GlobalUnlock,1),API8(GlobalSize,1),API8(GlobalFlags,1),API8(GlobalHandle,1),
 API8(ImageList_GetIconSize,6),API8(ImageList_SetIconSize,6),API8(ImageList_Remove,6),API8(ImageList_GetIcon,6),API8(ImageList_Add,6),API8(ImageList_SetBkColor,6),API8(ImageList_GetBkColor,6),API8(ImageList_BeginDrag,6),API8(ImageList_DragEnter,6),API8(ImageList_DragMove,6),API8(ImageList_DragShowNolock,6),API8(ImageList_EndDrag,6),API8(ImageList_GetImageInfo,6),
 API8(FindFirstChangeNotificationW,1),
 API8(GetKeyState,4),API8(GetKeyboardState,4),API8(MapVirtualKeyW,4),
 API8(DialogBoxParamW,4),API8(EndDialog,4),API8(IsDialogMessageW,4),API8(DefDlgProcW,4),API8(GetDlgCtrlID,4),API8(GetDlgItemTextW,4),API8(CheckDlgButton,4),API8(IsDlgButtonChecked,4),
 API8(CreateDialogParamW,4),API8(ExitWindowsEx,4),API8(MessageBoxW,4),API8(MessageBoxIndirectW,4),API8(lstrcpyW,1),
 API8(ImageList_Draw,6),API8(DrawIconEx,4),API8(DrawIcon,4),
 API8(RegisterClipboardFormatW,4),API8(GetClipboardFormatNameW,4),
 API8(LsaOpenPolicy,5),API8(LsaClose,5),API8(LsaAddAccountRights,5),API8(LookupAccountNameW,5),API8(GetUserNameW,5),
#ifdef ENGINE_M14
 API8(OpenSCManagerW,5),API8(OpenServiceW,5),API8(CreateServiceW,5),API8(CloseServiceHandle,5),
 API8(StartServiceW,5),API8(StartServiceCtrlDispatcherW,5),
 API8(QueryServiceStatus,5),API8(ControlService,5),API8(RegisterServiceCtrlHandlerW,5),API8(RegisterServiceCtrlHandlerExW,5),API8(SetServiceStatus,5),
 API8(WindowsCreateString,9),API8(WindowsGetStringRawBuffer,9),API8(WindowsDeleteString,9),
 API8(CoIncrementMTAUsage,9),API8(CoDecrementMTAUsage,9),API8(CoGetApartmentType,9),API8(RoGetAgileReference,9),
 API8(RoInitialize,9),API8(RoUninitialize,9),API8(RoGetActivationFactory,9),API8(RoActivateInstance,9),
#endif
#ifdef ENGINE_M14
 API8(IIDFromString,9),API8(StringFromGUID2,9),API8(CLSIDFromString,9),
#endif
 API8(CoInitializeEx,9),API8(CoInitialize,9),API8(CoUninitialize,9),API8(OleInitialize,9),API8(OleUninitialize,9),API8(RegisterDragDrop,9),API8(RevokeDragDrop,9),
 API8(EnumDisplaySettingsW,4),API8(SetRect,4),API8(UnionRect,4),API8(GetClientRect,4),API8(GetWindowRect,4),API8(ClientToScreen,4),API8(ScreenToClient,4),API8(MoveWindow,4),API8(GetDlgItem,4),API8(SendDlgItemMessageW,4),API8(SetDlgItemTextW,4),API8(SetDlgItemTextA,4),API8(IsWindowEnabled,4),API8(EnableWindow,4),API8(IsZoomed,4),API8(GetDialogBaseUnits,4),API8(MapDialogRect,4),API8(SystemParametersInfoW,4),API8(MonitorFromWindow,4),API8(GetMonitorInfoA,4),API8(GetCursorPos,4),API8(LoadCursorW,4),API8(SetCursor,4),
 API8(InitCommonControls,6),API8(InitCommonControlsEx,6),API8(TaskDialog,6),
#ifdef ENGINE_M14
 API8(InitializeSListHead,1),API8(InterlockedFlushSList,1),
 API8(InterlockedPushEntrySList,1),API8(InterlockedPopEntrySList,1),
 API8(GetFileVersionInfoSizeW,24),API8(GetFileVersionInfoW,24),API8(VerQueryValueW,24),
 API8(RegisterWindowMessageW,4),API8(RegisterWindowMessageA,4),API8(GlobalFindAtomW,1),API8(GlobalAddAtomW,1),API8(GlobalDeleteAtom,1),API8(GlobalGetAtomNameW,1),
 API8(CommandLineToArgvW,10),
 API8(GetLongPathNameW,1),API8(GetShortPathNameW,1),
 API8(WritePrivateProfileStringW,1),API8(GetPrivateProfileStringW,1),API8(GetPrivateProfileIntW,1),
 API8(GetFileAttributesExW,1),
 API8(GetUserDefaultUILanguage,1),API8(GetSystemDefaultUILanguage,1),
 API8(AllocateAndInitializeSid,5),API8(FreeSid,5),API8(IsValidSid,5),API8(GetLengthSid,5),API8(EqualSid,5),
 API8(CheckTokenMembership,5),API8(IsUserAnAdmin,10),
 API8(GetDesktopWindow,4),
 API8(GetSystemMetrics,4),API8(GetDeviceCaps,8),
 API8(CreateFontIndirectW,8),API8(CreateFontW,8),API8(GetStockObject,8),API8(GetObjectW,8),API8(SelectObject,8),API8(GetCurrentObject,8),API8(GetTextMetricsW,8),API8(GetTextFaceW,8),
 API8(MulDiv,1),
 API8(GetWindowLongW,4),
 API8(AdjustWindowRectEx,4),API8(AdjustWindowRect,4),
 API8(SetRectEmpty,4),API8(OffsetRect,4),
#ifdef ENGINE_M14
 API8(IntersectRect,4),API8(EnumDisplayMonitors,4),API8(SystemParametersInfoA,4),
 API8(EnumDisplayDevicesW,4),
 API8(CreateCompatibleDC,8),API8(DeleteDC,8),API8(CreateBitmap,8),API8(GetDIBits,8),
 API8(BitBlt,8),API8(ExcludeClipRect,8),API8(GetClipBox,8),
#endif
 API8(SetWindowPos,4),
 API8(MonitorFromRect,4),API8(MonitorFromPoint,4),API8(GetMonitorInfoW,4),API8(SetForegroundWindow,4),API8(GetForegroundWindow,4),API8(GetLastActivePopup,4),API8(MsgWaitForMultipleObjects,4),API8(WaitForInputIdle,4),API8(SetWindowsHookExW,4),API8(UnhookWindowsHookEx,4),API8(CallNextHookEx,4),API8(MapWindowPoints,4),API8(GetTickCount64,1),API8(RaiseException,1),API8(RtlUnwindEx,1),API8(CopyFileW,1),API8(CopyFileExW,1),API8(FormatMessageA,1),
 API8(GetWindowDC,4),API8(DrawTextExW,4),API8(wsprintfA,4),API8(wsprintfW,4),API8(CharNextA,4),API8(CharNextW,4),API8(CharPrevW,4),API8(DrawTextW,4),
 API8(SetWindowSubclass,6),API8(GetWindowSubclass,6),API8(RemoveWindowSubclass,6),API8(DefSubclassProc,6),
 API8(IsValidCodePage,1),API8(GetCPInfo,1),API8(IsDBCSLeadByte,1),API8(IsDBCSLeadByteEx,1),
 API8(GetSystemDirectoryW,1),API8(GetWindowsDirectoryW,1),
 API8(GetSystemWindowsDirectoryW,1),API8(GetSystemWindowsDirectoryA,1),
 API8(GetSystemDirectoryA,1),API8(GetWindowsDirectoryA,1),
 API8(LoadLibraryExA,1),API8(DisableThreadLibraryCalls,1),API8(QueryActCtxW,1),
 API8(CreateActCtxW,1),API8(ActivateActCtx,1),API8(DeactivateActCtx,1),API8(ReleaseActCtx,1),
 API8(FindFirstFileExA,1),API8(FindNextFileA,1),
#ifdef ENGINE_M14
 API8(RegisterTraceGuidsW,5),API8(RegisterTraceGuidsA,5),API8(UnregisterTraceGuids,5),
 API8(GetTraceLoggerHandle,5),API8(TraceEvent,5),
#endif
 API8(EventRegister,5),API8(EventUnregister,5),API8(EventSetInformation,5),API8(EventWrite,5),API8(EventWriteTransfer,5),
 API8(GetModuleHandleExW,1),API8(RtlPcToFileHeader,1),API8(RtlPcToFileHeader,30),
 API8(SetThreadGroupAffinity,1),API8(SetThreadIdealProcessor,1),API8(GetCurrentProcessorNumber,1),
 API8(GetNumaHighestNodeNumber,1),
 API8(AddDllDirectory,1),API8(RemoveDllDirectory,1),API8(SetDefaultDllDirectories,1),API8(SetDllDirectoryW,1),
 API8(PdhOpenQuery,38),API8(PdhOpenQueryW,38),API8(PdhOpenQueryA,38),
 API8(PdhCloseQuery,38),API8(PdhAddCounterW,38),API8(PdhAddEnglishCounterW,38),
 API8(PdhCollectQueryData,38),API8(PdhCollectQueryDataWithTime,38),
 API8(PdhGetFormattedCounterValue,38),API8(PdhGetFormattedCounterArrayW,38),
 API8(PdhValidatePathW,38),API8(PdhExpandWildCardPathW,38),API8(PdhGetCounterInfoW,38),
 API8(PdhGetRawCounterValue,38),API8(PdhGetRawCounterArrayW,38),
 API8(htons,37),API8(htonl,37),API8(ntohs,37),API8(ntohl,37),
 API8(inet_addr,37),API8(inet_ntoa,37),API8(gethostname,37),API8(gethostbyname,37),API8(gethostbyaddr,37),
 API8(getprotobyname,37),API8(getprotobynumber,37),API8(__WSAFDIsSet,37),
 API8(select,37),API8(shutdown,37),
 API8(WSAStartup,37),API8(WSACleanup,37),API8(WSAGetLastError,37),API8(WSASetLastError,37),
 API8(SetFileCompletionNotificationModes,1),API8(WSCEnumProtocols,37),API8(WSCGetProviderInfo,37),API8(WSCGetProviderPath,37),API8(WSASendMsg,37),
 API8(WSAEnumProtocolsW,37),API8(AcceptEx,39),API8(GetAcceptExSockaddrs,39),
 API8(GetAdaptersAddresses,41),API8(GetAddrInfoW,37),API8(FreeAddrInfoW,37),
 API8(EnumProcesses,40),{"K32EnumProcesses",(void*)(uintptr_t)&f_EnumProcesses,1},
 {"GetPerformanceInfo",(void*)(uintptr_t)&f_K32GetPerformanceInfo,40},
 {"QueryWorkingSet",(void*)(uintptr_t)&f_K32QueryWorkingSet,40},
 {"GetProcessMemoryInfo",(void*)(uintptr_t)&f_K32GetProcessMemoryInfo,40},
 API8(WSAIoctl,37),API8(ConnectEx,39),API8(getsockopt,37),API8(setsockopt,37),API8(WSARecv,37),API8(WSASend,37),API8(WSAGetOverlappedResult,37),
 API8(WSASocketW,37),API8(listen,37),API8(accept,37),API8(connect,37),
 API8(getpeername,37),API8(send,37),API8(recv,37),
 API8(socket,37),API8(closesocket,37),API8(bind,37),API8(getsockname,37),
 API8(sendto,37),API8(recvfrom,37),API8(ioctlsocket,37),
 {"GetNativeSystemInfo",(void*)(uintptr_t)&f_GetSystemInfo,1},
 API8(GetSystemTimes,1),API8(GetComputerNameExW,1),
 API8(CreateMutexA,1),API8(OpenEventA,1),API8(OpenFileMappingA,1),API8(WaitNamedPipeA,1),
 API8(GetComputerNameExA,1),API8(GetComputerNameW,1),API8(QueryFullProcessImageNameA,1),
 API8(RtlGetCurrentPeb,30),API8(RtlGetVersion,30),API8(ProcessPrng,36),
 API8(WerGetFlags,1),API8(WerSetFlags,1),API8(SetProcessPriorityBoost,1),API8(GetProcessPriorityBoost,1),
 API8(WerRegisterRuntimeExceptionModule,1),API8(WerUnregisterRuntimeExceptionModule,1),
 API8(GetLogicalProcessorInformation,1),
 API8(GetWriteWatch,1),API8(ResetWriteWatch,1),
 API8(VirtualLock,1),API8(VirtualUnlock,1),
 API8(RegisterWaitForSingleObject,1),API8(UnregisterWait,1),API8(UnregisterWaitEx,1),API8(SetWaitableTimerEx,1),
 API8(CreateThreadpoolWait,1),API8(SetThreadpoolWait,1),API8(WaitForThreadpoolWaitCallbacks,1),API8(CloseThreadpoolWait,1),API8(TrySubmitThreadpoolCallback,1),
 API8(CreateThreadpoolTimer,1),API8(SetThreadpoolTimer,1),API8(WaitForThreadpoolTimerCallbacks,1),API8(CloseThreadpoolTimer,1),
 API8(CreateMemoryResourceNotification,1),API8(QueryMemoryResourceNotification,1),
 API8(SwitchToThread,1),
 API8(EnumTimeFormatsW,1),
 API8(EnumCalendarInfoExW,1),API8(GetCalendarInfoW,1),API8(GetNLSVersionEx,1),
 API8(CallNtPowerInformation,42),API8(GetMaximumProcessorCount,1),
 API8(NtSetInformationFile,30),API8(NtQueryVolumeInformationFile,30),
 API8(NtQueryDirectoryFile,30),API8(NtQuerySystemInformation,30),API8(NtQueryInformationProcess,30),
 API8(IsValidLocale,1),API8(IsValidLocaleName,1),
 API8(LCIDToLocaleName,1),API8(LocaleNameToLCID,1),API8(GetLocaleInfoEx,1),API8(GetLocaleInfoW,1),API8(ResolveLocaleName,1),API8(GetUserDefaultLocaleName,1),API8(GetUserPreferredUILanguages,1),
 API8(GetThreadLocale,1),API8(SetThreadLocale,1),
 API8(FlushProcessWriteBuffers,1),API8(ProcessIdToSessionId,1),
 API8(GetOverlappedResult,1),API8(GetOverlappedResultEx,1),API8(ReOpenFile,1),API8(CancelIo,1),
 API8(SetThreadContext,1),API8(GetThreadContext,1),API8(GetEnabledXStateFeatures,1),
 API8(InitializeContext,1),API8(LocateXStateFeature,1),API8(SetXStateFeaturesMask,1),API8(GetXStateFeaturesMask,1),
 API8(CopyContext,1),
 API8(GetThreadPriority,1),API8(SetThreadPriority,1),
 API8(SignalObjectAndWait,1),
 API8(IsThreadAFiber,1),API8(GetThreadTimes,1),API8(QueryProcessCycleTime,1),API8(QueryThreadCycleTime,1),
 API8(Beep,1),API8(SetLocalTime,1),
 API8(HeapCompact,1),API8(HeapWalk,1),
 API8(GetNumberOfConsoleInputEvents,1),API8(PeekConsoleInputA,1),API8(ReadConsoleInputW,1),
 API8(RtlInitializeCriticalSection,30),API8(RtlEnterCriticalSection,30),
 API8(RtlLeaveCriticalSection,30),API8(RtlDeleteCriticalSection,30),API8(RtlUnwindEx,30),API8(RtlUnwind,30),
 API8(vDbgPrintExWithPrefix,30),
 API8(RtlVirtualUnwind,30),API8(RtlLookupFunctionEntry,30),API8(RtlVirtualUnwind,1),API8(RtlLookupFunctionEntry,1),
 API8(VerSetConditionMask,30),
 API8(CreateEventA,1),
 API8(RtlNtStatusToDosError,30),API8(NtSetEvent,30),API8(NtDeviceIoControlFile,30),API8(NtQueryInformationFile,30),
 API8(RtlInstallFunctionTableCallback,30),API8(RtlDeleteFunctionTable,30),
 API8(RtlCaptureContext,30),API8(RtlCaptureContext,1),
 API8(SymInitialize,14),API8(SymFromAddr,14),API8(SymCleanup,14),
 API8(RtlCaptureStackBackTrace,30),API8(RtlCaptureStackBackTrace,1),
 API8(RtlRestoreContext,30),API8(RtlRestoreContext,1),
 API8(MsgWaitForMultipleObjectsEx,4),
 API8(WaitForMultipleObjectsEx,1),API8(WaitForSingleObjectEx,1),API8(QueueUserAPC,1),API8(SleepEx,1),
 API8(GetProcessWindowStation,4),API8(GetUserObjectInformationW,4),
 API8(InSendMessage,4),
 API8(PathAddBackslashW,20),
 API8(PathRemoveBackslashW,20),API8(StrChrW,20),API8(StrCmpNW,20),API8(StrToIntW,20),
 API8(UrlUnescapeW,20),API8(StrCmpW,20),API8(StrStrW,20),API8(UrlCombineW,20),
 API8(PathIsURLW,20),API8(PathFindExtensionW,20),API8(PathRemoveExtensionW,20),
 API8(UrlGetPartW,20),
 API8(PathIsUNCW,20),API8(PathFindFileNameW,20),API8(PathCanonicalizeW,20),API8(PathCombineW,20),
 API8(CryptAcquireContextA,5),API8(CryptAcquireContextW,5),API8(CryptReleaseContext,5),
 API8(CryptGenRandom,5),API8(CryptSetProvParam,5),API8(CryptGetProvParam,5),
 API8(CryptEnumProvidersW,5),API8(CryptGenKey,5),
 API8(CryptImportKey,5),API8(CryptDestroyKey,5),API8(CryptEncrypt,5),API8(CryptDecrypt,5),
 API8(CryptGetDefaultProviderW,5),
 API8(CryptCreateHash,5),API8(CryptHashData,5),API8(CryptGetHashParam,5),
 API8(CryptVerifySignatureW,5),API8(CryptVerifySignatureA,5),
 API8(CryptDestroyHash,5),API8(CryptDeriveKey,5),
 API8(CryptSetHashParam,5),API8(CryptSignHashW,5),API8(CryptGetUserKey,5),
 API8(CryptExportKey,5),
 API8(RegQueryInfoKeyA,5),API8(RegQueryValueW,5),
 API8(DuplicateToken,5),
 API8(GetTokenInformation,5),API8(ImpersonateLoggedOnUser,5),
 API8(SetThreadToken,5),API8(RevertToSelf,5),API8(OpenThreadToken,5),
 API8(RegisterEventSourceW,5),API8(DeregisterEventSource,5),API8(ReportEventW,5),
 API8(CryptSetKeyParam,5),API8(CryptGetKeyParam,5),
 API8(DeleteAce,5),API8(GetAce,5),API8(InitializeAcl,5),API8(SaferCloseLevel,5),
 API8(SaferCreateLevel,5),API8(SaferComputeTokenFromLevel,5),
 API8(AddAccessAllowedAce,5),API8(CopySid,5),API8(GetSidSubAuthority,5),
 API8(AddAccessAllowedAceEx,5),
 API8(CreateWellKnownSid,5),API8(SetSecurityDescriptorOwner,5),API8(SetSecurityDescriptorGroup,5),
 API8(InitializeSecurityDescriptor,5),
#ifdef ENGINE_M14
 API8(CreatePrivateObjectSecurityEx,5),API8(DestroyPrivateObjectSecurity,5),
#endif
 API8(SetSecurityDescriptorDacl,5),
 API8(GetSecurityDescriptorDacl,5),API8(SetKernelObjectSecurity,5),
 API8(GetSidSubAuthorityCount,5),API8(GetSidIdentifierAuthority,5),
 API8(ConvertStringSidToSidW,5),API8(ConvertSidToStringSidW,5),API8(ConvertSidToStringSidA,5),API8(RegNotifyChangeKeyValue,5),API8(AllocateLocallyUniqueId,5),
 API8(SetTokenInformation,5),
 API8(PathIsRelativeW,20),API8(StrRChrW,20),
 API8(GetDiskFreeSpaceA,1),API8(GetDiskFreeSpaceExA,1),
#ifdef ENGINE_M14
 API8(GetCommState,1),API8(SetCommState,1),API8(GetCommTimeouts,1),API8(SetCommTimeouts,1),
 API8(AttachConsole,1),
#endif
 API8(GetConsoleTitleW,1),API8(SetConsoleTitleW,1),API8(FreeConsole,1),API8(AllocConsole,1),
#ifdef ENGINE_M14
 API8(IsProcessInJob,1),API8(QueryInformationJobObject,1),API8(IsWow64Process,1),API8(IsWow64Process2,1),
 API8(FindFirstFileExW,1),API8(OutputDebugStringW,1),API8(OutputDebugStringA,1),API8(AreFileApisANSI,1),
 API8(InitializeConditionVariable,1),API8(WakeConditionVariable,1),API8(WakeAllConditionVariable,1),
 API8(SleepConditionVariableCS,1),API8(SleepConditionVariableSRW,1),
 API8(GetActiveProcessorGroupCount,1),API8(GetCurrentProcessorNumberEx,1),
 API8(GetThreadIdealProcessorEx,1),API8(SetThreadIdealProcessorEx,1),API8(GetNumaProcessorNodeEx,1),
 API8(CoWaitForMultipleHandles,9),API8(CoRegisterInitializeSpy,9),API8(CoRevokeInitializeSpy,9),API8(CoCreateGuid,9),API8(CoGetObjectContext,9),API8(CoGetContextToken,9),API8(CoGetMarshalSizeMax,9),API8(CoMarshalInterface,9),API8(CoUnmarshalInterface,9),API8(CoReleaseMarshalData,9),API8(CoCreateFreeThreadedMarshaler,9),
 API8(RegisterApplicationRestart,1),API8(UnregisterApplicationRestart,1),API8(GetApplicationRestartSettings,1),
 API8(VirtualQueryEx,1),API8(VirtualProtectEx,1),API8(VirtualAllocExNuma,1),API8(K32GetPerformanceInfo,1),API8(K32QueryWorkingSet,1),API8(K32GetProcessMemoryInfo,1),
 API8(GetLogicalProcessorInformationEx,1),API8(GetThreadGroupAffinity,1),API8(GetProcessGroupAffinity,1),
 API8(RaiseFailFastException,1),API8(DebugBreak,1),API8(CreateSemaphoreExW,1),API8(CreateSemaphoreA,1),API8(CreateMutexExW,1),API8(CreateFileMappingA,1),API8(CancelIoEx,1),API8(CancelSynchronousIo,1),
 API8(RtlInstallFunctionTableCallback,1),API8(RtlDeleteFunctionTable,1),
 API8(RtlAddFunctionTable,1),API8(RtlAddFunctionTable,30),
 API8(FlsGetValue2,1),API8(GetTempPath2W,1),API8(GetSystemTimePreciseAsFileTime,1),
 API8(SystemTimeToFileTime,1),API8(GetLocalTime,1),API8(GetTimeZoneInformation,1),
 API8(SystemTimeToTzSpecificLocalTime,1),API8(TzSpecificLocalTimeToSystemTime,1),
 API8(GetLogicalDrives,1),API8(GetDriveTypeW,1),API8(FreeLibraryAndExitThread,1),
 API8(PeekNamedPipe,1),API8(SetNamedPipeHandleState,1),API8(TransactNamedPipe,1),
 API8(CreateIoCompletionPort,1),API8(PostQueuedCompletionStatus,1),API8(GetQueuedCompletionStatus,1),API8(GetQueuedCompletionStatusEx,1),
 API8(CreateWaitableTimerA,1),API8(CreateWaitableTimerExW,1),
 API8(FlushViewOfFile,1),
 API8(SearchPathW,1),
 API8(WaitNamedPipeW,1),API8(CreateNamedPipeW,1),API8(CreateNamedPipeA,1),API8(ConnectNamedPipe,1),API8(DisconnectNamedPipe,1),
#endif
 API8(PathAppendW,20),API8(UrlIsW,20),API8(UrlCanonicalizeW,20),API8(PathCreateFromUrlW,20),API8(UrlEscapeW,20),API8(CoInternetGetSession,22),API8(CoInternetCreateSecurityManager,22),API8(SHDeleteValueW,20),API8(SHSetValueW,20),API8(SHDeleteKeyW,20),API8(SHChangeNotify,10),API8(GetSystemTime,1),
 API8(QueryDosDeviceW,1),API8(GetVolumePathNameW,1),
 API8(GetVolumeInformationW,1),API8(GetCurrentApplicationUserModelId,1),API8(GetCurrentPackageFullName,1),API8(GetUserGeoID,1),API8(GetGeoInfoW,1),API8(GetSystemCpuSetInformation,1),API8(WTSGetActiveConsoleSessionId,1),
 API8(K32GetProcessImageFileNameW,1),API8(GetFinalPathNameByHandleW,1),
 API8(GetFileInformationByHandleEx,1),API8(SetFileInformationByHandle,1),
 API8(OpenThread,1),API8(TerminateThread,1),API8(GetProcessIdOfThread,1),API8(GetDynamicTimeZoneInformation,1),API8(GetTimeZoneInformationForYear,1),API8(GetNumberFormatEx,1),API8(GetCurrencyFormatEx,1),API8(GetDateFormatA,1),API8(GetDateFormatEx,1),API8(GetTimeFormatA,1),API8(GetTimeFormatEx,1),API8(CompareStringOrdinal,1),API8(RegSetKeyValueW,5),API8(RegDeleteKeyValueW,5),API8(RegDeleteTreeW,5),API8(GetNamedPipeServerProcessId,1),
 API8(HeapLock,1),API8(HeapUnlock,1),API8(HeapCreate,1),API8(HeapDestroy,1),API8(HeapReAlloc,1),API8(HeapValidate,1),API8(HeapSetInformation,1),API8(HeapQueryInformation,1),
 API8(SetErrorMode,1),API8(GetErrorMode,1),
 API8(SetThreadErrorMode,1),API8(GetThreadErrorMode,1),
#ifdef ENGINE_M14
 API8(SHBrowseForFolderW,10),API8(ShellExecuteExW,10),
#endif
 API8(SHGetKnownFolderPath,10),API8(SHGetFolderPathW,10),API8(SHFileOperationW,10),
 API8(CreateToolhelp32Snapshot,1),API8(Process32FirstW,1),API8(Process32NextW,1),
 API8(WTSEnumerateProcessesW,31),API8(WTSFreeMemory,31),
 API8(GdiplusStartup,16),API8(GdiplusShutdown,16),API8(GdipAlloc,16),API8(GdipFree,16),
 API8(GdipCreateBitmapFromScan0,16),API8(GdipDisposeImage,16),API8(GdipGetImageWidth,16),API8(GdipGetImageHeight,16),API8(GdipBitmapGetPixel,16),API8(GdipBitmapSetPixel,16),
 API8(GdipDrawImageI,16),
 API8(GdipFillRectangleI,16),API8(GdipSetCompositingMode,16),API8(GdipGetCompositingMode,16),
 API8(GdipCreateSolidFill,16),API8(GdipSetSolidFillColor,16),API8(GdipGetSolidFillColor,16),API8(GdipGetBrushType,16),API8(GdipCloneBrush,16),API8(GdipDeleteBrush,16),
 API8(GdipMeasureString,16),API8(GdipDrawString,16),
 API8(GdipRotateWorldTransform,16),API8(GdipTranslateWorldTransform,16),API8(GdipScaleWorldTransform,16),API8(GdipResetWorldTransform,16),API8(GdipGetWorldTransform,16),API8(GdipSetWorldTransform,16),API8(GdipMultiplyWorldTransform,16),API8(GdipCreateMatrix,16),API8(GdipCreateMatrix2,16),API8(GdipDeleteMatrix,16),API8(GdipGetMatrixElements,16),
 API8(GdipCreateStringFormat,16),API8(GdipCloneStringFormat,16),API8(GdipDeleteStringFormat,16),API8(GdipStringFormatGetGenericDefault,16),API8(GdipStringFormatGetGenericTypographic,16),
 API8(GdipSetStringFormatFlags,16),API8(GdipGetStringFormatFlags,16),API8(GdipSetStringFormatAlign,16),API8(GdipGetStringFormatAlign,16),API8(GdipSetStringFormatLineAlign,16),API8(GdipGetStringFormatLineAlign,16),API8(GdipSetStringFormatTrimming,16),API8(GdipGetStringFormatTrimming,16),API8(GdipSetStringFormatMeasurableCharacterRanges,16),API8(GdipGetStringFormatMeasurableCharacterRangeCount,16),
 API8(GdipCreateFontFamilyFromName,16),API8(GdipGetGenericFontFamilySansSerif,16),API8(GdipDeleteFontFamily,16),API8(GdipGetFamilyName,16),
 API8(GdipCreateFont,16),API8(GdipCreateFontFromDC,16),API8(GdipCreateFontFromLogfontW,16),API8(GdipCreateFontFromLogfontA,16),API8(GdipDeleteFont,16),API8(GdipGetFamily,16),API8(GdipGetFontUnit,16),API8(GdipGetFontStyle,16),API8(GdipGetFontSize,16),API8(GdipGetFontHeight,16),API8(GdipGetLogFontW,16),
 API8(GdipCreateBitmapFromGraphics,16),API8(GdipGetImagePixelFormat,16),
 API8(GdipCreateFromHDC,16),API8(GdipGetDpiX,16),API8(GdipGetDpiY,16),
 API8(GdipGetImageGraphicsContext,16),API8(GdipDeleteGraphics,16),API8(GdipGraphicsClear,16),
 API8(GdipSetCompositingQuality,16),API8(GdipGetCompositingQuality,16),API8(GdipSetSmoothingMode,16),API8(GdipGetSmoothingMode,16),API8(GdipSetTextRenderingHint,16),API8(GdipGetTextRenderingHint,16),API8(GdipSetPageUnit,16),API8(GdipGetPageUnit,16),
 API8(InitializeSRWLock,1),API8(AcquireSRWLockExclusive,1),API8(AcquireSRWLockShared,1),API8(ReleaseSRWLockExclusive,1),API8(ReleaseSRWLockShared,1),API8(TryAcquireSRWLockExclusive,1),API8(TryAcquireSRWLockShared,1),
 API8(FlsAlloc,1),API8(FlsFree,1),API8(FlsGetValue,1),API8(FlsSetValue,1),
#endif
 API8(EncodePointer,1),API8(DecodePointer,1),API8(GetProcessHeap,1),API8(HeapAlloc,1),API8(HeapFree,1),API8(HeapSize,1),API8(LocalAlloc,1),API8(lstrlenW,1),API8(lstrlenA,1),API8(lstrcatW,1),API8(GetUserDefaultLangID,1),API8(GetSystemDefaultLangID,1),API8(GetSystemDefaultLCID,1),API8(GetUserDefaultLCID,1),API8(wcslen,2),API8(srand,2),API8(rand,2),API8(CoTaskMemAlloc,9),API8(CoTaskMemFree,9),API8(CoTaskMemRealloc,9),
 API8(LoadIconW,4),API8(LoadBitmapW,4),API8(LoadImageW,4),API8(DestroyIcon,4),API8(DeleteObject,8),API8(ImageList_Create,6),API8(ImageList_Destroy,6),API8(ImageList_GetImageCount,6),API8(ImageList_ReplaceIcon,6),API8(ImageList_AddMasked,6),
 API8(FindResourceW,1),API8(FindResourceExW,1),API8(LoadResource,1),API8(LockResource,1),API8(SizeofResource,1),API8(FreeResource,1),API8(LoadStringW,4),
 API8(GetClassLongPtrW,4),API8(SetClassLongPtrW,4),API8(GetClassLongW,4),API8(SetClassLongW,4),
#ifdef ENGINE_M14
 API8(GetClassNameW,4),API8(GetWindowThreadProcessId,4),
#endif
 API8(RegisterClassW,4),API8(GetClassInfoW,4),API8(RegisterClassExW,4),API8(GetClassInfoExW,4),API8(UnregisterClassW,4),API8(CallWindowProcW,4),API8(SendMessageW,4),API8(SendMessageTimeoutW,4),API8(FindWindowExW,4),API8(CreateWindowExW,4),API8(DestroyWindow,4),API8(PostMessageW,4),API8(PostQuitMessage,4),API8(GetMessagePos,4),API8(PeekMessageW,4),API8(GetMessageW,4),API8(DispatchMessageW,4),API8(TranslateMessage,4),API8(DefWindowProcW,4),API8(SetWindowTextW,4),API8(GetWindowTextW,4),API8(GetWindowTextLengthW,4),API8(GetWindowLongPtrW,4),API8(SetWindowLongPtrW,4),API8(ShowWindow,4),API8(GetParent,4),API8(IsWindow,4),API8(IsWindowVisible,4),
 API8(AddVectoredExceptionHandler,1),API8(AddVectoredContinueHandler,1),API8(RemoveVectoredExceptionHandler,1),API8(RemoveVectoredContinueHandler,1),API8(SetUnhandledExceptionFilter,1),API8(UnhandledExceptionFilter,1),
 API8(exit,2),API8(_exit,2),API8(_cexit,2),API8(_c_exit,2),API8(_onexit,2),API8(__dllonexit,2),API8(_initterm,2),API8(_initterm_e,2),API8(__set_app_type,2),API8(__setusermatherr,2),API8(__getmainargs,2),API8(__p___initenv,2),
 API8(clock,2),API8(time,2),{"_time64",(void*)(uintptr_t)&f_time,2},
 API8(EventActivityIdControl,5),
 API8(_errno,2),API8(memcpy_s,2),API8(memmove_s,2),API8(strcpy_s,2),API8(strncpy_s,2),API8(strcat_s,2),API8(_splitpath_s,2),
 API8(tolower,2),API8(islower,2),API8(isalpha,2),API8(isupper,2),API8(isalnum,2),API8(isxdigit,2),
 API8(_strlwr,2),API8(_strupr,2),API8(strcspn,2),API8(strcoll,2),API8(_stricmp,2),API8(_strnicoll,2),API8(_strncoll,2),API8(_itoa_s,2),API8(_ultoa,2),
 API8(_atoi64,2),API8(qsort,2),API8(_finite,2),API8(sqrtf,2),API8(sqrt,2),
#ifdef ENGINE_M14
 API8(acosf,2),API8(atan2f,2),API8(cosf,2),API8(sinf,2),
 API8(_getmbcp,2),API8(_setmbcp,2),API8(_ismbblead,2),API8(iswdigit,2),
 API8(_callnewh,2),API8(_amsg_exit,2),API8(_set_error_mode,2),API8(_controlfp,2),
 API8(_vsnwprintf,2),API8(fopen,2),API8(fclose,2),API8(fgets,2),API8(_fileno,2),API8(_setmode,2),
 API8(InitOnceInitialize,1),API8(InitOnceBeginInitialize,1),API8(InitOnceComplete,1),API8(InitOnceExecuteOnce,1),
 {"?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z",(void*)(uintptr_t)&f__set_new_handler,2},
 {"?_query_new_handler@@YAP6AH_K@ZXZ",(void*)(uintptr_t)&f__query_new_handler,2},
#endif
 API8(_lock,2),API8(_unlock,2),API8(GetVersionExA,1),
 API8(malloc,2),API8(calloc,2),API8(free,2),API8(realloc,2),API8(memcpy,2),API8(memmove,2),API8(memset,2),API8(memcmp,2),API8(strlen,2),API8(strcmp,2),API8(strncmp,2),API8(wcscmp,2),API8(strchr,2),API8(strrchr,2),API8(strstr,2),API8(wcsstr,2),
 API8(strcpy,2),API8(strncpy,2),API8(strcat,2),API8(wcscpy,2),API8(wcsncpy,2),API8(wcscat,2),
 API8(__iob_func,2),API8(fputc,2),API8(fputs,2),API8(fflush,2),API8(fgetc,2),API8(_isatty,2),API8(_get_osfhandle,2),API8(_beginthreadex,2),API8(_endthreadex,2),
 {"_acmdln",&command_pointer144,2},{"_wcmdln",&command_wide36,2},{"_iob",iob8,2},{"__initenv",&initenv8,2},{"_fmode",&fmode8,2},{"_commode",&commode8,2},
#ifdef ENGINE_M14
 API8(_CxxThrowException,2),API8(__CxxFrameHandler3,2),
#else
 {"_CxxThrowException",guard_throw146,2},
#endif
#ifdef ENGINE_M14
 API8(QueryInterruptTime,1),API8(QueryUnbiasedInterruptTime,1),API8(QueryUnbiasedInterruptTimePrecise,1),
 API8(K32EnumProcessModules,1),
 {"__CxxFrameHandler",f___CxxFrameHandler3,2},
#else
 {"__CxxFrameHandler",guard_frame146,2},
#endif
 {"?terminate@@YAXXZ",crt_terminate36,2},API8(abort,2),{"__C_specific_handler",f___C_specific_handler,2},API8(_XcptFilter,2),API8(signal,2),API8(_purecall,2),{"??1type_info@@UEAA@XZ",f_type_info_destructor,2},
 API8(GetEnvironmentVariableW,1),API8(GetEnvironmentVariableA,1),API8(SetEnvironmentVariableW,1),API8(SetEnvironmentVariableA,1),API8(GetEnvironmentStringsW,1),API8(GetEnvironmentStringsA,1),API8(FreeEnvironmentStringsW,1),API8(FreeEnvironmentStringsA,1),API8(ExpandEnvironmentStringsW,1),API8(ExpandEnvironmentStringsA,1),API8(OpenProcess,1),API8(ReadProcessMemory,1),API8(FlushInstructionCache,1),API8(QueryFullProcessImageNameW,1),API8(CreateProcessW,1),API8(CreateProcessA,1),API8(GetExitCodeProcess,1),API8(GetProcessId,1),API8(TerminateProcess,1),API8(GetStartupInfoW,1),API8(GetStartupInfoA,1),API8(ExitProcess,1),API8(GetCommandLineW,1),API8(GetCommandLineA,1),API8(GetLastError,1),API8(SetLastError,1),API8(GetCurrentProcessId,1),API8(GetCurrentThreadId,1),API8(GetCurrentProcess,1),API8(GetCurrentThread,1),API8(GetStdHandle,1),API8(GetTickCount,1),API8(QueryPerformanceCounter,1),API8(QueryPerformanceFrequency,1),API8(GetSystemTimeAsFileTime,1),API8(GetVersion,1),API8(GetVersionExW,1),API8(GetSystemInfo,1),API8(GetProcessAffinityMask,1),API8(SetProcessAffinityMask,1),API8(SetThreadAffinityMask,1),API8(GlobalMemoryStatusEx,1),API8(GetLargePageMinimum,1),API8(VirtualAlloc,1),API8(VirtualFree,1),API8(VirtualProtect,1),API8(VirtualQuery,1),API8(TlsAlloc,1),API8(TlsFree,1),API8(TlsGetValue,1),API8(TlsSetValue,1),API8(IsProcessorFeaturePresent,1),
 API8(CreateFileW,1),API8(CreateFileA,1),API8(ReadFile,1),API8(WriteFile,1),API8(SetFilePointer,1),API8(SetFilePointerEx,1),API8(GetFileSize,1),API8(GetFileSizeEx,1),API8(SetEndOfFile,1),API8(FlushFileBuffers,1),API8(LockFileEx,1),API8(UnlockFileEx,1),API8(LockFile,1),API8(UnlockFile,1),API8(GetFileInformationByHandle,1),API8(GetFileTime,1),API8(SetFileTime,1),API8(GetFileAttributesW,1),API8(GetFileAttributesA,1),API8(SetFileAttributesW,1),API8(SetFileAttributesA,1),API8(CreateDirectoryA,1),API8(RemoveDirectoryA,1),API8(DeleteFileA,1),API8(MoveFileA,1),API8(ReplaceFileA,1),API8(ReplaceFileW,1),API8(MoveFileExA,1),
 API8(CreateDirectoryW,1),API8(DeleteFileW,1),API8(RemoveDirectoryW,1),API8(MoveFileW,1),API8(MoveFileExW,1),API8(MoveFileWithProgressW,1),API8(CreateHardLinkW,1),API8(GetFullPathNameW,1),API8(GetFullPathNameA,1),API8(GetCurrentDirectoryW,1),API8(GetCurrentDirectoryA,1),API8(SetCurrentDirectoryW,1),API8(SetCurrentDirectoryA,1),API8(GetTempPathW,1),API8(GetTempPathA,1),API8(GetTempFileNameW,1),API8(GetTempFileNameA,1),API8(GetDiskFreeSpaceExW,1),API8(GetDiskFreeSpaceW,1),API8(GetLogicalDriveStringsW,1),API8(FindFirstFileW,1),API8(FindFirstFileA,1),API8(FindNextFileW,1),API8(FindClose,1),API8(FindFirstStreamW,1),API8(FindNextStreamW,1),API8(DeviceIoControl,1),
#ifdef ENGINE_M14
 API8(CreatePipe,1),API8(DuplicateHandle,1),API8(GetHandleInformation,1),API8(SetHandleInformation,1),API8(SetStdHandle,1),API8(GetFileType,1),API8(SetPriorityClass,1),API8(GetPriorityClass,1),
#endif
 API8(InitializeCriticalSection,1),API8(InitializeCriticalSectionAndSpinCount,1),API8(InitializeCriticalSectionEx,1),API8(EnterCriticalSection,1),API8(TryEnterCriticalSection,1),API8(LeaveCriticalSection,1),API8(DeleteCriticalSection,1),API8(CreateWaitableTimerW,1),API8(SetWaitableTimer,1),API8(CancelWaitableTimer,1),API8(CreateEventW,1),API8(CreateMutexW,1),API8(OpenMutexW,1),API8(ReleaseMutex,1),API8(CreateSemaphoreW,1),API8(SetEvent,1),API8(ResetEvent,1),API8(ReleaseSemaphore,1),API8(OpenEventW,1),API8(OpenSemaphoreW,1),API8(OpenWaitableTimerW,1),API8(WaitForSingleObject,1),API8(WaitForMultipleObjects,1),API8(CloseHandle,1),API8(CreateThread,1),API8(ExitThread,1),API8(GetExitCodeThread,1),API8(GetThreadId,1),API8(SuspendThread,1),API8(ResumeThread,1),API8(SetThreadStackGuarantee,1),
 API8(InterlockedExchange,1),API8(InterlockedCompareExchange,1),API8(InterlockedExchangeAdd,1),API8(InterlockedIncrement,1),API8(InterlockedDecrement,1),
 API8(Sleep,1),API8(GetProcessTimes,1),API8(GetConsoleCP,1),API8(GetConsoleOutputCP,1),API8(WriteConsoleW,1),API8(ReadConsoleW,1),API8(GetConsoleMode,1),API8(SetConsoleMode,1),API8(GetConsoleScreenBufferInfo,1),API8(SetConsoleTextAttribute,1),API8(SetConsoleCtrlHandler,1),API8(GenerateConsoleCtrlEvent,1),API8(SetFileApisToOEM,1),API8(SetFileApisToANSI,1),API8(GetOEMCP,1),API8(GetACP,1),API8(MultiByteToWideChar,1),API8(WideCharToMultiByte,1),API8(FormatMessageW,1),API8(LocalFree,1),API8(FileTimeToSystemTime,1),API8(FileTimeToDosDateTime,1),API8(DosDateTimeToFileTime,1),API8(FileTimeToLocalFileTime,1),API8(LocalFileTimeToFileTime,1),API8(CompareFileTime,1),API8(GetModuleHandleA,1),API8(GetModuleHandleW,1),API8(GetProcAddress,1),API8(LoadLibraryExW,1),API8(LoadLibraryW,1),API8(LoadLibraryA,1),API8(FreeLibrary,1),API8(GetModuleFileNameW,1),API8(GetModuleFileNameA,1),API8(IsDebuggerPresent,1),
 API8(CreateFileMappingW,1),API8(OpenFileMappingW,1),API8(MapViewOfFile,1),API8(MapViewOfFileEx,1),API8(UnmapViewOfFile,1),
 API8(CreateMenu,4),API8(CreatePopupMenu,4),API8(TrackPopupMenu,4),API8(GetSystemMenu,4),API8(IsMenu,4),API8(InsertMenuItemW,4),API8(SetMenuItemInfoW,4),API8(GetMenuItemInfoW,4),API8(GetMenuItemCount,4),API8(GetSubMenu,4),API8(GetMenuItemID,4),API8(DestroyMenu,4),API8(RemoveMenu,4),API8(AppendMenuW,4),API8(EnableMenuItem,4),API8(CheckMenuItem,4),API8(GetMenu,4),API8(SetMenu,4),API8(DrawMenuBar,4),API8(LoadMenuW,4),
 API8(LoadAcceleratorsW,4),API8(CreateAcceleratorTableW,4),API8(CopyAcceleratorTableW,4),API8(DestroyAcceleratorTable,4),API8(TranslateAcceleratorW,4),API8(GetWindowPlacement,4),API8(SetWindowPlacement,4),API8(GetFocus,4),API8(SetFocus,4),API8(GetCapture,4),API8(SetCapture,4),API8(ReleaseCapture,4),API8(SetTimer,4),API8(KillTimer,4),API8(CreateStatusWindowW,6),API8(SetParent,4),API8(CreateToolbarEx,6),API8(SHGetSpecialFolderLocation,10),API8(SHGetPathFromIDListW,10),API8(SHGetFileInfoW,10),API8(SHGetSpecialFolderPathW,10),
 API8(GetDC,4),API8(ReleaseDC,4),API8(InvalidateRect,4),API8(ValidateRect,4),API8(GetUpdateRect,4),API8(UpdateWindow,4),API8(BeginPaint,4),API8(EndPaint,4),API8(GetSysColor,4),API8(GetSysColorBrush,4),API8(FillRect,4),API8(SetTextColor,8),API8(SetBkColor,8),API8(SetBkMode,8),API8(GetTextExtentPoint32W,8),API8(TextOutW,8),
 API8(CharUpperW,4),API8(CharPrevExA,4),API8(LookupPrivilegeValueW,5),API8(OpenProcessToken,5),API8(AdjustTokenPrivileges,5),API8(GetFileSecurityW,5),API8(SetFileSecurityW,5),API8(SystemFunction036,5),API8(RegOpenKeyExW,5),API8(RegOpenKeyExA,5),API8(RegGetValueW,5),API8(RegQueryValueExW,5),API8(RegQueryValueExA,5),API8(RegCloseKey,5),API8(RegCreateKeyExW,5),API8(RegSetValueExW,5),API8(RegDeleteValueW,5),
#ifdef ENGINE_M14
 API8(RegCreateKeyTransactedW,5),
 API8(RegRenameKey,5),
#endif
 API8(RegDeleteKeyW,5),API8(RegEnumValueW,5),API8(RegEnumKeyW,5),API8(RegEnumKeyExW,5),API8(RegQueryInfoKeyW,5),API8(RegFlushKey,5)
};
#undef API8
#include "guarded-ui144.inc"
#include "target-guards145.inc"
#ifdef ENGINE_M14
#include "api-set1411.inc"
static char **narrow_argv36;
static int narrow_argc36;
static int MS crt_argv_init36(int mode){
 if(mode!=0&&mode!=1){*f__errno()=22;return 22;}
 narrow_argv36=mode?argv8:0;
 narrow_argc36=mode?(int)argc8:0;
 return 0;
}
static int *MS crt_argc_addr36(void){return &narrow_argc36;}
static char ***MS crt_argv_addr36(void){return &narrow_argv36;}
static int MS crt_env_init36(void){
 char **block=environment_crt143();
 if(!block){*f__errno()=12;return 12;}
 initenv8=block;if(!env8)env8=block;
 return 0;
}
static char **MS crt_initial_env36(void){return initenv8;}
static char ***MS crt_env_addr36(void){return &env8;}
#include "crt-wide36.inc"
#include "crt-env36.inc"
#include "crt-output36.inc"
#include "crt-format36.inc"
#include "crt-locale36.inc"
#include "crt-zone36.inc"
#include "crt-calendar36.inc"
#include "crt-utils36.inc"
#include "crt-statclock36.inc"
#include "crt-runtime36.inc"
#include "crt-int36.inc"
#include "crt-float36.inc"
#include "crt-scan36.inc"
#include "crt-math36.inc"
#endif
#ifdef ENGINE_M14
#include "print1413.inc"
#include <engine/ui/gpu1413.h>
#include <engine/windows/whp1413.h>
#include <engine/windows/raw_input1413.h>

static int MS f_RegisterRawInputDevices(const raw1413_registration *devices,unsigned count,unsigned size){
 int64_t result=(int64_t)sys8(W8_SYS_RAWINPUT1413,W8_RAW_REGISTER1413,(uintptr_t)devices,size,count,0);
 if(result<0){last8((unsigned)-result);return 0;}
 return 1;
}
static unsigned MS f_GetRawInputData(HANDLE packet,unsigned command,void *data,unsigned *bytes,unsigned header){
 if(header!=sizeof(raw1413_header)){last8(87);return UINT32_MAX;}
 int64_t result=(int64_t)sys8(W8_SYS_RAWINPUT1413,W8_RAW_DATA1413,(uintptr_t)data,(uintptr_t)bytes,packet,command);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return (unsigned)result;
}
static unsigned MS f_GetRawInputDeviceList(raw1413_device *devices,unsigned *count,unsigned size){
 int64_t result=(int64_t)sys8(W8_SYS_RAWINPUT1413,W8_RAW_LIST1413,(uintptr_t)devices,(uintptr_t)count,0,size);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return (unsigned)result;
}
static unsigned MS f_GetRawInputDeviceInfo(HANDLE device,unsigned command,void *data,unsigned *bytes){
 int64_t result=(int64_t)sys8(W8_SYS_RAWINPUT1413,W8_RAW_INFO1413,(uintptr_t)data,(uintptr_t)bytes,device,command);
 if(result<0){last8((unsigned)-result);return UINT32_MAX;}
 return (unsigned)result;
}

static int32_t MS f_WHvCreatePartition(HANDLE *partition){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_CREATE1413,0,0,(uintptr_t)partition,0);
}
static int32_t MS f_WHvSetPartitionProperty(HANDLE partition,unsigned code,const void *value,unsigned bytes){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_SET_PROPERTY1413,partition,code,(uintptr_t)value,bytes);
}
static int32_t MS f_WHvSetupPartition(HANDLE partition){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_SETUP1413,partition,0,0,0);
}
static int32_t MS f_WHvDeletePartition(HANDLE partition){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_DELETE1413,partition,0,0,0);
}
static int32_t MS f_WHvCreateVirtualProcessor(HANDLE partition,unsigned index,unsigned flags){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_CREATE_VP1413,partition,index,flags,0);
}
static int32_t MS f_WHvDeleteVirtualProcessor(HANDLE partition,unsigned index){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_DELETE_VP1413,partition,index,0,0);
}
static int32_t MS f_WHvGetVirtualProcessorRegisters(HANDLE partition,unsigned index,
 const uint32_t *names,unsigned count,whp1413_register_value *values){
 whp1413_register_io io={(uintptr_t)names,(uintptr_t)values};
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_GET_REGS1413,partition,index,(uintptr_t)&io,count);
}
static int32_t MS f_WHvSetVirtualProcessorRegisters(HANDLE partition,unsigned index,
 const uint32_t *names,unsigned count,const whp1413_register_value *values){
 whp1413_register_io io={(uintptr_t)names,(uintptr_t)values};
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_SET_REGS1413,partition,index,(uintptr_t)&io,count);
}
static int32_t MS f_WHvMapGpaRange(HANDLE partition,void *source,uint64_t guest,
 uint64_t bytes,unsigned flags){
 whp1413_gpa_map mapping={(uintptr_t)source,flags};
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_MAP_GPA1413,partition,guest,(uintptr_t)&mapping,bytes);
}
static int32_t MS f_WHvUnmapGpaRange(HANDLE partition,uint64_t guest,uint64_t bytes){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_UNMAP_GPA1413,partition,guest,0,bytes);
}
static int32_t MS f_WHvRunVirtualProcessor(HANDLE partition,unsigned index,void *context,unsigned bytes){
 for(;;){
  int32_t status=(int32_t)sys8(W8_SYS_WHP1413,W8_WHP_RUN_VP1413,partition,index,(uintptr_t)context,bytes);
  if(status!=WHP1413_CONTINUE)return status;
  f_Sleep(0);
 }
}
static int32_t MS f_WHvCancelRunVirtualProcessor(HANDLE partition,unsigned index,unsigned flags){
 return (int32_t)sys8(W8_SYS_WHP1413,W8_WHP_CANCEL_VP1413,partition,index,flags,0);
}
static int32_t driver_control_buffers1413(const char *native,HANDLE handle,unsigned code,
 const void *input,uint32_t input_length,void *output,uint32_t output_length,uint32_t *written,const void *overlapped){
 unsigned method=code&3u;
 if(method==3)return (int32_t)0xc000000du;
 if(input_length>65536||output_length>65536||
    sys8(W8_SYS_ACCESS,(uintptr_t)written,sizeof(*written),2,0,0)||
    (input_length&&sys8(W8_SYS_ACCESS,(uintptr_t)input,input_length,1,0,0))||
    (output_length&&sys8(W8_SYS_ACCESS,(uintptr_t)output,output_length,method==1?1:2,0,0)))
  return (int32_t)0xc000000du;
 uint32_t capacity=method||input_length>output_length?input_length:output_length;
 void *buffer=capacity?calloc8(1,capacity):0;
 if(capacity&&!buffer)return (int32_t)0xc000009au;
 void *transfer=buffer;
 if(method){
  transfer=output_length?calloc8(1,output_length):0;
  if(output_length&&!transfer){
   if(buffer)free8(buffer);
   return (int32_t)0xc000009au;
  }
  if(method==1&&output_length)memcpy(transfer,output,output_length);
 }
 if(input_length)memcpy(buffer,input,input_length);
 uint32_t completed=0;
 int32_t status=native?pe8_driver_control1413(native,code,buffer,transfer,input_length,output_length,&completed):
                       pe8_usb_control1413(handle,code,buffer,transfer,input_length,output_length,&completed,overlapped);
 if(completed&&method!=1)memcpy(output,transfer,completed);
 if(method&&transfer)free8(transfer);
 *written=completed;
 if(buffer)free8(buffer);
 return status;
}
static int32_t MS f_EngacerDriverControlExW(const WCHAR *path,unsigned code,
 const void *input,uint32_t input_length,void *output,uint32_t output_length,uint32_t *written){
 char native[256];
 if(!nativepath8(path,native))return (int32_t)0xc000000du;
 return driver_control_buffers1413(native,0,code,input,input_length,output,output_length,written,0);
}
static int MS f_EngacerPublishUsbDriverW(const WCHAR *driver,WCHAR *name,unsigned capacity){
 char native[256];
 if(capacity>256||!nativepath8(driver,native)){last8(87);return 0;}
 if(!name||sys8(W8_SYS_ACCESS,(uintptr_t)name,capacity*sizeof(*name),2,0,0)){
  last8(998);return 0;
 }
 unsigned error=pe8_usb_publish1413(native,name,capacity);
 last8(error);
 return !error;
}
static int32_t MS f_EngacerDriverControlW(const WCHAR *path,unsigned code,uint32_t *value){
 if(sys8(W8_SYS_ACCESS,(uintptr_t)value,sizeof(*value),3,0,0))return (int32_t)0xc000000du;
 uint32_t result,written;
 int32_t status=f_EngacerDriverControlExW(path,code,value,sizeof(*value),&result,sizeof(result),&written);
 if(status>=0&&written==sizeof(result))*value=result;
 return status;
}
static int64_t gpu_api1413(unsigned operation,HANDLE context,uint64_t value){
 int64_t status=(int64_t)sys8(W8_SYS_GPU1413,operation,context,value,0,0);
 if(status<0)last8((unsigned)-status);
 return status;
}
static HANDLE MS f_EngacerGpuCreateContext(void){
 int64_t handle=gpu_api1413(W8_GPU_CREATE1413,0,0);
 return handle>0?(HANDLE)handle:0;
}
static int MS f_EngacerGpuClear(HANDLE context,unsigned bgra){
 return !gpu_api1413(W8_GPU_CLEAR1413,context,bgra);
}
static int MS f_EngacerGpuReadPixels(HANDLE context,uint32_t *pixels,unsigned pixel_count){
 if(pixel_count<GPU1413_PIXELS){last8(122);return 0;}
 return !gpu_api1413(W8_GPU_READ1413,context,(uintptr_t)pixels);
}
static int MS f_EngacerGpuDeleteContext(HANDLE context){
 return !gpu_api1413(W8_GPU_DELETE1413,context,0);
}
#include "wgl1413.inc"
#include "d3d9-device.inc"
static int MS f_PlaySoundW(const WCHAR *sound,uintptr_t module,unsigned flags){
 /* SND_FILENAME | SND_ASYNC, with optional SND_NODEFAULT. */
 const unsigned required=0x20001,allowed=required|2;
 char path[256];
 if(module||(sound?((flags&required)!=required||(flags&~allowed)):flags))return 0;
 if(sound&&!nativepath8(sound,path))return 0;
 int64_t status=(int64_t)sys8(W8_SYS_AUDIO1413,sound?(uint64_t)(uintptr_t)path:0,0,0,0,0);
 if(status<0)last8((unsigned)-status);
 return status==0;
}
#endif
#ifdef ENGINE_M14
#include "usb-discovery1413.inc"
#endif
#ifdef ENGINE_M14
/* Only statically imported OS calls may terminate on first use. Never
 * advertise this as an export through GetProcAddress, or substitute it
 * for an application DLL, a driver or an unknown provider. */
void *static_refusal8(const char *dll,const char *name,unsigned ordinal){
 unsigned provider=provider8(api_set_target1411(dll,name));
 if(!provider)return 0;
 if(!name&&(provider!=37||!ordinal||ordinal>151))return 0;
 return (void *)(uintptr_t)target_guard145;
}
#endif
/* RtlCompareMemory returns the matching prefix length, unlike memcmp. */
#ifdef ENGINE_M14
static size_t MS rtl_prefix36(const void *left,const void *right,size_t bytes){
 const unsigned char *a=left,*b=right;
 size_t i=0;
 while(i<bytes&&a[i]==b[i])++i;
 return i;
}
#endif
#ifdef ENGINE_M14
#include "crt-text36.inc"
#include "cfg36.inc"
#include "crt-fs36.inc"
#include "pathcch36.inc"
#include "props36.inc"
#include "ktm36.inc"
#include "address36.inc"
#include "nettext36.inc"
#include "ntstring36.inc"
#include "ntdir36.inc"
#include "handle-dacl36.inc"
#include "wic36.inc"
#endif
void *resolve8(const char*dll,const char*name,unsigned ordinal){
#ifdef ENGINE_M14
 if(name&&!case8(dll,"oleaut32.dll")){
  if(equal8(name,"SysAllocString"))return f_SysAllocString;
  if(equal8(name,"SysAllocStringLen"))return f_SysAllocStringLen;
  if(equal8(name,"SysFreeString"))return f_SysFreeString;
  if(equal8(name,"SysStringLen"))return f_SysStringLen;
 }
 if(name&&!case8(dll,"ole32.dll")&&equal8(name,"PropVariantClear"))return pv_clear36;
 if(name&&!case8(dll,"WindowsCodecs.dll")&&equal8(name,"WICConvertBitmapSource"))return wic_convert36;
 if(name&&!case8(dll,"advapi32.dll")){
  if(equal8(name,"GetSecurityInfo"))return handle_get_dacl36;
  if(equal8(name,"SetSecurityInfo"))return handle_set_dacl36;
 }
 if(name&&!case8(dll,"api-ms-win-core-synch-l1-2-0.dll")){
  if(equal8(name,"WaitOnAddress"))return wait_address36;
  if(equal8(name,"WakeByAddressSingle"))return wake_one36;
  if(equal8(name,"WakeByAddressAll"))return wake_all36;
 }
 if(name&&!case8(dll,"ws2_32.dll")){
  if(equal8(name,"getaddrinfo"))return net_lookup36;
  if(equal8(name,"freeaddrinfo"))return f_FreeAddrInfoW;
  if(equal8(name,"inet_ntop"))return net_ntop36;
  if(equal8(name,"inet_pton"))return net_pton36;
 }
 if(name&&!case8(dll,"ktmw32.dll")){
  if(equal8(name,"CreateTransaction"))return tx_create36;
  if(equal8(name,"CommitTransaction"))return tx_commit36;
  if(equal8(name,"RollbackTransaction"))return tx_rollback36;
  if(equal8(name,"GetTransactionInformation"))return tx_info36;
  if(equal8(name,"GetTransactionId"))return tx_id36;
 }
 if(name&&!case8(dll,"propsys.dll")){
  if(equal8(name,"PSCreateMemoryPropertyStore"))return store_create36;
  if(equal8(name,"PropVariantToString"))return pv_text36;
  if(equal8(name,"VariantCompare"))return pv_compare36;
 }
 if(name&&(!case8(dll,"api-ms-win-shcore-scaling-l1-1-1.dll")||!case8(dll,"shcore.dll"))){
  if(equal8(name,"GetDpiForMonitor"))return monitor_dpi36;
  if(equal8(name,"GetScaleFactorForMonitor"))return monitor_scale36;
 }
 if(name&&!case8(dll,"api-ms-win-core-path-l1-1-0.dll")&&equal8(name,"PathCchCanonicalize"))return path_canon36;
 if(name&&!case8(dll,"ntdll.dll")){
  if(equal8(name,"NtCancelIoFileEx"))return nt_cancel_io36;
  if(equal8(name,"NtReadFile"))return nt_read_file36;
  if(equal8(name,"NtOpenFile"))return nt_open_file36;
  if(equal8(name,"RtlAddGrowableFunctionTable"))return nt_add_grow36;
  if(equal8(name,"RtlGrowFunctionTable"))return nt_grow36;
  if(equal8(name,"RtlDeleteGrowableFunctionTable"))return nt_drop_grow36;
  if(equal8(name,"NtOpenDirectoryObject"))return nt_open_dir36;
  if(equal8(name,"NtQueryDirectoryObject"))return nt_query_dir36;
  if(equal8(name,"NtQueryObject"))return nt_query_object36;
  if(equal8(name,"NtWriteFile"))return nt_write_file36;
  if(equal8(name,"RtlInitUnicodeString"))return nt_init_text36;
  if(equal8(name,"RtlFreeUnicodeString"))return nt_free_text36;
  if(equal8(name,"RtlDosPathNameToNtPathName_U_WithStatus"))return nt_dospath36;
  if(equal8(name,"RtlFreeHeap"))return nt_free_heap36;
  if(equal8(name,"NtClose"))return nt_close36;
  if(equal8(name,"memset"))return f_memset;
  if(equal8(name,"memcpy"))return f_memcpy;
  if(equal8(name,"memmove"))return f_memmove;
  if(equal8(name,"memcmp"))return f_memcmp;
  if(equal8(name,"RtlCompareMemory"))return rtl_prefix36;
  if(equal8(name,"NtQueryVirtualMemory"))return nt_query_vm36;
  if(equal8(name,"RtlGetLastWin32Error"))return f_GetLastError;
  if(equal8(name,"RtlSetLastWin32Error"))return f_SetLastError;
  if(equal8(name,"RtlQueryPerformanceCounter"))return f_QueryPerformanceCounter;
  if(equal8(name,"RtlQueryPerformanceFrequency"))return f_QueryPerformanceFrequency;
  if(equal8(name,"RtlRunOnceInitialize"))return f_InitOnceInitialize;
  if(equal8(name,"RtlRunOnceExecuteOnce"))return rtl_run_once36;
  if(equal8(name,"RtlInitializeSRWLock"))return f_InitializeSRWLock;
  if(equal8(name,"RtlAcquireSRWLockExclusive"))return f_AcquireSRWLockExclusive;
  if(equal8(name,"RtlAcquireSRWLockShared"))return f_AcquireSRWLockShared;
  if(equal8(name,"RtlTryAcquireSRWLockExclusive"))return f_TryAcquireSRWLockExclusive;
  if(equal8(name,"RtlTryAcquireSRWLockShared"))return f_TryAcquireSRWLockShared;
  if(equal8(name,"RtlReleaseSRWLockExclusive"))return f_ReleaseSRWLockExclusive;
  if(equal8(name,"RtlReleaseSRWLockShared"))return f_ReleaseSRWLockShared;
  if(equal8(name,"RtlInitializeConditionVariable"))return f_InitializeConditionVariable;
  if(equal8(name,"RtlWakeConditionVariable"))return f_WakeConditionVariable;
  if(equal8(name,"RtlWakeAllConditionVariable"))return f_WakeAllConditionVariable;
  if(equal8(name,"RtlSleepConditionVariableSRW"))return rtl_sleep_srw36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-multibyte-l1-1-0.dll")){
  if(equal8(name,"_mbsinc"))return mb_next36;
  if(equal8(name,"_mbsdec"))return mb_back36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-runtime-l1-1-0.dll")){
  if(equal8(name,"strerror"))return crt_error_text36;
  if(equal8(name,"_control87"))return crt_control87_36;
  if(equal8(name,"fegetround"))return crt_rounding36;
  if(equal8(name,"_set_invalid_parameter_handler"))return crt_set_invalid36;
  if(equal8(name,"_invalid_parameter_noinfo"))return crt_invalid36;
  if(equal8(name,"_wassert"))return crt_wassert36;
  if(equal8(name,"perror"))return crt_perror36;
  if(equal8(name,"strerror_s"))return crt_errmsg36;
  if(equal8(name,"signal"))return f_signal;
  if(equal8(name,"raise"))return crt_raise36;
  if(equal8(name,"_set_abort_behavior"))return crt_abort_flags36;
  if(equal8(name,"abort"))return crt_abort36;
  if(equal8(name,"_seh_filter_dll"))return crt_dll_filter36;
  if(equal8(name,"_seh_filter_exe"))return f__XcptFilter;
  if(equal8(name,"_initialize_onexit_table"))return crt_table_init36;
  if(equal8(name,"_register_onexit_function"))return crt_table_register36;
  if(equal8(name,"_execute_onexit_table"))return crt_table_execute36;
  if(equal8(name,"_crt_atexit"))return crt_atexit36;
  if(equal8(name,"_initialize_narrow_environment"))return crt_env_init36;
  if(equal8(name,"_get_initial_narrow_environment"))return crt_initial_env36;
  if(equal8(name,"_register_thread_local_exe_atexit_callback"))return crt_register_tls_exit36;
  if(equal8(name,"_c_exit"))return f__c_exit;
  if(equal8(name,"exit"))return f_exit;
  if(equal8(name,"_exit"))return f__exit;
  if(equal8(name,"_configure_wide_argv"))return crt_wargv_init36;
  if(equal8(name,"__p___wargv"))return crt_wargv_addr36;
  if(equal8(name,"_initialize_wide_environment"))return crt_wenv_init36;
  if(equal8(name,"_get_initial_wide_environment"))return crt_initial_wenv36;
  if(equal8(name,"_getpid"))return f_GetCurrentProcessId;
  if(equal8(name,"_query_app_type"))return crt_query_app36;
  if(equal8(name,"_set_app_type"))return f___set_app_type;
  if(equal8(name,"_configure_narrow_argv"))return crt_argv_init36;
  if(equal8(name,"__p___argc"))return crt_argc_addr36;
  if(equal8(name,"__p___argv"))return crt_argv_addr36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-environment-l1-1-0.dll")){
  if(equal8(name,"_putenv_s"))return env_set36;
  if(equal8(name,"_wgetdcwd"))return env_drive36;
  if(equal8(name,"getenv_s"))return env_get36;
  if(equal8(name,"_putenv"))return crt_putenv36;
  if(equal8(name,"_wgetenv"))return crt_wgetenv36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-environment-l1-1-0.dll")&&equal8(name,"getenv"))
  return crt_getenv36;
 if(name&&!case8(dll,"api-ms-win-crt-environment-l1-1-0.dll")&&equal8(name,"__p__environ"))
  return crt_env_addr36;
 if(name&&!case8(dll,"api-ms-win-crt-runtime-l1-1-0.dll")&&equal8(name,"_set_new_handler"))
  return f__set_new_handler;
 if(name&&!case8(dll,"api-ms-win-crt-utility-l1-1-0.dll")){
  if(equal8(name,"div"))return text_div36;
  if(equal8(name,"imaxdiv"))return text_lldiv36;
  if(equal8(name,"lldiv"))return text_lldiv36;
  if(equal8(name,"rand"))return f_rand;
  if(equal8(name,"srand"))return f_srand;
  if(equal8(name,"bsearch"))return crt_bsearch36;
  if(equal8(name,"qsort"))return f_qsort;
 }
 if(name&&!case8(dll,"api-ms-win-crt-string-l1-1-0.dll")){
  if(equal8(name,"_strnicmp"))return text_strnicmp36;
  if(equal8(name,"_wcsicmp"))return text_wcsicmp36;
  if(equal8(name,"_wcslwr"))return text_wcslwr36;
  if(equal8(name,"isprint"))return text_isprint36;
  if(equal8(name,"iswdigit"))return f_iswdigit;
  if(equal8(name,"strncpy_s"))return f_strncpy_s;
  if(equal8(name,"towupper"))return text_towupper36;
  if(equal8(name,"isalnum"))return f_isalnum;
  if(equal8(name,"isalpha"))return f_isalpha;
  if(equal8(name,"strcat"))return f_strcat;
  if(equal8(name,"strncat"))return crt_strncat36;
  if(equal8(name,"strpbrk"))return crt_strpbrk36;
  if(equal8(name,"strspn"))return crt_strspn36;
  if(equal8(name,"toupper"))return crt_upper36;
  if(equal8(name,"_stricmp"))return f__stricmp;
  if(equal8(name,"isxdigit"))return f_isxdigit;
  if(equal8(name,"strcmp"))return f_strcmp;
  if(equal8(name,"strlen"))return f_strlen;
  if(equal8(name,"strncpy"))return f_strncpy;
  if(equal8(name,"wcscmp"))return f_wcscmp;
  if(equal8(name,"wcscpy"))return f_wcscpy;
  if(equal8(name,"wcslen"))return f_wcslen;
  if(equal8(name,"wcsncpy"))return f_wcsncpy;
  if(equal8(name,"strcpy"))return f_strcpy;
  if(equal8(name,"towlower"))return crt_lower36;
  if(equal8(name,"_wcsnicmp"))return crt_wcsnicmp36;
  if(equal8(name,"wcsncmp"))return crt_wcsncmp36;
  if(equal8(name,"wcstok_s"))return crt_wcstok_s36;
  if(equal8(name,"strnlen"))return crt_strncnt36;
  if(equal8(name,"wcspbrk"))return crt_wcspbrk36;
  if(equal8(name,"_wcsupr_s"))return crt_wcsupr_s36;
  if(equal8(name,"wcscat_s"))return crt_wcscat_s36;
  if(equal8(name,"__strncnt"))return crt_strncnt36;
  if(equal8(name,"wcsnlen"))return crt_wcsnlen36;
  if(equal8(name,"_wcsdup"))return crt_wcsdup36;
  if(equal8(name,"wcsncpy_s"))return crt_wcsncpy_s36;
  if(equal8(name,"wcscpy_s"))return crt_wcscpy_s36;
  if(equal8(name,"isspace"))return crt_space36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-math-l1-1-0.dll")){
  if(equal8(name,"_hypot"))return math_hypot36;
  if(equal8(name,"_hypotf"))return math_hypotf36;
  if(equal8(name,"acosf"))return math_acosf36;
  if(equal8(name,"acoshf"))return math_acoshf36;
  if(equal8(name,"asinf"))return math_asinf36;
  if(equal8(name,"asinhf"))return math_asinhf36;
  if(equal8(name,"atan2f"))return math_atan2f36;
  if(equal8(name,"atanf"))return math_atanf36;
  if(equal8(name,"atanhf"))return math_atanhf36;
  if(equal8(name,"cbrt"))return math_cbrt36;
  if(equal8(name,"cbrtf"))return math_cbrtf36;
  if(equal8(name,"cosf"))return math_cosf36;
  if(equal8(name,"coshf"))return math_coshf36;
  if(equal8(name,"exp2f"))return math_exp2f36;
  if(equal8(name,"expm1"))return math_expm136;
  if(equal8(name,"fma"))return math_fma36;
  if(equal8(name,"fmaf"))return math_fmaf36;
  if(equal8(name,"fmodf"))return math_fmodf36;
  if(equal8(name,"hypot"))return math_hypot36;
  if(equal8(name,"llround"))return math_llround36;
  if(equal8(name,"log10f"))return math_log10f36;
  if(equal8(name,"log2f"))return math_log2f36;
  if(equal8(name,"lrintf"))return math_lrintf36;
  if(equal8(name,"lround"))return math_lround36;
  if(equal8(name,"lroundf"))return math_lroundf36;
  if(equal8(name,"modf"))return math_modf36;
  if(equal8(name,"modff"))return math_modff36;
  if(equal8(name,"nearbyint"))return math_nearbyint36;
  if(equal8(name,"nearbyintf"))return math_nearbyintf36;
  if(equal8(name,"nextafterf"))return math_nextafterf36;
  if(equal8(name,"nexttoward"))return math_nexttoward36;
  if(equal8(name,"remainder"))return math_remainder36;
  if(equal8(name,"rint"))return math_rint36;
  if(equal8(name,"scalbn"))return math_scalbn36;
  if(equal8(name,"scalbnf"))return math_scalbnf36;
  if(equal8(name,"sinf"))return math_sinf36;
  if(equal8(name,"sinhf"))return math_sinhf36;
  if(equal8(name,"tanf"))return math_tanf36;
  if(equal8(name,"tanhf"))return math_tanhf36;
  if(equal8(name,"truncf"))return math_truncf36;
  if(equal8(name,"exp2"))return math_exp236;
  if(equal8(name,"expf"))return math_expf36;
  if(equal8(name,"floorf"))return math_floorf36;
  if(equal8(name,"log1p"))return math_log1p36;
  if(equal8(name,"log1pf"))return math_log1pf36;
  if(equal8(name,"logf"))return math_logf36;
  if(equal8(name,"lrint"))return math_lrint36;
  if(equal8(name,"round"))return math_round36;
  if(equal8(name,"roundf"))return math_roundf36;
  if(equal8(name,"acos"))return math_acos36;
  if(equal8(name,"acosh"))return math_acosh36;
  if(equal8(name,"asin"))return math_asin36;
  if(equal8(name,"asinh"))return math_asinh36;
  if(equal8(name,"atan"))return math_atan36;
  if(equal8(name,"atan2"))return math_atan236;
  if(equal8(name,"atanh"))return math_atanh36;
  if(equal8(name,"cos"))return math_cos36;
  if(equal8(name,"cosh"))return math_cosh36;
  if(equal8(name,"exp"))return math_exp36;
  if(equal8(name,"fmod"))return math_fmod36;
  if(equal8(name,"log"))return math_log36;
  if(equal8(name,"log2"))return math_log236;
  if(equal8(name,"sin"))return math_sin36;
  if(equal8(name,"sinh"))return math_sinh36;
  if(equal8(name,"sqrt"))return math_sqrt36;
  if(equal8(name,"sqrtf"))return math_sqrtf36;
  if(equal8(name,"tan"))return math_tan36;
  if(equal8(name,"tanh"))return math_tanh36;
  if(equal8(name,"trunc"))return math_trunc36;
  if(equal8(name,"_fdopen"))return crt_fdopenfd36;
  if(equal8(name,"floor"))return crt_floor36;
  if(equal8(name,"ceilf"))return crt_ceilf36;
  if(equal8(name,"nan"))return crt_nan36;
  if(equal8(name,"nanf"))return crt_nanf36;
  if(equal8(name,"ceil"))return crt_ceil36;
  if(equal8(name,"ldexp"))return crt_ldexp36;
  if(equal8(name,"log10"))return crt_log1036;
  if(equal8(name,"__setusermatherr"))return f___setusermatherr;
  if(equal8(name,"_dsign"))return crt_dsign36;
  if(equal8(name,"_fdsign"))return crt_fdsign36;
  if(equal8(name,"_dclass"))return crt_dclass36;
  if(equal8(name,"_fdclass"))return crt_fdclass36;
  if(equal8(name,"frexp"))return crt_frexp36;
  if(equal8(name,"copysign"))return crt_copysign36;
  if(equal8(name,"lgamma")||equal8(name,"lgammal"))return crt_lgamma36;
  if(equal8(name,"lgammaf"))return crt_lgammaf36;
  if(equal8(name,"pow"))return crt_pow36;
  if(equal8(name,"powf"))return crt_powf36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-time-l1-1-0.dll")){
  if(equal8(name,"_localtime64_s"))return clock_local36;
  if(equal8(name,"__timezone"))return zone_offset36;
  if(equal8(name,"__tzname"))return zone_names36;
  if(equal8(name,"_ftime64"))return clock_ftime36;
  if(equal8(name,"_gmtime64"))return clock_utcptr36;
  if(equal8(name,"_gmtime64_s"))return clock_gmt36;
  if(equal8(name,"_localtime64"))return clock_localptr36;
  if(equal8(name,"_tzset"))return zone_set36;
  if(equal8(name,"wcsftime"))return clock_wformat36;
  if(equal8(name,"_mktime64"))return clock_make36;
  if(equal8(name,"strftime"))return clock_format36;
  if(equal8(name,"_time64"))return f_time;
  if(equal8(name,"_Getmonths"))return crt_months36;
  if(equal8(name,"_W_Getmonths"))return crt_wmonths36;
  if(equal8(name,"_Getdays"))return crt_days36;
  if(equal8(name,"_W_Getdays"))return crt_wdays36;
  if(equal8(name,"_W_Gettnames")||equal8(name,"_Gettnames"))return crt_tnames36;
  if(equal8(name,"_Strftime"))return crt_strftime36;
  if(equal8(name,"_Wcsftime"))return crt_wcsftime36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-convert-l1-1-0.dll")){
  if(equal8(name,"_i64toa"))return text_i64toa36;
  if(equal8(name,"_ui64toa"))return text_ui64toa36;
  if(equal8(name,"_wtoi"))return text_wtoi36;
  if(equal8(name,"atof"))return text_atof36;
  if(equal8(name,"mbsrtowcs"))return text_mbsrtowcs36;
  if(equal8(name,"strtoll"))return text_strtoll36;
  if(equal8(name,"strtoull"))return crt_strtoui6436;
  if(equal8(name,"wcstol"))return text_wcstol36;
  if(equal8(name,"strtoul"))return crt_strtoul36;
  if(equal8(name,"wcstoul"))return crt_wcstoul36;
  if(equal8(name,"strtol"))return crt_strtol36;
  if(equal8(name,"_strtoui64"))return crt_strtoui6436;
  if(equal8(name,"atoi"))return crt_atoi36;
  if(equal8(name,"_ltoa_s"))return f__itoa_s;
  if(equal8(name,"strtod"))return crt_strtod36;
  if(equal8(name,"strtof"))return crt_strtof36;
  if(equal8(name,"wcstod"))return crt_wcstod36;
  if(equal8(name,"wcstof"))return crt_wcstof36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-heap-l1-1-0.dll")){
  if(equal8(name,"_set_new_mode"))return crt_new_set36;
  if(equal8(name,"_query_new_mode"))return crt_new_query36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-locale-l1-1-0.dll")){
  if(equal8(name,"_configthreadlocale"))return crt_config_thread36;
  if(equal8(name,"localeconv"))return crt_localeconv36;
  if(equal8(name,"___lc_locale_name_func"))return crt_lc_names36;
  if(equal8(name,"___mb_cur_max_func"))return crt_mb_max36;
  if(equal8(name,"___lc_codepage_func"))return crt_lc_cp36;
  if(equal8(name,"___lc_collate_cp_func"))return crt_collate_cp36;
  if(equal8(name,"__pctype_func"))return crt_pctype36;
  if(equal8(name,"setlocale"))return crt_setlocale36;
  if(equal8(name,"_wsetlocale"))return crt_wsetlocale36;
  if(equal8(name,"_lock_locales"))return crt_locales_enter36;
  if(equal8(name,"_unlock_locales"))return crt_locales_leave36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-filesystem-l1-1-0.dll")){
  if(equal8(name,"_fstat64i32"))return fs_fstat36;
  if(equal8(name,"_fullpath"))return fs_path36;
  if(equal8(name,"_getdrives"))return f_GetLogicalDrives;
  if(equal8(name,"_mkdir"))return fs_mkdir36;
  if(equal8(name,"_wchmod"))return fs_wchmod36;
  if(equal8(name,"_wstat64"))return crt_wstat64_36;
  if(equal8(name,"remove"))return fs_remove36;
  if(equal8(name,"_wstat64i32"))return crt_wstat36;
  if(equal8(name,"_access"))return crt_accessfd36;
  if(equal8(name,"_waccess"))return crt_waccessfd36;
  if(equal8(name,"_wfullpath"))return crt_fullpath36;
  if(equal8(name,"_wremove"))return crt_remove36;
  if(equal8(name,"_wchdir"))return crt_chdir36;
  if(equal8(name,"_wrmdir"))return crt_rmdir36;
  if(equal8(name,"_wrename"))return crt_rename36;
  if(equal8(name,"_lock_file"))return crt_lock_file36;
  if(equal8(name,"_unlock_file"))return crt_unlock_file36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-environment-l1-1-0.dll")&&equal8(name,"_wgetcwd"))
  return crt_getcwd36;
 if(name&&!case8(dll,"api-ms-win-crt-utility-l1-1-0.dll")&&equal8(name,"rand_s"))
  return crt_rand_s36;
 if(name&&!case8(dll,"api-ms-win-crt-stdio-l1-1-0.dll")){
  if(equal8(name,"__stdio_common_vfwprintf"))return crt_vfwprintf_s36;
  if(equal8(name,"__stdio_common_vswprintf_s"))return crt_vswprintf_s36;
  if(equal8(name,"_open_osfhandle"))return crt_takehandle36;
  if(equal8(name,"_dup"))return crt_dup36;
  if(equal8(name,"setbuf"))return crt_setbuf36;
  if(equal8(name,"ferror"))return crt_ferror36;
  if(equal8(name,"putchar"))return crt_putchar36;
  if(equal8(name,"puts"))return crt_puts36;
  if(equal8(name,"rewind"))return crt_rewind36;
  if(equal8(name,"_isatty"))return f__isatty;
  if(equal8(name,"_mktemp_s"))return crt_temp36;
  if(equal8(name,"_wmktemp_s"))return crt_wtemp36;
  if(equal8(name,"_wopen"))return crt_wopenfd36;
  if(equal8(name,"_close"))return crt_closefd36;
  if(equal8(name,"_fdopen"))return crt_fdopenfd36;
  if(equal8(name,"feof"))return crt_feoffd36;
  if(equal8(name,"ftell"))return crt_ftellfd36;
  if(equal8(name,"__stdio_common_vsnprintf_s"))return crt_vsnprintf_s36;
  if(equal8(name,"__stdio_common_vfwprintf_s"))return crt_vfwprintf_s36;
  if(equal8(name,"__stdio_common_vswprintf"))return crt_vswprintf36;
  if(equal8(name,"__stdio_common_vsnwprintf_s"))return crt_vsnwprintf_s36;
  if(equal8(name,"__stdio_common_vfprintf"))return crt_vfprintf36;
  if(equal8(name,"_get_osfhandle"))return f__get_osfhandle;
  if(equal8(name,"_wfopen"))return crt_wfopen36;
  if(equal8(name,"freopen"))return crt_reopen36;
  if(equal8(name,"fgets"))return f_fgets;
  if(equal8(name,"_write"))return crt_fd_write36;
  if(equal8(name,"_set_fmode"))return crt_set_fmode36;
  if(equal8(name,"_get_fmode"))return crt_get_fmode36;
  if(equal8(name,"__p__commode"))return crt_commode36;
  if(equal8(name,"setvbuf"))return crt_setvbuf36;
  if(equal8(name,"_get_stream_buffer_pointers"))return crt_buffer_slots36;
  if(equal8(name,"fputs"))return f_fputs;
  if(equal8(name,"__acrt_iob_func"))return crt_iob36;
  if(equal8(name,"fread"))return crt_read36;
  if(equal8(name,"fwrite"))return crt_write36;
  if(equal8(name,"fseek"))return crt_seek36;
  if(equal8(name,"_fseeki64"))return crt_seek64_36;
  if(equal8(name,"fgetpos"))return crt_getpos36;
  if(equal8(name,"fsetpos"))return crt_setpos36;
  if(equal8(name,"ungetc"))return crt_ungetc36;
  if(equal8(name,"ungetwc"))return crt_ungetwc36;
  if(equal8(name,"fputwc"))return crt_putwc36;
  if(equal8(name,"fgetwc"))return crt_getwc36;
  if(equal8(name,"_fsopen"))return crt_fsopen36;
  if(equal8(name,"_wfsopen"))return crt_wfsopen36;
  if(equal8(name,"fopen"))return f_fopen;
  if(equal8(name,"fclose"))return f_fclose;
  if(equal8(name,"fputc"))return f_fputc;
  if(equal8(name,"fgetc"))return f_fgetc;
  if(equal8(name,"fflush"))return f_fflush;
  if(equal8(name,"_fileno"))return f__fileno;
  if(equal8(name,"__stdio_common_vfscanf"))return crt_filescan36;
  if(equal8(name,"__stdio_common_vswscanf"))return crt_wscan36;
  if(equal8(name,"__stdio_common_vsscanf"))return crt_scan36;
  if(equal8(name,"__stdio_common_vsprintf"))return crt_vsprintf36;
  if(equal8(name,"__stdio_common_vsprintf_s"))return crt_vsprintf_s36;
 }
 if(name&&!case8(dll,"api-ms-win-crt-runtime-l1-1-0.dll")&&equal8(name,"terminate"))
  return crt_terminate36;
 if(name&&!case8(dll,"api-ms-win-crt-convert-l1-1-0.dll")&&equal8(name,"atol"))
  return crt_atol36;
 dll=api_set_target1411(dll,name);
 if(name&&!case8(dll,"rpcrt4.dll")){
  if(equal8(name,"RpcStringFreeA"))return rpc_RpcStringFreeA36;
  if(equal8(name,"RpcStringFreeW"))return rpc_RpcStringFreeW36;
  if(equal8(name,"UuidFromStringA"))return rpc_UuidFromStringA36;
  if(equal8(name,"UuidFromStringW"))return rpc_UuidFromStringW36;
  if(equal8(name,"UuidToStringA"))return rpc_UuidToStringA36;
  if(equal8(name,"UuidToStringW"))return rpc_UuidToStringW36;
 }
 /* Legacy Winsock ordinals share the named implementations and their state. */
 if(!case8(dll,"wsock32.dll")){
  if(!name){
   if(ordinal==10)return f_inet_addr;
   if(ordinal==11)return f_inet_ntoa;
   if(ordinal==12)ordinal=10;
  }
  dll="ws2_32.dll";
 }
 if(!name&&!case8(dll,"ws2_32.dll")){
  switch(ordinal){
   case 1:return f_accept;
   case 2:return f_bind;
   case 3:return f_closesocket;
   case 4:return f_connect;
   case 5:return f_getpeername;
   case 6:return f_getsockname;
   case 7:return f_getsockopt;
   case 8:return f_htonl;
   case 9:return f_htons;
   case 10:return f_ioctlsocket;
   case 11:return f_inet_addr;
   case 12:return f_inet_ntoa;
   case 13:return f_listen;
   case 14:return f_ntohl;
   case 15:return f_ntohs;
   case 16:return f_recv;
   case 17:return f_recvfrom;
   case 18:return f_select;
   case 22:return f_shutdown;
   case 51:return f_gethostbyaddr;
   case 52:return f_gethostbyname;
   case 53:return f_getprotobyname;
   case 54:return f_getprotobynumber;
   case 57:return f_gethostname;
   case 151:return f___WSAFDIsSet;
   case 19:return f_send;
   case 20:return f_sendto;
   case 21:return f_setsockopt;
   case 23:return f_socket;
   case 111:return f_WSAGetLastError;
   case 112:return f_WSASetLastError;
   case 115:return f_WSAStartup;
   case 116:return f_WSACleanup;
  }
 }
 if(!case8(dll,"cfgmgr32.dll")&&name){
  if(equal8(name,"CM_Locate_DevNodeW"))return cm_locate36;
  if(equal8(name,"CM_Get_Device_IDW"))return cm_id36;
  if(equal8(name,"CM_Register_Notification"))return cm_subscribe36;
  if(equal8(name,"CM_Unregister_Notification"))return cm_cancel36;
  if(equal8(name,"CM_Get_Device_Interface_List_SizeW"))return f_CM_Get_Device_Interface_List_SizeW;
  if(equal8(name,"CM_Get_Device_Interface_ListW"))return f_CM_Get_Device_Interface_ListW;
 }
 if(!case8(dll,"d3d9.dll")&&name&&equal8(name,"Direct3DCreate9"))return f_Direct3DCreate9;
 if(!case8(dll,"opengl32.dll")&&name){
  if(equal8(name,"wglCreateContext"))return f_wglCreateContext;
  if(equal8(name,"wglMakeCurrent"))return f_wglMakeCurrent;
  if(equal8(name,"wglDeleteContext"))return f_wglDeleteContext;
  if(equal8(name,"glClearColor"))return f_glClearColor;
  if(equal8(name,"glClear"))return f_glClear;
  if(equal8(name,"glScissor"))return f_glScissor;
  if(equal8(name,"glEnable"))return f_glEnable;
  if(equal8(name,"glDisable"))return f_glDisable;
  if(equal8(name,"glReadPixels"))return f_glReadPixels;
  if(equal8(name,"glGetError"))return f_glGetError;
 }
 if(!case8(dll,"gdi32.dll")&&name){
  if(equal8(name,"ChoosePixelFormat"))return f_ChoosePixelFormat;
  if(equal8(name,"SetPixelFormat"))return f_SetPixelFormat;
  if(equal8(name,"SwapBuffers"))return f_SwapBuffers;
 }
 if(!case8(dll,"winmm.dll")&&name){
  if(equal8(name,"PlaySoundW"))return f_PlaySoundW;
  if(equal8(name,"timeBeginPeriod"))return f_timeBeginPeriod;
  if(equal8(name,"timeEndPeriod"))return f_timeEndPeriod;
  if(equal8(name,"timeGetDevCaps"))return f_timeGetDevCaps;
  if(equal8(name,"timeGetTime"))return f_GetTickCount;
 }
 if(!case8(dll,"winhvplatform.dll")&&name){
  if(equal8(name,"WHvCreatePartition"))return f_WHvCreatePartition;
  if(equal8(name,"WHvSetPartitionProperty"))return f_WHvSetPartitionProperty;
  if(equal8(name,"WHvSetupPartition"))return f_WHvSetupPartition;
  if(equal8(name,"WHvDeletePartition"))return f_WHvDeletePartition;
  if(equal8(name,"WHvCreateVirtualProcessor"))return f_WHvCreateVirtualProcessor;
  if(equal8(name,"WHvDeleteVirtualProcessor"))return f_WHvDeleteVirtualProcessor;
  if(equal8(name,"WHvGetVirtualProcessorRegisters"))return f_WHvGetVirtualProcessorRegisters;
  if(equal8(name,"WHvSetVirtualProcessorRegisters"))return f_WHvSetVirtualProcessorRegisters;
  if(equal8(name,"WHvMapGpaRange"))return f_WHvMapGpaRange;
  if(equal8(name,"WHvUnmapGpaRange"))return f_WHvUnmapGpaRange;
  if(equal8(name,"WHvRunVirtualProcessor"))return f_WHvRunVirtualProcessor;
  if(equal8(name,"WHvCancelRunVirtualProcessor"))return f_WHvCancelRunVirtualProcessor;
 }
 if(!case8(dll,"user32.dll")&&name){
  if(equal8(name,"GetRawInputDeviceList"))return f_GetRawInputDeviceList;
  if(equal8(name,"RegisterRawInputDevices"))return f_RegisterRawInputDevices;
  if(equal8(name,"GetRawInputData"))return f_GetRawInputData;
  if(equal8(name,"GetRawInputDeviceInfoW")||equal8(name,"GetRawInputDeviceInfoA"))return f_GetRawInputDeviceInfo;
 }
 if(!case8(dll,"engacerdriver.dll")&&name){
  if(equal8(name,"EngacerDriverControlW"))return f_EngacerDriverControlW;
  if(equal8(name,"EngacerDriverControlExW"))return f_EngacerDriverControlExW;
  if(equal8(name,"EngacerPublishUsbDriverW"))return f_EngacerPublishUsbDriverW;
 }
 if(!case8(dll,"engacergpu.dll")&&name){
  if(equal8(name,"EngacerGpuCreateContext"))return f_EngacerGpuCreateContext;
  if(equal8(name,"EngacerGpuClear"))return f_EngacerGpuClear;
  if(equal8(name,"EngacerGpuReadPixels"))return f_EngacerGpuReadPixels;
  if(equal8(name,"EngacerGpuDeleteContext"))return f_EngacerGpuDeleteContext;
 }
 if(!case8(dll,"winspool.drv")&&name){
  if(equal8(name,"OpenPrinterW"))return f_OpenPrinterW;
  if(equal8(name,"StartDocPrinterW"))return f_StartDocPrinterW;
  if(equal8(name,"WritePrinter"))return f_WritePrinter;
  if(equal8(name,"EndDocPrinter"))return f_EndDocPrinter;
  if(equal8(name,"AbortPrinter"))return f_AbortPrinter;
  if(equal8(name,"ClosePrinter"))return f_ClosePrinter;
  if(equal8(name,"GetJobW"))return f_GetJobW;
  if(equal8(name,"SetJobW"))return f_SetJobW;
 }
#endif
 unsigned provider=provider8(dll);if(provider==2&&name&&equal8(name,"__initenv")&&!initenv8){initenv8=environment_crt143();if(!initenv8)return 0;}if(provider==3){
#ifdef ENGINE_M14
 if(ordinal==228||(name&&equal8(name,"VarCyFromDec")))return f_VarCyFromDec;
 if(ordinal==12||(name&&equal8(name,"VariantChangeType")))return f_VariantChangeType;
 if(ordinal==411||(name&&equal8(name,"SafeArrayCreateVector")))return f_SafeArrayCreateVector;
 if(ordinal==26||(name&&equal8(name,"SafeArrayPutElement")))return f_SafeArrayPutElement;
 if(ordinal==8||(name&&equal8(name,"VariantInit")))return f_VariantInit;
 if(ordinal==147||(name&&equal8(name,"VariantChangeTypeEx")))return f_VariantChangeTypeEx;
 if(ordinal==200||(name&&equal8(name,"GetErrorInfo")))return f_GetErrorInfo;
 if(ordinal==201||(name&&equal8(name,"SetErrorInfo")))return f_SetErrorInfo;
 if(ordinal==202||(name&&equal8(name,"CreateErrorInfo")))return f_CreateErrorInfo;
 if(ordinal==164||(name&&equal8(name,"QueryPathOfRegTypeLib")))return f_QueryPathOfRegTypeLib;
 if(ordinal==183||(name&&equal8(name,"LoadTypeLibEx")))return f_LoadTypeLibEx;
 if(ordinal==162||(name&&equal8(name,"LoadRegTypeLib")))return f_LoadRegTypeLib;
 if(ordinal==323||(name&&equal8(name,"GetRecordInfoFromTypeInfo")))return f_GetRecordInfoFromTypeInfo;
 if(ordinal==77||(name&&equal8(name,"SafeArrayGetVartype")))return f_SafeArrayGetVartype;
 if(ordinal==44||(name&&equal8(name,"SafeArraySetRecordInfo")))return f_SafeArraySetRecordInfo;
 if(ordinal==41||(name&&equal8(name,"SafeArrayAllocDescriptorEx")))return f_SafeArrayAllocDescriptorEx;
 if(ordinal==39||(name&&equal8(name,"SafeArrayDestroyData")))return f_SafeArrayDestroyData;
 if(ordinal==38||(name&&equal8(name,"SafeArrayDestroyDescriptor")))return f_SafeArrayDestroyDescriptor;
 if(ordinal==37||(name&&equal8(name,"SafeArrayAllocData")))return f_SafeArrayAllocData;
 if(ordinal==36||(name&&equal8(name,"SafeArrayAllocDescriptor")))return f_SafeArrayAllocDescriptor;
 if(ordinal==16||(name&&equal8(name,"SafeArrayDestroy")))return f_SafeArrayDestroy;
 if(ordinal==20||(name&&equal8(name,"SafeArrayGetLBound")))return f_SafeArrayGetLBound;
 if(ordinal==19||(name&&equal8(name,"SafeArrayGetUBound")))return f_SafeArrayGetUBound;
 if(ordinal==18||(name&&equal8(name,"SafeArrayGetElemsize")))return f_SafeArrayGetElemsize;
 if(ordinal==17||(name&&equal8(name,"SafeArrayGetDim")))return f_SafeArrayGetDim;
#endif
 switch(ordinal){case 2:return f_SysAllocString;case 4:return f_SysAllocStringLen;case 6:return f_SysFreeString;case 7:return f_SysStringLen;case 9:return f_VariantClear;case 10:return f_VariantCopy;case 149:return f_SysStringByteLen;case 150:return f_SysAllocStringByteLen;}if(name){if(equal8(name,"SysAllocString"))return f_SysAllocString;if(equal8(name,"SysAllocStringLen"))return f_SysAllocStringLen;if(equal8(name,"SysFreeString"))return f_SysFreeString;if(equal8(name,"SysStringLen"))return f_SysStringLen;if(equal8(name,"SysStringByteLen"))return f_SysStringByteLen;if(equal8(name,"SysAllocStringByteLen"))return f_SysAllocStringByteLen;if(equal8(name,"VariantClear"))return f_VariantClear;if(equal8(name,"VariantCopy"))return f_VariantCopy;}return guard_lookup145(provider,name,ordinal);}
 if(provider==6&&!name&&ordinal==17)return f_InitCommonControls;
#ifdef ENGINE_M14
 if(provider==10&&!name&&ordinal==680)return f_IsUserAnAdmin;
 if(provider==6&&!name){switch(ordinal){case 344:return f_TaskDialog;case 410:return f_SetWindowSubclass;case 411:return f_GetWindowSubclass;case 412:return f_RemoveWindowSubclass;case 413:return f_DefSubclassProc;}}
#endif
 if(provider){if(name)for(unsigned i=0;i<sizeof(api8_table)/sizeof(api8_table[0]);++i)if(api8_table[i].provider==provider&&equal8(api8_table[i].name,name))return api8_table[i].address;void*guard=guard_lookup144(provider,name,ordinal);return guard?guard:guard_lookup145(provider,name,ordinal);}void*address=pe8_import(dll,name,ordinal);if(!address&&!case8(dll,"msi.dll"))return guard_lookup145(0,name,ordinal);return address;
}
void init_win8(void){
#ifdef ENGINE_M14
 if(job8->startup_flags&W8_DETACHED_PROCESS36)console_base1411=UINT64_MAX;
 for(unsigned i=0;i<3;++i)std_handles147[i]=(job8->startup_flags147&0x100u)?
  job8->std_handles147[i]:(console_base1411==UINT64_MAX?0:i+1);
#endif
 if(sys8(W8_SYS_EXCEPTION_REGISTER,(uint64_t)(uintptr_t)exception_entry142,0,0,0,0))fail8("Native exception dispatcher registration failed.");
 char win[512];if(job8->startup_command[0])copy8(command_utf8,job8->startup_command,sizeof(command_utf8));else{winpath8(job8->source,win,sizeof(win));copy8(command_utf8,"\"",sizeof(command_utf8));append8(command_utf8,win,sizeof(command_utf8));append8(command_utf8,"\" ",sizeof(command_utf8));append8(command_utf8,job8->arguments,sizeof(command_utf8));}if(utf8_to16(command_utf8,command8,1200)<0)fail8("Windows command line exceeds its bound.");
 char cwd[256];if(job8->startup_directory[0])copy8(cwd,job8->startup_directory,256);else{copy8(cwd,job8->user_root,256);append8(cwd,"/Documents",256);}winpath8(cwd,win,sizeof(win));if(utf8_to16(win,cwd8,512)<0)fail8("Windows working directory is too long.");
 unsigned short offsets36[600];
 argc8=split_argv36(command_utf8,argv_text8,offsets36);
 for(unsigned i=0;i<argc8;++i)argv8[i]=argv_text8+offsets36[i];
 argv8[argc8]=0;
 for(unsigned i=0;i<3;++i){iob8[i].file=i;iob8[i].flags=i?2:1;crt_std_handles8[i]=f_GetStdHandle(-10-(int)i);}
#ifdef ENGINE_M14
 crt_initialize_standard1413();
#endif
 process_started8=sys8(W8_SYS_TIME,0,0,0,0,0);(void)error8;(void)file_oem8;
}
