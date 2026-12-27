/* Include only the repository host allocation and string adapter. */
#include "tests/m14/plan147_host.c"
static w8_mailbox context;
w8_mailbox *const job8=&context;
void print8(const char*s){(void)s;fail8("unexpected output");}
void number8(uint64_t n){(void)n;fail8("unexpected output");}
void exit8(unsigned n){(void)n;fail8("unexpected exit");}
uint64_t sys8(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f){
 (void)a;(void)b;(void)c;(void)d;(void)e;(void)f;fail8("unexpected syscall");
}
#define API __declspec(dllexport)
static unsigned bound;
static unsigned readData(void *src,uint64_t off,void *out,unsigned n){
 if(off>bound||n>bound-off)fail8("read beyond input");
 memcpy(out,(const uint8_t *)src+off,n);return 1;
}
API unsigned prepare(void *src,unsigned n,const uint8_t *digest,unsigned install){
 memset(&context,0,sizeof(context));context.command=install?W8_INSTALL:W8_PREVIEW;
 bound=n;
 plan147=msia_prepare_read147(readData,src,n,digest);
 return plan147->wrapper36;
}
API unsigned runPlan(void){return msia_wrapper36(plan147);}
API unsigned ordinal(void){return plan147->exe_index36;}
API unsigned machine(void){return plan147->exe_machine36;}
API const char *args36(void){return plan147->exe_arguments36;}
void progress8(unsigned n,const char*s){(void)n;(void)s;fail8("unexpected progress");}
