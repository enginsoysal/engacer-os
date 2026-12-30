/* LLP64: long is 32 bits. Consume every valid digit after overflow so
 * endptr always points at the first unconverted character. */
static unsigned crt_radix_digit36(unsigned c){
 if(c>='0'&&c<='9')return c-'0';
 c|=32;
 return c>='a'&&c<='z'?c-'a'+10:36;
}
static unsigned crt_input36(const void *src,size_t position,int wide){
 if(!wide)return ((const unsigned char*)src)[position];
 unsigned c=((const WCHAR*)src)[position];
 if(c<128)return c;
 static const WCHAR zero[]={0x660,0x6f0,0x966,0x9e6,0xa66,0xae6,0xb66,0xc66,
  0xce6,0xd66,0xe50,0xed0,0xf20,0x1040,0x17e0,0x1810,0xff10};
 for(unsigned i=0;i<sizeof(zero)/sizeof(*zero);++i)
  if(c-zero[i]<10)return '0'+c-zero[i];
 return c;
}
static uint64_t crt_integer36(const void *text,size_t *end,int base,int is_signed,int wide,int bits){
 *end=0;
 if(!text||base<0||base==1||base>36){*f__errno()=22;return 0;}
 size_t pos=0;
#define INPUT36(n) crt_input36(text,pos+(n),wide)
 while(INPUT36(0)==' '||(INPUT36(0)>=9&&INPUT36(0)<=13))++pos;
 int negative=INPUT36(0)=='-';
 if(INPUT36(0)=='+'||negative)++pos;
 if((!base||base==16)&&INPUT36(0)=='0'&&(INPUT36(1)|32)=='x'){
  base=16;pos+=2;
 }
 if(!base)base=INPUT36(0)=='0'?8:10;
 size_t first=pos;
 uint64_t max=bits==32?UINT32_MAX:UINT64_MAX;
 if(is_signed)max=(max>>1)+(unsigned)negative;
 uint64_t threshold=max/(unsigned)base,value=0;
 unsigned final=(unsigned)(max%(unsigned)base),digit;
 int overflow=0;
 while((digit=crt_radix_digit36(INPUT36(0)))<(unsigned)base){
  if(value>threshold||(value==threshold&&digit>final))overflow=1;
  else value=value*(unsigned)base+digit;
  ++pos;
 }
#undef INPUT36
 if(pos==first)return 0;
 *end=pos;
 if(overflow){*f__errno()=34;return is_signed&&negative?0-max:max;}
 return negative?0-value:value;
}
static int32_t MS crt_strtol36(const char *text,char **end,int base){
 size_t n;uint64_t value=crt_integer36(text,&n,base,1,0,32);
 if(end)*end=text?(char*)text+n:0;
 return (int32_t)value;
}
static uint64_t MS crt_strtoui6436(const char *text,char **end,int base){
 size_t n;uint64_t value=crt_integer36(text,&n,base,0,0,64);
 if(end)*end=text?(char*)text+n:0;
 return value;
}
static int MS crt_atoi36(const char *text){return crt_strtol36(text,0,10);}
static uint32_t MS crt_wcstoul36(const WCHAR *text,WCHAR **end,int base){
 size_t n;uint64_t value=crt_integer36(text,&n,base,0,1,32);
 if(end)*end=text?(WCHAR*)text+n:0;
 return (uint32_t)value;
}

static uint32_t MS crt_strtoul36(const char *text,char **end,int base){
 size_t n;uint64_t value=crt_integer36(text,&n,base,0,0,32);
 if(end)*end=text?(char*)text+n:0;
 return (uint32_t)value;
}
