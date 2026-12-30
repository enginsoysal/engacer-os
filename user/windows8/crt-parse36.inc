/* Decimal and hexadecimal conversion in the C locale. Form a ratio of
 * integers, then round once to the target IEEE precision. Every binary64
 * rounding midpoint has fewer than 800 significant decimal digits (the
 * largest possible coefficient is below 2^54 * 5^1075). Extra nonzero
 * digits only affect exact ties. The entire input is still scanned. */
typedef struct {uint32_t limb[128];unsigned size;} parse_int36;
static int parse_scale36(parse_int36 *v,unsigned base,unsigned carry){
 for(unsigned i=0;i<v->size;i++){
  uint64_t p=(uint64_t)v->limb[i]*base+carry;
  v->limb[i]=(uint32_t)p;carry=(unsigned)(p>>32);
 }
 if(carry){
  if(v->size>=128)return 0;
  v->limb[v->size++]=carry;
 }
 return 1;
}
static int parse_cmp36(const parse_int36 *a,const parse_int36 *b){
 if(a->size!=b->size)return a->size>b->size?1:-1;
 for(unsigned i=a->size;i;--i)if(a->limb[i-1]!=b->limb[i-1])
  return a->limb[i-1]>b->limb[i-1]?1:-1;
 return 0;
}
static void parse_sub36(parse_int36 *a,const parse_int36 *b){
 unsigned borrow=0;
 for(unsigned i=0;i<a->size;++i){
  uint64_t sub=(i<b->size?(uint64_t)b->limb[i]:0)+borrow;
  borrow=a->limb[i]<sub;a->limb[i]-=(uint32_t)sub;
 }
 while(a->size&&!a->limb[a->size-1])--a->size;
}
static unsigned parse_at36(const void *src,unsigned wide,size_t i){
 return wide?((const WCHAR*)src)[i]:((const unsigned char*)src)[i];
}
static unsigned parse_digit36(unsigned c){
 if(c>='0'&&c<='9')return c-'0';
 c|=32;
 return c>='a'&&c<='f'?c-'a'+10:16;
}
static int parse_word36(const void *src,unsigned wide,size_t i,size_t bound,const char *s){
 while(*s)if(i>=bound||(parse_at36(src,wide,i++)|32)!=(unsigned char)*s++)return 0;
 return 1;
}
static uint64_t parse_value36(const void *src,unsigned wide,size_t *end,unsigned single,size_t bound){
 *end=0;
 if(!src){*f__errno()=22;return 0;}
 unsigned bits=single?23:52;
 int limit=single?127:1023;
 uint64_t inf=(uint64_t)(2*limit+1)<<bits;
 size_t i=0;
#define AT36(k) ((k)<bound?parse_at36(src,wide,(k)):0)
 while(AT36(i)==' '||(AT36(i)>=9&&AT36(i)<=13))++i;
 uint64_t sign=AT36(i)=='-'?UINT64_C(1)<<(single?31:63):0;
 if(sign||AT36(i)=='+')++i;
 if(parse_word36(src,wide,i,bound,"inf")){
  i+=3;if(parse_word36(src,wide,i,bound,"inity"))i+=5;*end=i;return sign|inf;
 }
 if(parse_word36(src,wide,i,bound,"nan")){
  i+=3;
  uint64_t nan=sign|inf|((UINT64_C(1)<<bits)-1);
  if(parse_word36(src,wide,i,bound,"(ind)"))nan=(UINT64_C(1)<<(single?31:63))|inf|(UINT64_C(1)<<(bits-1));
  if(parse_word36(src,wide,i,bound,"(snan)"))nan=sign|inf|1;
  if(AT36(i)=='('){
   size_t j=i+1;
   while((AT36(j)>='0'&&AT36(j)<='9')||((AT36(j)|32)>='a'&&(AT36(j)|32)<='z')||AT36(j)=='_')++j;
   if(AT36(j)==')')i=j+1;
  }
  *end=i;return nan;
 }
 unsigned hex=AT36(i)=='0'&&(AT36(i+1)|32)=='x'&&
  (parse_digit36(AT36(i+2))<16||(AT36(i+2)=='.'&&parse_digit36(AT36(i+3))<16));
 if(hex)i+=2;
 unsigned radix=hex?16:10,kept=0,seen=0,dot=0,sticky=0;
 int64_t scale=0;
 parse_int36 a,b;a.size=0;b.size=1;b.limb[0]=1;
 for(;;){
  if(!dot&&AT36(i)=='.'){dot=1;++i;continue;}
  unsigned digit=parse_digit36(AT36(i));
  if(digit>=radix)break;
  ++i;seen=1;
  if(dot)scale-=hex?4:1;
  if(!digit&&!kept)continue;
  if(kept<(hex?256u:800u)){
   if(!parse_scale36(&a,radix,digit))goto range;
   ++kept;
  }else{scale+=hex?4:1;sticky|=digit;}
 }
 if(!seen)return 0;
 if((AT36(i)|32)==(hex?'p':'e')){
  size_t j=i+1;
  int negative=AT36(j)=='-';
  if(negative||AT36(j)=='+')++j;
  if(parse_digit36(AT36(j))<10){
   int64_t exponent=0;
   while(parse_digit36(AT36(j))<10){
    if(exponent<INT64_MAX/100)exponent=10*exponent+(AT36(j)-'0');
    ++j;
   }
   scale+=negative?-exponent:exponent;i=j;
  }
 }
#undef AT36
 *end=i;
 if(!kept)return sign;
 if(hex){
  if(scale>1024)goto overflow;
  if(scale< -2100)goto range;
 }else{
  if(scale+kept>309)goto overflow;
  if(scale+kept< -324)goto range;
 }
 while(scale>0){if(!parse_scale36(&a,hex?2:10,0))goto overflow;--scale;}
 while(scale<0){if(!parse_scale36(&b,hex?2:10,0))goto range;++scale;}
 int exponent=0;
 while(parse_cmp36(&a,&b)>=0){if(!parse_scale36(&b,2,0))goto overflow;++exponent;}
 while(parse_cmp36(&a,&b)<0){if(!parse_scale36(&a,2,0))goto range;--exponent;}
 if(exponent>limit)goto overflow;
 int n=(int)bits+1;
 if(exponent<1-limit){n-=1-limit-exponent;exponent=1-limit;}
 if(n<0)goto range;
 uint64_t fraction=0;
 while(n--){
  fraction<<=1;
  if(parse_cmp36(&a,&b)>=0){parse_sub36(&a,&b);fraction|=1;}
  if(!parse_scale36(&a,2,0))goto range;
 }
 int cmp=parse_cmp36(&a,&b);
 if(cmp>0||(!cmp&&(sticky||(fraction&1))))++fraction;
 if(!fraction)goto range;
 uint64_t encoded=((uint64_t)(exponent+limit-1)<<bits)+fraction;
 if(encoded>=inf)goto overflow;
 return sign|encoded;
overflow:
 *f__errno()=34;return sign|inf;
range:
 *f__errno()=34;return sign;
}
#define PARSE_ENTRY36(name,unit,real,iswide,single) \
 static real MS FP36 name(const unit *src,unit **end){ \
  size_t n;uint64_t raw=parse_value36(src,iswide,&n,single,SIZE_MAX);real result; \
  if(end)*end=src?(unit*)src+n:0; \
  memcpy(&result,&raw,sizeof(result));return result; \
 }
PARSE_ENTRY36(crt_strtod36,char,double,0,0)
PARSE_ENTRY36(crt_strtof36,char,float,0,1)
PARSE_ENTRY36(crt_wcstod36,WCHAR,double,1,0)
PARSE_ENTRY36(crt_wcstof36,WCHAR,float,1,1)
#undef PARSE_ENTRY36
