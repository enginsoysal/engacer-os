/* Binary64 to the legacy CRT's 17-significant-digit decimal representation. */
typedef struct {
 uint8_t digit[18];
 int exponent;
} crt_decimal1413;

static void crt_decimal_round1413(crt_decimal1413 *value,int keep,int halfway_up)
{
 if(keep>=18)return;
 int carry=keep>=0&&value->digit[keep]>=5;
 if(carry&&!halfway_up&&value->digit[keep]==5){
  carry=keep>0&&(value->digit[keep-1]&1);
  for(int i=keep+1;i<18;++i)if(value->digit[i])carry=1;
 }
 for(int i=keep>0?keep:0;i<18;++i)value->digit[i]=0;
 if(!carry)return;
 for(int i=keep-1;i>=0;--i){
  if(++value->digit[i]<10)return;
  value->digit[i]=0;
 }
 value->digit[0]=1;
 ++value->exponent;
}

static crt_decimal1413 crt_decimal_from_binary1413(uint64_t significand,int exponent)
{
 crt_decimal1413 result={{0},0};
 if(!significand)return result;
 /* The largest coefficient is (2^53-1)*5^1074, under 768 digits. */
 uint8_t coefficient[768];
 unsigned count=0;
 for(;significand;significand/=10)coefficient[count++]=(uint8_t)(significand%10);
 unsigned multiplier=exponent<0?5:2;
 int steps=exponent<0?-exponent:exponent;
 for(int i=0;i<steps;++i){
  unsigned carry=0;
  for(unsigned j=0;j<count;++j){
   unsigned digit=coefficient[j]*multiplier+carry;
   coefficient[j]=(uint8_t)(digit%10);carry=digit/10;
  }
  if(carry)coefficient[count++]=(uint8_t)carry;
 }
 result.exponent=(int)count-1+(exponent<0?exponent:0);
 for(unsigned i=0;i<18&&i<count;++i)result.digit[i]=coefficient[count-1-i];
 if(count>18&&result.digit[17]==5){
  for(unsigned i=0;i<count-18;++i)if(coefficient[i]){result.digit[17]=6;break;}
 }
 crt_decimal_round1413(&result,17,0);
 return result;
}

static WCHAR crt_decimal_char1413(const crt_decimal1413 *value,int power)
{
 int index=value->exponent-power;
 return index>=0&&index<18?(WCHAR)('0'+value->digit[index]):'0';
}

static void crt_wide_exponent1413(crt_wide_sink1413 *sink,int exponent,WCHAR marker,
                                  int digits)
{
 crt_wide_put1413(sink,marker);
 crt_wide_put1413(sink,exponent<0?'-':'+');
 crt_wide_number1413(sink,(uint64_t)(exponent<0?-exponent:exponent),10,0,0,digits,0,0,0);
}

