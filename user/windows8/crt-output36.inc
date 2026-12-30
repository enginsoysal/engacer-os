/* Native AMD64 UCRT narrow output. Support the C locale and integer,
 * character and byte string conversions. Unknown conversions are errors. */
typedef struct { char *dst; size_t cap,used; } crt_output36;

static int crt_emit36(crt_output36 *o,const char *src,char fill,size_t count){
 if(count>(size_t)INT32_MAX-o->used)return 0;
 size_t n=o->cap>o->used?o->cap-o->used:0;
 if(n>count)n=count;
 if(n){
  if(src)memcpy(o->dst+o->used,src,n);
  else memset(o->dst+o->used,fill,n);
 }
 o->used+=count;
 return 1;
}

static int crt_width36(const char **at){
 unsigned n=0;
 while(**at>='0'&&**at<='9'){
  unsigned digit=*(*at)++-'0';
  if(n>((unsigned)INT32_MAX-digit)/10)return -1;
  n=10*n+digit;
 }
 return (int)n;
}
static int crt_render36(crt_output36 *o,const char *fmt,__builtin_ms_va_list args){
#define EMIT36(s,c,n) do{if(!crt_emit36(o,s,c,n))return 34;}while(0)
 while(*fmt){
  const char *start=fmt;
  while(*fmt&&*fmt!='%')++fmt;
  EMIT36(start,0,(size_t)(fmt-start));
  if(!*fmt)break;
  ++fmt;
  if(*fmt=='%'){++fmt;EMIT36(0,'%',1);continue;}
  int left=0,plus=0,space=0,zero=0,alternate=0;
  for(;;++fmt){
   if(*fmt=='-')left=1;
   else if(*fmt=='+')plus=1;
   else if(*fmt==' ')space=1;
   else if(*fmt=='0')zero=1;
   else if(*fmt=='#')alternate=1;
   else break;
  }
  int width=0,prec=-1;
  if(*fmt=='*'){
   ++fmt;width=__builtin_va_arg(args,int);
   if(width==INT32_MIN)return 34;
   if(width<0){width=-width;left=1;}
  }else if((width=crt_width36(&fmt))<0)return 34;
  if(*fmt=='.'){
   ++fmt;
   if(*fmt=='*'){++fmt;prec=__builtin_va_arg(args,int);}
   else if((prec=crt_width36(&fmt))<0)return 34;
  }
  unsigned bits=32,qualified=0;
  if(*fmt=='h'){qualified='h';++fmt;bits=16;if(*fmt=='h'){++fmt;bits=8;}}
  else if(*fmt=='l'){qualified='l';++fmt;if(*fmt=='l'){++fmt;bits=64;}}
  else if(*fmt=='j'||*fmt=='z'||*fmt=='t'){qualified=*fmt++;bits=64;}
  else if(*fmt=='I'){
   qualified=*fmt++;bits=64;
   if(fmt[0]=='3'&&fmt[1]=='2'){bits=32;fmt+=2;}
   else if(fmt[0]=='6'&&fmt[1]=='4')fmt+=2;
  }
  char kind=*fmt++;
  if(kind=='c'||kind=='s'){
   if(qualified&&qualified!='h')return 22;
   char one=0;const char *str=&one;size_t len=1;
   if(kind=='c')one=(char)__builtin_va_arg(args,int);
   else{
    str=__builtin_va_arg(args,const char*);
    if(!str)str="(null)";
    len=0;
    while((prec<0||len<(size_t)prec)&&str[len]){if(len==INT32_MAX)return 34;++len;}
   }
   size_t pad=(size_t)width>len?(size_t)width-len:0;
   if(!left)EMIT36(0,' ',pad);
   EMIT36(str,0,len);
   if(left)EMIT36(0,' ',pad);
   continue;
  }
  unsigned sign=kind=='d'||kind=='i',pointer=kind=='p';
  unsigned base=kind=='o'?8:(kind=='x'||kind=='X'||pointer)?16:10;
  if(!sign&&kind!='u'&&base==10)return 22;
  uint64_t value=pointer?(uintptr_t)__builtin_va_arg(args,void*):
      bits==64?__builtin_va_arg(args,uint64_t):__builtin_va_arg(args,unsigned);
  if(!pointer&&bits<64)value&=(UINT64_C(1)<<bits)-1;
  unsigned negative=sign&&((value>>(bits-1))&1);
  if(negative)value=bits==64?0-value:(UINT64_C(1)<<bits)-value;
  if(pointer)prec=16;
  char prefix[2],digits[24];unsigned lead=0,n=0;
  if(negative)prefix[lead++]='-';
  else if(sign&&(plus||space))prefix[lead++]=plus?'+':' ';
  if(value&&alternate&&base==16&&!pointer){prefix[lead++]='0';prefix[lead++]=kind;}
  if(value||prec!=0)do{
   unsigned x=value%base;value/=base;
   digits[sizeof(digits)-++n]=(char)(x<10?'0'+x:(kind=='x'?'a':'A')+x-10);
  }while(value);
  unsigned body=prec>(int)n?(unsigned)prec:n;
  if(alternate&&base==8&&body==n&&(!n||digits[sizeof(digits)-n]!='0'))++body;
  if(zero&&!left&&prec<0&&(unsigned)width>lead+body)body=(unsigned)width-lead;
  unsigned pad=(unsigned)width>lead+body?(unsigned)width-lead-body:0;
  if(!left)EMIT36(0,' ',pad);
  EMIT36(prefix,0,lead);
  EMIT36(0,'0',body-n);
  EMIT36(digits+sizeof(digits)-n,0,n);
  if(left)EMIT36(0,' ',pad);
 }
#undef EMIT36
 return 0;
}

static int crt_printf36(uint64_t flags,char *out,size_t cap,const char *fmt,
                        void *locale,__builtin_ms_va_list args,int secure){
 if(!fmt||locale||(flags&~UINT64_C(63))||(!out&&cap)||(secure&&(!out||!cap))){
  if(out&&cap)*out=0;
  *f__errno()=22;return -1;
 }
 crt_output36 o={out,cap,0};
 int error=crt_render36(&o,fmt,args);
 if(error||(secure&&o.used>=cap)){
  if(out&&cap)*out=0;
  if(secure&&!error&&cap)out[cap-1]=0;
  *f__errno()=error?error:34;return -1;
 }
 if(o.used<cap)out[o.used]=0;
 else if(flags&1)return o.used>cap?-1:(int)o.used;
 else{
  if(cap)out[cap-1]=0;
  if(!(flags&2))return cap?-2:-1;
 }
 return (int)o.used;
}
static int MS crt_vsprintf36(uint64_t flags,char *out,size_t cap,const char *fmt,void *locale,__builtin_ms_va_list args){
 return crt_printf36(flags,out,cap,fmt,locale,args,0);
}
static int MS crt_vsprintf_s36(uint64_t flags,char *out,size_t cap,const char *fmt,void *locale,__builtin_ms_va_list args){
 return crt_printf36(flags,out,cap,fmt,locale,args,1);
}
