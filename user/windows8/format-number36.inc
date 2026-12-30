/* Decimal text is rounded in base 10, without a floating-point conversion. */
typedef struct {
 unsigned digits,leading,grouping;
 const WCHAR *decimal,*thousands;
 unsigned negative,positive;
 const WCHAR *symbol;
} decimal_format36;
static int decimal_append36(date_buffer36 *b,const WCHAR *s){
 while(*s)if(!date_put36(b,*s++))return 0;
 return 1;
}
static int decimal_render36(date_buffer36 *b,int money,const WCHAR *value,
                           const decimal_format36 *f){
 static const char *const negative_number[]={"(n)","-n","- n","n-","n -"};
 static const char *const negative_money[]={"($n)","-$n","$-n","$n-","(n$)","-n$","n-$","n$-",
                                           "-n $","-$ n","n $-","$ n-","$ -n","n- $","($ n)","(n $)"};
 static const char *const positive_money[]={"$n","n$","$ n","n $"};
 int negative=*value=='-';
 if(negative)++value;
 const WCHAR *frac=0,*s=value;
 for(;*s;++s){
  if(*s=='.'&&!frac){frac=s+1;continue;}
  if(*s<'0'||*s>'9'){last8(87);return 0;}
 }
 const WCHAR *end=frac?frac-1:s;
 while(value<end&&*value=='0')++value;
 unsigned whole=(unsigned)(end-value),places=frac?(unsigned)(s-frac):0;
 size_t count=(size_t)whole+1+f->digits;
 WCHAR *digits=alloc8(count*sizeof(*digits));
 if(!digits){last8(8);return 0;}
 digits[0]='0';memcpy(digits+1,value,whole*2);
 for(unsigned i=0;i<f->digits;i++)digits[1+whole+i]=i<places?frac[i]:'0';
 if(places>f->digits&&frac[f->digits]>='5'){
  size_t i=count;
  while(i&&digits[--i]=='9')digits[i]='0';
  ++digits[i];
 }
 unsigned first=digits[0]=='0'&&(whole||(!f->leading&&f->digits))?1:0;
 if(negative){
  negative=0;
  for(size_t i=0;i<count;++i)if(digits[i]!='0'){negative=1;break;}
 }
 const char *layout=money?(negative?negative_money[f->negative]:positive_money[f->positive]):
                          (negative?negative_number[f->negative]:"n");
 unsigned groups[4],n=0;
 for(unsigned g=f->grouping;g;g/=10)groups[n++]=g%10;
 int ok=1;
 for(;*layout&&ok;++layout){
  if(*layout=='$'){ok=decimal_append36(b,f->symbol);continue;}
  if(*layout!='n'){ok=date_put36(b,(WCHAR)*layout);continue;}
  for(unsigned i=first;i<=whole&&ok;i++){
   if(i!=first&&n){
    unsigned remaining=whole+1-i,k=n;
    while(k>1&&remaining>groups[k-1])remaining-=groups[--k];
    unsigned width=groups[k-1];
    if(width&&remaining%width==0)ok=decimal_append36(b,f->thousands);
   }
   if(ok)ok=date_put36(b,digits[i]);
  }
  if(ok&&f->digits)ok=decimal_append36(b,f->decimal);
  for(unsigned i=0;i<f->digits&&ok;++i)ok=date_put36(b,digits[1+whole+i]);
 }
 free8(digits);
 return ok&&date_put36(b,0);
}
static int decimal_format_ex36(int money,const WCHAR *locale,unsigned flags,const WCHAR *value,
                               const decimal_format36 *custom,WCHAR *out,int capacity){
 unsigned id=f_LocaleNameToLCID(locale,0);
 if(!id)return 0;
 if(!value||capacity<0||(!out&&capacity)){last8(87);return 0;}
 if(flags&&(custom||flags!=0x80000000u)){last8(1004);return 0;}
 decimal_format36 f={2,1,3,u".",u",",money?0u:1u,0,id==0x7f?u"\u00a4":u"$"};
 if(custom){
  size_t size=money?sizeof(f):__builtin_offsetof(decimal_format36,positive);
  if(sys8(W8_SYS_ACCESS,(uintptr_t)custom,size,1,0,0)){last8(998);return 0;}
  memcpy(&f,custom,size);
  if(f.digits>9||f.leading>1||f.grouping>9999||!f.decimal||!f.thousands||
     (money?(!f.symbol||f.positive>3||f.negative>15):f.negative>4)){
   last8(87);return 0;
  }
 }
 date_buffer36 b={0};int n=0;
 if(decimal_render36(&b,money,value,&f))n=locale_copy1411(b.text,b.len,out,capacity);
 unsigned error=f_GetLastError();free8(b.text);last8(error);return n;
}
static int MS f_GetNumberFormatEx(const WCHAR *locale,unsigned flags,const WCHAR *value,
                                 const decimal_format36 *format,WCHAR *out,int capacity){
 return decimal_format_ex36(0,locale,flags,value,format,out,capacity);
}
static int MS f_GetCurrencyFormatEx(const WCHAR *locale,unsigned flags,const WCHAR *value,
                                   const decimal_format36 *format,WCHAR *out,int capacity){
 return decimal_format_ex36(1,locale,flags,value,format,out,capacity);
}