static void crt_wide_float1413(crt_wide_sink1413 *sink,uint64_t bits,WCHAR conversion,
                               unsigned flags,int width,int precision)
{
 uint64_t fraction=bits&UINT64_C(0xfffffffffffff);
 unsigned raw=(unsigned)(bits>>52)&2047u;
 int negative=(bits>>63)!=0;
 WCHAR sign=negative?'-':flags&wf_plus?'+':flags&wf_space?' ':0;
 int upper=conversion>='A'&&conversion<='Z';
 WCHAR type=upper?(WCHAR)(conversion-'A'+'a'):conversion;
 int hexadecimal=type=='a',scientific=type=='e';
 int general=type=='g';
 if(precision<0)precision=6;
 if(general&&!precision)precision=1;

 crt_decimal1413 decimal={{0},0};
 int exponent=0,whole=1,decimal_point=0,exponent_digits=0;
 unsigned leading=raw!=0;
 const char *special=0;
 size_t fractional=(size_t)precision;
 if(raw==2047){
  special=!fraction?"#INF":fraction==UINT64_C(0x8000000000000)&&negative?"#IND":
           (fraction&UINT64_C(0x8000000000000))?"#QNAN":"#SNAN";
  if(general&&!(flags&wf_alternate)){
   size_t length=0;
   while(special[length])++length;
   fractional=precision>1?(size_t)(precision-1):0;
   if(fractional>length)fractional=length;
  }
 }else if(hexadecimal){
  exponent=raw?(int)raw-1023:fraction?-1022:0;
  if(precision<13){
   unsigned shift=52u-4u*(unsigned)precision;
   uint64_t exact=fraction|((uint64_t)leading<<52);
   uint64_t remainder=exact&((UINT64_C(1)<<shift)-1);
   uint64_t half=UINT64_C(1)<<(shift-1);
   uint64_t kept=exact>>shift;
   if(remainder>half||(remainder==half&&(kept&1)))++kept;
   exact=kept<<shift;
   leading=(unsigned)(exact>>52);
   fraction=exact&UINT64_C(0xfffffffffffff);
  }
 }else{
  decimal=crt_decimal_from_binary1413(fraction|((uint64_t)leading<<52),
                                      raw?(int)raw-1075:-1074);
  int64_t keep=scientific?(int64_t)precision+1:general?precision:
               (int64_t)precision+decimal.exponent+1;
  if(keep<18)crt_decimal_round1413(&decimal,(int)keep,1);
  if(!decimal.digit[0])decimal.exponent=0;
  exponent=decimal.exponent;
  if(general){
   scientific=exponent<-4||exponent>=precision;
   int64_t requested=scientific?(int64_t)precision-1:(int64_t)precision-exponent-1;
   if((flags&wf_alternate)&&!decimal.digit[0])++requested;
   if(!(flags&wf_alternate)){
    int last=17;
    while(last>0&&!decimal.digit[last])--last;
    int useful=scientific?last:last-exponent;
    if(requested>useful)requested=useful;
   }
   fractional=requested>0?(size_t)requested:0;
  }
  if(!scientific&&exponent>0)whole=exponent+1;
 }
 if(scientific)exponent_digits=3;
 if(hexadecimal)exponent_digits=exponent<=-1000||exponent>=1000?4:
                                exponent<=-100||exponent>=100?3:
                                exponent<=-10||exponent>=10?2:1;
 decimal_point=fractional>0||(flags&wf_alternate)!=0;
 size_t length=(size_t)whole+fractional+decimal_point+(sign!=0)+2*hexadecimal+
               (exponent_digits?exponent_digits+2:0);
 int padding=(size_t)width>length?width-(int)length:0;
 if(!(flags&(wf_left|wf_zero)))crt_wide_pad1413(sink,' ',padding);
 if(sign)crt_wide_put1413(sink,sign);
 if(hexadecimal){crt_wide_put1413(sink,'0');crt_wide_put1413(sink,upper?'X':'x');}
 if((flags&wf_zero)&&!(flags&wf_left))crt_wide_pad1413(sink,'0',padding);
 if(hexadecimal||special)crt_wide_put1413(sink,(WCHAR)('0'+leading));
 else if(scientific)crt_wide_put1413(sink,(WCHAR)('0'+decimal.digit[0]));
 else for(int i=whole-1;i>=0;--i)crt_wide_put1413(sink,crt_decimal_char1413(&decimal,i));
 if(decimal_point)crt_wide_put1413(sink,'.');
 size_t i=0;
 if(special){
  for(;i<fractional&&special[i];++i)crt_wide_put1413(sink,(WCHAR)special[i]);
 }else if(hexadecimal){
  const char *alphabet=upper?"0123456789ABCDEF":"0123456789abcdef";
  for(;i<fractional&&i<13;++i)crt_wide_put1413(sink,(WCHAR)alphabet[(fraction>>(48-4*i))&15]);
 }else{
  size_t useful=scientific?17u:(decimal.exponent<18?(size_t)(17-decimal.exponent):0);
  for(;i<fractional&&i<useful;++i)
   crt_wide_put1413(sink,crt_decimal_char1413(&decimal,(scientific?exponent:0)-(int)i-1));
 }
 size_t zeroes=fractional-i;
 crt_wide_pad1413(sink,'0',zeroes>INT32_MAX?INT32_MAX:(int)zeroes);
 if(zeroes>INT32_MAX)sink->count+=zeroes-INT32_MAX;
 if(exponent_digits)crt_wide_exponent1413(sink,exponent,hexadecimal?(upper?'P':'p'):
                                            (upper?'E':'e'),exponent_digits);
 if(flags&wf_left)crt_wide_pad1413(sink,' ',padding);
}
