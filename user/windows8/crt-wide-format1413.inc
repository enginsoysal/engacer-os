/* Legacy Windows x64 integer and UTF-16 formatting. */
typedef struct {
 WCHAR *buffer;
 size_t capacity,count;
} crt_wide_sink1413;

enum {wf_left=1,wf_plus=2,wf_space=4,wf_zero=8,wf_alternate=16};

static void crt_wide_put1413(crt_wide_sink1413 *sink,WCHAR value)
{
 if(sink->count<sink->capacity)sink->buffer[sink->count]=value;
 ++sink->count;
}

static void crt_wide_pad1413(crt_wide_sink1413 *sink,WCHAR value,int count)
{
 if(count<=0)return;
 size_t room=sink->count<sink->capacity?sink->capacity-sink->count:0;
 size_t put=room<(size_t)count?room:(size_t)count;
 for(size_t i=0;i<put;++i)sink->buffer[sink->count+i]=value;
 sink->count+=(size_t)count;
}

static int crt_wide_decimal1413(const WCHAR **cursor)
{
 int value=0;
 while(**cursor>='0'&&**cursor<='9'){
  int digit=*(*cursor)++-'0';
  value=value>(INT32_MAX-digit)/10?INT32_MAX:value*10+digit;
 }
 return value;
}

static void crt_wide_number1413(crt_wide_sink1413 *sink,uint64_t number,
                                  unsigned base,unsigned flags,int width,
                                  int precision,WCHAR sign,int upper,int pointer)
{
 const char *alphabet=upper?"0123456789ABCDEF":"0123456789abcdef";
 WCHAR reverse[22];
 int digits=0;
 int prefix=(flags&wf_alternate)&&base==16&&number&&!pointer;
 if(number||precision!=0){
  do{reverse[digits++]=alphabet[number%base];number/=base;}while(number);
 }
 if((flags&wf_alternate)&&base==8&&(!digits||reverse[digits-1]!='0')&&precision<=digits)
  precision=digits+1;
 int zeroes=precision>digits?precision-digits:0;
 int available=width-digits-(sign!=0)-2*prefix;
 if(precision<0&&(flags&wf_zero)&&!(flags&wf_left)&&available>zeroes)
  zeroes=available;
 int spaces=available>zeroes?available-zeroes:0;
 if(!(flags&wf_left))crt_wide_pad1413(sink,' ',spaces);
 if(sign)crt_wide_put1413(sink,sign);
 if(prefix){crt_wide_put1413(sink,'0');crt_wide_put1413(sink,upper?'X':'x');}
 crt_wide_pad1413(sink,'0',zeroes);
 while(digits)crt_wide_put1413(sink,reverse[--digits]);
 if(flags&wf_left)crt_wide_pad1413(sink,' ',spaces);
}

#include "crt-wide-float1413.inc"

