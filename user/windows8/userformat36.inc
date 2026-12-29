/* USER32 cdecl formatting. Build once per ABI with the compiler's native
 * argument cursor. Publish output only after the conversion succeeds. */
#ifdef __i386__
#define USER_STD36 WINAPI
#define USER_VAR36 __attribute__((cdecl))
#define USER_ARGS36 __builtin_va_list
#define USER_START36 __builtin_va_start
#define USER_END36 __builtin_va_end
#define USER_ERROR36 fail
#else
#define USER_STD36 MS
#define USER_VAR36 MS
#define USER_ARGS36 __builtin_ms_va_list
#define USER_START36 __builtin_ms_va_start
#define USER_END36 __builtin_ms_va_end
#define USER_ERROR36 last8
#endif
static unsigned fmt_unit36(const void *p,unsigned wide,unsigned i){
 return wide?((const uint16_t*)p)[i]:((const uint8_t*)p)[i];
}
static int fmt_failed36(void *out,unsigned wide,unsigned error){
 if(out){
  if(wide)*(uint16_t*)out=0;
  else *(uint8_t*)out=0;
 }
 USER_ERROR36(error);return 0;
}
/* Long division by ten without a hosted 64-bit division helper on i386. */
static unsigned decimal36(uint64_t *value){
 uint64_t q=0,v=*value;unsigned r=0;
 for(unsigned i=0;i<64;i++){
  r=r*2+(unsigned)(v>>63);v<<=1;q<<=1;
  if(r>=10){r-=10;q|=1;}
 }
 *value=q;return r;
}
static int user_format36(void *out,const void *format,unsigned wide,USER_ARGS36 args){
 if(!out||!format)return fmt_failed36(out,wide,87);
 uint16_t buffer[1024];unsigned used=0,at=0;
#define NEXT36 fmt_unit36(format,wide,at)
#define PUT36(c) do{if(used>=1023)return fmt_failed36(out,wide,122);buffer[used++]=(uint16_t)(c);}while(0)
 while(NEXT36){
  unsigned ch=NEXT36;at++;
  if(ch!='%'){PUT36(ch);continue;}
  if(NEXT36=='%'){at++;PUT36('%');continue;}
  unsigned left=0,alt=0,zero=0,width=0,precision=0,limited=0;
  while(NEXT36=='-'||NEXT36=='#'||NEXT36=='0'){
   if(NEXT36=='-')left=1;else if(NEXT36=='#')alt=1;else zero=1;
   at++;
  }
  while(NEXT36>='0'&&NEXT36<='9'){
   width=width*10+NEXT36-'0';at++;
   if(width>1023)return fmt_failed36(out,wide,122);
  }
  if(NEXT36=='.'){
   limited=1;at++;
   while(NEXT36>='0'&&NEXT36<='9'){
    precision=precision*10+NEXT36-'0';at++;
    if(precision>1023)return fmt_failed36(out,wide,122);
   }
  }
  unsigned length=0;
  if(NEXT36=='h'||NEXT36=='l'||NEXT36=='w'){length=NEXT36;at++;}
  else if(NEXT36=='I'){
   at++;length=sizeof(uintptr_t)==8?64:32;
   if(NEXT36=='6'||NEXT36=='3'){
    unsigned high=NEXT36;at++;
    if((high=='6'&&NEXT36!='4')||(high=='3'&&NEXT36!='2'))return fmt_failed36(out,wide,50);
    length=high=='6'?64:32;at++;
   }
  }
  ch=NEXT36;at++;
  if(ch=='s'||ch=='S'||ch=='c'||ch=='C'){
   unsigned source=(length=='l'||length=='w')?1:length=='h'?0:wide^(ch=='S'||ch=='C');
   unsigned n=0,c=0;const void *s=0;
   if(ch=='s'||ch=='S'){
    s=__builtin_va_arg(args,const void*);
    if(!s)return fmt_failed36(out,wide,87);
    while((!limited||n<precision)&&fmt_unit36(s,source,n)){
     if(++n>1023)return fmt_failed36(out,wide,122);
    }
   }else{c=(unsigned)__builtin_va_arg(args,int)&(source?65535u:255u);n=1;}
   if(!left)for(unsigned j=n;j<width;j++)PUT36(' ');
   for(unsigned j=0;j<n;j++){
    unsigned u=s?fmt_unit36(s,source,j):c;
    if(source!=wide&&u>127)return fmt_failed36(out,wide,50);
    PUT36(u);
   }
   if(left)for(unsigned j=n;j<width;j++)PUT36(' ');
   continue;
  }
  unsigned sign=ch=='d'||ch=='i',hex=ch=='x'||ch=='X'||ch=='p',neg=0;
  if(!sign&&!hex&&ch!='u')return fmt_failed36(out,wide,50);
  uint64_t v;
  if(ch=='p'){v=(uintptr_t)__builtin_va_arg(args,void*);precision=sizeof(uintptr_t)*2;}
  else if(length==64){
   v=__builtin_va_arg(args,uint64_t);
   if(sign&&(v>>63)){neg=1;v=0-v;}
  }else{
   unsigned x=__builtin_va_arg(args,unsigned);
   if(length=='h')x=sign?(unsigned)(int16_t)x:(uint16_t)x;
   if(sign&&(x>>31)){neg=1;x=0u-x;}
   v=x;
  }
  unsigned count=0;char digits[24];
  do{
   unsigned d;
   if(hex){d=(unsigned)v&15;v>>=4;}else d=decimal36(&v);
   digits[count++]=(char)(d<10?'0'+d:(ch=='x'?'a':'A')+d-10);
  }while(v);
  unsigned prefix=alt&&hex?2:neg;
  unsigned body=count>precision?count:precision;
  if(!left&&zero&&width>body+prefix)body=width-prefix;
  if(!left)for(unsigned i=body+prefix;i<width;i++)PUT36(' ');
  if(neg)PUT36('-');
  if(alt&&hex){PUT36('0');PUT36(ch=='x'?'x':'X');}
  for(unsigned i=count;i<body;i++)PUT36('0');
  while(count)PUT36(digits[--count]);
  if(left)for(unsigned i=body+prefix;i<width;i++)PUT36(' ');
 }
 buffer[used]=0;
 for(unsigned i=0;i<=used;i++){
  if(wide)((uint16_t*)out)[i]=buffer[i];else ((uint8_t*)out)[i]=(uint8_t)buffer[i];
 }
 return (int)used;
#undef NEXT36
#undef PUT36
}
static int USER_VAR36 f_wsprintfA(char *out,const char *format,...){
 USER_ARGS36 ap;USER_START36(ap,format);int n=user_format36(out,format,0,ap);USER_END36(ap);return n;
}
static int USER_VAR36 f_wsprintfW(uint16_t *out,const uint16_t *format,...){
 USER_ARGS36 ap;USER_START36(ap,format);int n=user_format36(out,format,1,ap);USER_END36(ap);return n;
}
/* UTF-8 ACP for narrow input. Wide navigation retains Windows UTF-16
 * code-unit semantics and groups the common combining diacritic blocks. */
