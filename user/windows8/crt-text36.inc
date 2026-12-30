/* Narrow and wide C-locale operations. Windows long remains 32 bits. */
static int MS text_strnicmp36(const char *a,const char *b,size_t n){
 if(n&&(!a||!b)){*f__errno()=22;return INT32_MAX;}
 while(n--){
  int x=f_tolower((uint8_t)*a++),y=f_tolower((uint8_t)*b++);
  if(x!=y||!x)return x-y;
 }
 return 0;
}
static int MS text_wcsicmp36(const WCHAR *a,const WCHAR *b){return crt_wcsnicmp36(a,b,SIZE_MAX);}
static WCHAR *MS text_wcslwr36(WCHAR *s){
 if(!s){*f__errno()=22;return 0;}
 for(WCHAR *p=s;*p;++p)*p=crt_lower36(*p);
 return s;
}
static WCHAR MS text_towupper36(WCHAR c){return (WCHAR)crt_upper36(c);}
static int MS text_isprint36(int c){
 if(c<32||c>126)return 0;
 if(c==32)return 64;
 int mask=f_isalnum(c);return mask?mask:16;
}
static char *text_radix36(uint64_t value,int negative,char *out,unsigned base){
 if(!out||base<2||base>36){if(out)*out=0;*f__errno()=22;return 0;}
 char digits[64];unsigned n=0;
 do{
  unsigned d=value%base;value/=base;
  digits[n++]=(char)(d<10?'0'+d:'a'+d-10);
 }while(value);
 char *p=out;
 if(negative)*p++='-';
 while(n)*p++=digits[--n];
 *p=0;return out;
}
static char *MS text_i64toa36(int64_t v,char *out,int base){
 int sign=base==10&&v<0;
 return text_radix36(sign?0-(uint64_t)v:(uint64_t)v,sign,out,(unsigned)base);
}
static char *MS text_ui64toa36(uint64_t v,char *out,int base){return text_radix36(v,0,out,(unsigned)base);}
static int32_t MS text_wcstol36(const WCHAR *s,WCHAR **end,int base){
 size_t n;uint64_t v=crt_integer36(s,&n,base,1,1,32);
 if(end)*end=s?(WCHAR*)s+n:0;
 return (int32_t)v;
}
static int MS text_wtoi36(const WCHAR *s){return text_wcstol36(s,0,10);}
static int64_t MS text_strtoll36(const char *s,char **end,int base){
 size_t n;uint64_t v=crt_integer36(s,&n,base,1,0,64);
 if(end)*end=s?(char*)s+n:0;
 return (int64_t)v;
}
static double MS __attribute__((target("sse2"))) text_atof36(const char *s){
 int *error=f__errno(), saved=*error;
 double value=crt_strtod36(s,0);
 if(s)*error=saved;
 return value;
}
static size_t MS text_mbsrtowcs36(WCHAR *dest,const char **src,size_t cap,void *state){
 (void)state; /* The default C encoding is stateless and single-byte. */
 if(!src||!*src){*f__errno()=22;return SIZE_MAX;}
 const unsigned char *p=(const unsigned char*)*src;
 if(!dest)return len8(*src);
 size_t n=0;
 while(n<cap){
  dest[n]=p[n];
  if(!p[n]){*src=0;return n;}
  ++n;
 }
 *src+=n;return n;
}
typedef struct {int32_t quotient,remainder;} text_div32;
typedef struct {int64_t quotient,remainder;} text_div64;
static text_div32 MS text_div36(int32_t x,int32_t y){
 return (text_div32){x/y,x%y};
}
static text_div64 MS text_lldiv36(int64_t x,int64_t y){
 return (text_div64){x/y,x%y};
}
