/* LLP64: long is 32 bits. Consume every valid digit after overflow so
 * endptr always points at the first unconverted character. */
static unsigned crt_radix_digit36(unsigned c){
 if(c>='0'&&c<='9')return c-'0';
 c|=32;
 return c>='a'&&c<='z'?c-'a'+10:36;
}
static uint64_t crt_integer36(const char *text,char **end,int base,int signed32){
 if(end)*end=(char*)text;
 if(!text||base<0||base==1||base>36){*f__errno()=22;return 0;}
 const unsigned char *p=(const unsigned char*)text;
 while(*p==' '||(*p>=9&&*p<=13))++p;
 int negative=*p=='-';
 if(*p=='+'||negative)++p;
 if((!base||base==16)&&*p=='0'&&(p[1]|32)=='x'){
  base=16;p+=2;
 }
 if(!base)base=*p=='0'?8:10;
 const unsigned char *first=p;
 uint64_t max=signed32?(negative?2147483648ULL:2147483647ULL):UINT64_MAX;
 uint64_t threshold=max/(unsigned)base,value=0;
 unsigned final=(unsigned)(max%(unsigned)base),digit;
 int overflow=0;
 while((digit=crt_radix_digit36(*p))<(unsigned)base){
  if(value>threshold||(value==threshold&&digit>final))overflow=1;
  else value=value*(unsigned)base+digit;
  ++p;
 }
 if(p==first)return 0;
 if(end)*end=(char*)p;
 if(overflow){*f__errno()=34;return signed32&&negative?0-max:max;}
 return negative?0-value:value;
}
static int32_t MS crt_strtol36(const char *text,char **end,int base){
 return (int32_t)crt_integer36(text,end,base,1);
}
static uint64_t MS crt_strtoui6436(const char *text,char **end,int base){
 return crt_integer36(text,end,base,0);
}
static int MS crt_atoi36(const char *text){return crt_strtol36(text,0,10);}