static const char *USER_STD36 f_CharNextA(const char *p){
 if(!p||!*p)return p;
 unsigned c=(uint8_t)*p;
 unsigned n=c>=0xc2&&c<=0xdf?2:c>=0xe0&&c<=0xef?3:c>=0xf0&&c<=0xf4?4:1;
 for(unsigned i=1;i<n;i++)if((p[i]&0xc0)!=0x80)return p+1;
 if(n>=3){
  unsigned b=(uint8_t)p[1];
  if((c==0xe0&&b<0xa0)||(c==0xed&&b>=0xa0)||(c==0xf0&&b<0x90)||(c==0xf4&&b>=0x90))return p+1;
 }
 return p+n;
}
static int mark36(unsigned u){
 /* The host navigation API classifies a following high surrogate as a continuation. */
 return (u>=0xd800&&u<=0xdbff)||(u>=0x300&&u<=0x36f)||(u>=0x1ab0&&u<=0x1aff)||(u>=0x1dc0&&u<=0x1dff)||
        (u>=0x20d0&&u<=0x20ff)||(u>=0xfe20&&u<=0xfe2f);
}
static const uint16_t *USER_STD36 f_CharNextW(const uint16_t *p){
 if(!p||!*p)return p;
 do{p++;}while(mark36(*p));
 return p;
}
static const uint16_t *USER_STD36 f_CharPrevW(const uint16_t *first,const uint16_t *p){
 if(!first||!p||p<=first)return first;
 do{p--;}while(p>first&&mark36(*p));
 return p;
}
#undef USER_STD36
#undef USER_VAR36
#undef USER_ARGS36
#undef USER_START36
#undef USER_END36
#undef USER_ERROR36