static int crt_wide_render36(WCHAR *buffer,size_t capacity,const WCHAR *format,
                          const uint64_t *args,int legacy,int text_stream)
{
 if(!format||(!buffer&&capacity)){*f__errno()=22;return -1;}
 crt_wide_sink1413 sink={buffer,capacity,0};
 while(*format&&sink.count<=INT32_MAX){
  WCHAR conversion=*format++;
  if(conversion!='%'){crt_wide_put1413(&sink,conversion);continue;}
  if(*format=='%'){++format;crt_wide_put1413(&sink,'%');continue;}
  unsigned flags=0;
  for(;;++format){
   switch(*format){
   case '-':flags|=wf_left;continue;
   case '+':flags|=wf_plus;continue;
   case ' ':flags|=wf_space;continue;
   case '0':flags|=wf_zero;continue;
   case '#':flags|=wf_alternate;continue;
   }
   break;
  }
  int width;
  if(*format=='*'){
   ++format;width=(int32_t)*args++;
   if(width<0){flags|=wf_left;width=width==INT32_MIN?INT32_MAX:-width;}
  }else width=crt_wide_decimal1413(&format);
  int precision=-1;
  if(*format=='.'){
   ++format;
   if(*format=='*'){++format;precision=(int32_t)*args++;}
   else precision=crt_wide_decimal1413(&format);
  }
  unsigned length=32;
  int charset=0;
  if(*format=='h'){
   ++format;length=16;charset=-1;
   if(*format=='h'){++format;length=8;}
  }else if(*format=='l'){
   ++format;charset=1;
   if(*format=='l'){++format;length=64;}
  }else if(*format=='w'){++format;charset=1;}
  else if(*format=='I'){
   ++format;
   if(*format=='3'&&format[1]=='2')format+=2;
   else{length=64;if(*format=='6'&&format[1]=='4')format+=2;}
  }else if(*format=='z'||*format=='j'||*format=='t'){++format;length=64;}

  conversion=*format;
  if(!conversion)goto unsupported;
  ++format;
  if(conversion=='f'||conversion=='e'||conversion=='E'||conversion=='g'||
     conversion=='G'||conversion=='a'||conversion=='A'){
   crt_wide_float1413(&sink,*args++,conversion,flags,width,precision);
   continue;
  }
  if(conversion=='c'||conversion=='C'||conversion=='s'||conversion=='S'){
   int wide=charset?charset>0:legacy==(conversion=='c'||conversion=='s');
   uint64_t value=*args++;
   int single=conversion=='c'||conversion=='C';
   WCHAR character=(WCHAR)value;
   if(single&&!wide)character=(uint8_t)character;
   static const WCHAR missing[]={'(','n','u','l','l',')',0};
   const char *narrow=!wide&&!single?(value?(const char *)(uintptr_t)value:"(null)"):0;
   const WCHAR *text=single?&character:wide&&value?(const WCHAR *)(uintptr_t)value:missing;
   size_t count=0;
   if(single)count=1;
   else while((precision<0||count<(size_t)precision)&&count<=INT32_MAX&&
              (narrow?narrow[count]!=0:text[count]!=0))++count;
   if(count>INT32_MAX)return -1;
   int spaces=width-(int)count;
   if(!(flags&wf_left))crt_wide_pad1413(&sink,' ',spaces);
   size_t i=0;
   for(;i<count&&sink.count<sink.capacity;++i){
    WCHAR unit=narrow?(uint8_t)narrow[i]:text[i];
    if((narrow||(!wide&&single))&&unit>=128&&unit<160)unit=cp1252_high147[unit-128];
    /* Only formatted substitutions use replacement in a C text
     * stream. Literal format characters keep strict conversion. */
    if(text_stream&&unit>255)unit='?';
    crt_wide_put1413(&sink,unit);
   }
   sink.count+=count-i;
   if(flags&wf_left)crt_wide_pad1413(&sink,' ',spaces);
   continue;
  }
  unsigned base=10;
  int signed_value=conversion=='d'||conversion=='i';
  int pointer=conversion=='p';
  if(conversion=='x'||conversion=='X'||pointer)base=16;
  else if(conversion=='o')base=8;
  else if(!signed_value&&conversion!='u')goto unsupported;
  uint64_t number=*args++;
  if(pointer){length=64;precision=16;}
  if(length<64)number&=(UINT64_C(1)<<length)-1;
  WCHAR sign=0;
  if(signed_value){
   uint64_t sign_bit=UINT64_C(1)<<(length-1);
   if(number&sign_bit){sign='-';number=length==64?0-number:(sign_bit<<1)-number;}
   else if(flags&wf_plus)sign='+';
   else if(flags&wf_space)sign=' ';
  }
  crt_wide_number1413(&sink,number,base,flags,width,precision,sign,
                      conversion=='X'||pointer,pointer);
 }
 if(sink.count<capacity)buffer[sink.count]=0;
 return sink.count<=INT32_MAX?(int)sink.count:-1;

unsupported:
 *f__errno()=22;
 if(sink.count<capacity)buffer[sink.count]=0;
 return -1;
}

static int MS f__vsnwprintf(WCHAR *buffer,size_t capacity,const WCHAR *format,
                          const uint64_t *args)
{
 int n=crt_wide_render36(buffer,capacity,format,args,1,0);
 return n>=0&&(size_t)n<=capacity?n:-1;
}
