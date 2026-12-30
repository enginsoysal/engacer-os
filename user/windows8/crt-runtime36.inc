/* Read the calling thread's floating point state. _control87 also
 * permits the denormal mask, which _controlfp deliberately preserves. */
static unsigned MS crt_control87_36(unsigned value,unsigned mask){
 unsigned result=fp_control36(value,mask,0);
 if(mask&0x80000u){
  unsigned mx;
  __asm__ volatile("stmxcsr %0":"=m"(mx)::"memory");
  mx=(mx&~0x100u)|((value&0x80000u)>>11);
  __asm__ volatile("ldmxcsr %0"::"m"(mx):"memory");
  result=fp_mx36(mx);
 }
 return result;
}
static int MS crt_rounding36(void){
 unsigned mx;
 __asm__ volatile("stmxcsr %0":"=m"(mx)::"memory");
 return (mx>>5)&0x300u;
}
static uintptr_t crt_invalid_handler36;
static uintptr_t MS crt_set_invalid36(uintptr_t handler){
 return __atomic_exchange_n(&crt_invalid_handler36,handler,__ATOMIC_ACQ_REL);
}
static void MS crt_invalid36(void){
 uintptr_t h=__atomic_load_n(&crt_invalid_handler36,__ATOMIC_ACQUIRE);
 if(h)((void(MS*)(const WCHAR*,const WCHAR*,const WCHAR*,unsigned,uintptr_t))h)(0,0,0,0,0);
 else{
  print8("Invalid C runtime parameter.\n");
  exit8(0xc0000417u);
 }
}
static int MS crt_errmsg36(char *dest,size_t cap,int error){
 if(!dest||!cap){*f__errno()=22;crt_invalid36();return 22;}
 const char *msg=crt_error_text36(error);
 size_t n=len8(msg);
 if(n>=cap)n=cap-1;
 memcpy(dest,msg,n);dest[n]=0;return 0;
}
static void MS crt_perror36(const char *prefix){
 int *state=f__errno(),error=*state;
 crt_file8 *err=iob8+2;
 if(prefix&&*prefix){f_fputs(prefix,err);f_fputs(": ",err);}
 f_fputs(crt_error_text36(error),err);f_fputc('\n',err);
 *state=error;
}
static int MS crt_raise36(unsigned sig){
 uintptr_t *action=signal_action36(sig);
 if(!action){*f__errno()=22;crt_invalid36();return -1;}
 uintptr_t h=__atomic_load_n(action,__ATOMIC_ACQUIRE);
 for(;;){
  if(h==1)return 0;
  if(!h)exit8(3);
  if(__atomic_compare_exchange_n(action,&h,0,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))break;
 }
 if(sig==8)((void(MS*)(unsigned,unsigned))h)(sig,0x8c);
 else ((void(MS*)(unsigned))h)(sig);
 return 0;
}
static void assert_text36(const WCHAR *text){
 if(!text)return;
 int n=f_WideCharToMultiByte(65001,0,text,-1,0,0,0,0);
 if(n<=0)return;
 char *buf=alloc8((size_t)n);
 if(!buf)return;
 if(f_WideCharToMultiByte(65001,0,text,-1,buf,n,0,0))f_fputs(buf,iob8+2);
 free8(buf);
}
static NORETURN void MS crt_wassert36(const WCHAR *expr,const WCHAR *file,unsigned line){
 char digits[11];unsigned n=sizeof(digits);
 digits[--n]=0;
 do{digits[--n]=(char)('0'+line%10);line/=10;}while(line);
 f_fputs("Assertion failed: ",iob8+2);assert_text36(expr);
 f_fputs(", file ",iob8+2);assert_text36(file);
 f_fputs(", line ",iob8+2);f_fputs(digits+n,iob8+2);
 f_fputc('\n',iob8+2);f_fflush(iob8+2);
 crt_abort36();
}
