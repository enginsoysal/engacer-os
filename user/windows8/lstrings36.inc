/* Shared ANSI and UTF-16 helpers. Use the same invariant Unicode simple
 * fold as native path matching. This does not implement locale collation. */
#include <engine/wintext36.h>
#include "../../kernel/windows8/unicode143.inc"
#if defined(__i386__)
#define LSTR_CALL36 WINAPI
#define LSTR_ERROR36(e) bridge.error(e)
#else
#define LSTR_CALL36 MS
#define LSTR_ERROR36(e) last8(e)
#endif
static char *LSTR_CALL36 f_lstrcpyA(char *out,const char *in){
 if(!out||!in){LSTR_ERROR36(87);return 0;}
 char *p=out;
 while((*p++=*in++)!=0){}
 return out;
}
static unsigned string_range36(uintptr_t start,unsigned bytes,unsigned access){
#if defined(__i386__)
 return bridge.buffer(start,bytes,access);
#else
 return !sys8(W8_SYS_ACCESS,start,bytes,access,0,0);
#endif
}
static uint16_t *LSTR_CALL36 f_lstrcpynW(uint16_t *out,const uint16_t *in,int capacity){
 if(!out||!in||capacity<=0){LSTR_ERROR36(87);return 0;}
 /* Never require unused capacity to be mapped. Probe one readable page
  * at a time, then validate the exact destination before the first store. */
 unsigned n=0,limit=(unsigned)capacity-1;
 while(n<limit){
  uintptr_t address=(uintptr_t)in+(uintptr_t)n*2;
  unsigned count=(4096u-(address&4095u))/2;
  if(!count)count=1;
  if(count>limit-n)count=limit-n;
  if(address<(uintptr_t)in||!string_range36(address,2*count,1)){LSTR_ERROR36(998);return 0;}
  unsigned end=n+count;
  while(n<end&&in[n])++n;
  if(n<end)break;
 }
 if(!string_range36((uintptr_t)out,(n+1)*2,2)){LSTR_ERROR36(998);return 0;}
 for(unsigned i=0;i<n;++i)out[i]=in[i];
 out[n]=0;
 return out;
}
static unsigned next_fold36(const uint16_t **text){
 unsigned x=*(*text)++;
 if(x>=0xd800&&x<=0xdbff&&**text>=0xdc00&&**text<=0xdfff)
  x=0x10000+((x-0xd800)<<10)+(*(*text)++-0xdc00);
 return fold143(x);
}
static int LSTR_CALL36 f_lstrcmpiW(const uint16_t *a,const uint16_t *b){
 if(!a||!b){LSTR_ERROR36(87);return a?1:b?-1:0;}
 for(;;){
  unsigned x=next_fold36(&a),y=next_fold36(&b);
  if(!x||x!=y)return win_compare36(x,y);
 }
}
static int LSTR_CALL36 f_lstrcmpiA(const char *a,const char *b){
 if(!a||!b){LSTR_ERROR36(87);return a?1:b?-1:0;}
 for(;;){
  unsigned x,y;
  win_decode36(1252,0,(const uint8_t*)a++,1,&x);
  win_decode36(1252,0,(const uint8_t*)b++,1,&y);
  x=fold143(x);y=fold143(y);
  if(!x||x!=y)return win_compare36(x,y);
 }
}
#undef LSTR_CALL36
#undef LSTR_ERROR36
